/** @file
 *
 *  SpacemiT Embedded Controller (ACPI EC) access library.
 *
 *  Standard ACPI EC host interface over the SpacemiT eSPI host protocol:
 *    - EC_SC  (status/command) at port 0x66
 *    - EC_DATA (data)           at port 0x62
 *  Transactions use the IBF/OBF handshake, mirroring the Linux acpi/ec.c flow.
 *
 *  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/SpacemitEcLib.h>
#include <Protocol/Espi.h>

//
// EC host port offsets (within the eSPI I/O window).
//
#define EC_SC_PORT    0x66  // command / status
#define EC_DATA_PORT  0x62  // data

//
// EC_SC status bits.
//
#define EC_FLAG_OBF  BIT0       // output buffer full
#define EC_FLAG_IBF  BIT1       // input buffer full
#define EC_FLAG_SCI  BIT5       // query event pending

//
// EC commands.
//
#define EC_CMD_READ   0x80
#define EC_CMD_WRITE  0x81
#define EC_CMD_QUERY  0x84

//
// OEM ACPI commands (CSCE2010 board firmware, csec/oem_acpi.c).
//
#define EC_CMD_OEM_GET_VERSION  0x90   // returns 2 bytes: major, sub
#define EC_CMD_OEM_CLAIM_ACPI          0xAC   // returns one EC_CLAIM_STATUS_* byte
#define EC_CMD_OEM_ENABLE_ACPI_EVENTS  0xAD   // enables SCI event delivery

#define EC_CLAIM_STATUS_ACCEPTED      0x00
#define EC_CLAIM_STATUS_ALREADY_ACPI  0x01
#define EC_CLAIM_STATUS_BUSY          0x02
#define EC_CLAIM_STATUS_PENDING       0x03

#define EC_TRANSACTION_TIMEOUT_US  500000
#define EC_POLL_STEP_US            10

#define EC_CLAIM_TIMEOUT_US     500000
#define EC_CLAIM_RETRY_STEP_US  1000
#define EC_CLAIM_MAX_ATTEMPTS   ((EC_CLAIM_TIMEOUT_US / EC_CLAIM_RETRY_STEP_US) + 1)

#define EC_STALE_OBF_MAX_BYTES  64
#define EC_STATUS_NO_RESPONSE   MAX_UINT8

STATIC SPACEMIT_ESPI_PROTOCOL  *mEspi = NULL;

typedef struct {
  UINT64    StartTicks;
  UINT64    CounterStart;
  UINT64    CounterEnd;
} EC_TRANSACTION_DEADLINE;

STATIC
UINT64
EcDeadlineElapsedTicks (
  IN CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  UINT64  EndTicks;

  EndTicks = GetPerformanceCounter ();
  if (Deadline->CounterStart < Deadline->CounterEnd) {
    if (EndTicks >= Deadline->StartTicks) {
      return EndTicks - Deadline->StartTicks;
    }

    return (Deadline->CounterEnd - Deadline->StartTicks) +
           (EndTicks - Deadline->CounterStart) + 1U;
  }

  if (Deadline->StartTicks >= EndTicks) {
    return Deadline->StartTicks - EndTicks;
  }

  return (Deadline->StartTicks - Deadline->CounterEnd) +
         (Deadline->CounterStart - EndTicks) + 1U;
}

STATIC
BOOLEAN
EcDeadlineExpired (
  IN CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  return GetTimeInNanoSecond (EcDeadlineElapsedTicks (Deadline)) >=
         (EC_TRANSACTION_TIMEOUT_US * 1000ULL);
}

STATIC
EFI_STATUS
EcDeadlineStart (
  OUT EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  UINT64  Frequency;

  Frequency = GetPerformanceCounterProperties (
                &Deadline->CounterStart,
                &Deadline->CounterEnd
                );
  if ((Frequency == 0U) ||
      (Deadline->CounterStart == Deadline->CounterEnd))
  {
    return EFI_UNSUPPORTED;
  }

  Deadline->StartTicks = GetPerformanceCounter ();
  return EFI_SUCCESS;
}

/**
  Locate (and cache) the eSPI host protocol.
**/
STATIC
EFI_STATUS
EcEnsureEspi (
  VOID
  )
{
  EFI_STATUS  Status;

  if (mEspi == NULL) {
    Status = gBS->LocateProtocol (
                    &gSpacemitEspiProtocolGuid,
                    NULL,
                    (VOID **)&mEspi
                    );
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "EcLib: LocateProtocol(eSPI) failed: %r\n", Status));
      return Status;
    }
  }

  if (!mEspi->LinkReady (mEspi)) {
    DEBUG ((DEBUG_WARN, "EcLib: eSPI link not ready, attempting recovery\n"));
    Status = mEspi->Recover (mEspi);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "EcLib: eSPI recovery failed: %r\n", Status));
      return Status;
    }

    if (!mEspi->LinkReady (mEspi)) {
      DEBUG ((DEBUG_WARN, "EcLib: eSPI link still not ready after recovery\n"));
      return EFI_NOT_READY;
    }
  }

  DEBUG ((DEBUG_VERBOSE, "EcLib: eSPI protocol located, link ready\n"));
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EcReadStatus (
  OUT UINT8  *EcStatus
  )
{
  return mEspi->IoRead8 (mEspi, EC_SC_PORT, EcStatus);
}

//
// Wait until EC_SC has the masked bit(s) at the desired level.
//
STATIC
EFI_STATUS
EcWaitStatus (
  IN UINT8                          Mask,
  IN BOOLEAN                        Set,
  IN CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  UINT8       EcStatus;
  EFI_STATUS  Status;

  EcStatus = 0;
  DEBUG ((
    DEBUG_VERBOSE,
    "EcLib: WaitStatus enter mask=0x%02x want=%a\n",
    Mask,
    Set ? "set" : "clear"
    ));

  while (!EcDeadlineExpired (Deadline)) {
    Status = EcReadStatus (&EcStatus);
    if (EFI_ERROR (Status)) {
      DEBUG ((
        DEBUG_ERROR,
        "EcLib: WaitStatus read failed: %r\n",
        Status
        ));
      return Status;
    }

    //
    // A status of 0xFF is a floating / undriven read: the EC is not answering
    // the eSPI peripheral-channel I/O cycle (no device, or its ACPI-EC endpoint
    // is not being serviced). It is never a valid EC_SC value (reserved bits
    // 2/6/7 cannot all be set), and the handshake can never progress. Bail out
    // immediately instead of consuming the remaining transaction deadline.
    //
    if (EcStatus == EC_STATUS_NO_RESPONSE) {
      DEBUG ((
        DEBUG_ERROR,
        "EcLib: WaitStatus EC_SC=0xFF - EC not responding on "
        "eSPI PC channel\n"
        ));
      return EFI_NO_RESPONSE;
    }

    if (Set) {
      if ((EcStatus & Mask) == Mask) {
        DEBUG ((
          DEBUG_VERBOSE,
          "EcLib: WaitStatus ok (set) EC_SC=0x%02x\n",
          EcStatus
          ));
        return EFI_SUCCESS;
      }
    } else {
      if ((EcStatus & Mask) == 0) {
        DEBUG ((
          DEBUG_VERBOSE,
          "EcLib: WaitStatus ok (clear) EC_SC=0x%02x\n",
          EcStatus
          ));
        return EFI_SUCCESS;
      }
    }

    MicroSecondDelay (EC_POLL_STEP_US);
  }

  DEBUG ((
    DEBUG_ERROR,
    "EcLib: WaitStatus TIMEOUT mask=0x%02x want=%a last EC_SC=0x%02x\n",
    Mask,
    Set ? "set" : "clear",
    EcStatus
    ));
  return EFI_TIMEOUT;
}

STATIC
EFI_STATUS
EcWriteCmd (
  IN UINT8                          Cmd,
  IN CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  EFI_STATUS  Status;

  Status = EcWaitStatus (EC_FLAG_IBF, FALSE, Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  return mEspi->IoWrite8 (mEspi, EC_SC_PORT, Cmd);
}

STATIC
EFI_STATUS
EcWriteData (
  IN UINT8                          Data,
  IN CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  EFI_STATUS  Status;

  Status = EcWaitStatus (EC_FLAG_IBF, FALSE, Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  return mEspi->IoWrite8 (mEspi, EC_DATA_PORT, Data);
}

STATIC
EFI_STATUS
EcReadData (
  OUT UINT8                         *Data,
  IN  CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  EFI_STATUS  Status;

  Status = EcWaitStatus (EC_FLAG_OBF, TRUE, Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  return mEspi->IoRead8 (mEspi, EC_DATA_PORT, Data);
}

//
// Discard a bounded number of response bytes left by a timed-out transaction.
// Otherwise a late OBF byte can be mistaken for the first response of the next
// command. A persistent OBF is a protocol fault, not an unbounded drain loop.
//
STATIC
EFI_STATUS
EcDrainOutputBuffer (
  IN CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  EFI_STATUS  Status;
  UINT8       EcStatus;
  UINT8       StaleData;
  UINTN       Count;

  for (Count = 0; Count < EC_STALE_OBF_MAX_BYTES; Count++) {
    if (EcDeadlineExpired (Deadline)) {
      return EFI_TIMEOUT;
    }

    Status = EcReadStatus (&EcStatus);
    if (EFI_ERROR (Status)) {
      return Status;
    }

    if (EcStatus == EC_STATUS_NO_RESPONSE) {
      return EFI_NO_RESPONSE;
    }

    if ((EcStatus & EC_FLAG_OBF) == 0) {
      return EFI_SUCCESS;
    }

    Status = mEspi->IoRead8 (mEspi, EC_DATA_PORT, &StaleData);
    if (EFI_ERROR (Status)) {
      return Status;
    }

    DEBUG ((
      DEBUG_WARN,
      "EcLib: discarded stale OBF byte 0x%02x\n",
      StaleData
      ));
  }

  DEBUG ((DEBUG_ERROR, "EcLib: OBF remained set after bounded drain\n"));
  return EFI_DEVICE_ERROR;
}

STATIC
EFI_STATUS
EFIAPI
EcGetStatusInternal (
  OUT UINT8  *EcStatus
  )
{
  if (EcStatus == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  return EcReadStatus (EcStatus);
}

STATIC
EFI_STATUS
EFIAPI
EcReadInternal (
  IN  UINT8  Index,
  OUT UINT8  *Value,
  IN  CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  EFI_STATUS  Status;

  if (Value == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  DEBUG ((DEBUG_VERBOSE, "EcLib: EcRead(0x%02x) enter\n", Index));

  DEBUG ((DEBUG_VERBOSE, "EcLib: EcRead -> WriteCmd(RD_EC 0x80)\n"));
  Status = EcWriteCmd (EC_CMD_READ, Deadline);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "EcLib: EcRead WriteCmd failed: %r\n", Status));
    return Status;
  }

  DEBUG ((DEBUG_VERBOSE, "EcLib: EcRead -> WriteData(index 0x%02x)\n", Index));
  Status = EcWriteData (Index, Deadline);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "EcLib: EcRead WriteData failed: %r\n", Status));
    return Status;
  }

  DEBUG ((DEBUG_VERBOSE, "EcLib: EcRead -> ReadData\n"));
  Status = EcReadData (Value, Deadline);
  DEBUG ((
    DEBUG_VERBOSE,
    "EcLib: EcRead done: %r value=0x%02x\n",
    Status,
    EFI_ERROR (Status) ? EC_STATUS_NO_RESPONSE : *Value
    ));
  return Status;
}

STATIC
EFI_STATUS
EFIAPI
EcWriteInternal (
  IN UINT8                          Index,
  IN UINT8                          Value,
  IN CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  EFI_STATUS  Status;

  Status = EcWriteCmd (EC_CMD_WRITE, Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcWriteData (Index, Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcWriteData (Value, Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  return EcWaitStatus (EC_FLAG_IBF, FALSE, Deadline);
}

STATIC
EFI_STATUS
EFIAPI
EcQueryInternal (
  OUT UINT8                         *QueryValue,
  IN  CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  EFI_STATUS  Status;
  UINT8       EcStatus;

  if (QueryValue == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Status = EcReadStatus (&EcStatus);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (EcStatus == EC_STATUS_NO_RESPONSE) {
    return EFI_NO_RESPONSE;
  }

  if ((EcStatus & EC_FLAG_SCI) == 0U) {
    *QueryValue = 0U;
    return EFI_SUCCESS;
  }

  Status = EcWriteCmd (EC_CMD_QUERY, Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  return EcReadData (QueryValue, Deadline);
}

STATIC
EFI_STATUS
EFIAPI
EcClaimAcpiInternal (
  OUT BOOLEAN                        *Pending,
  IN  CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  EFI_STATUS  Status;
  UINT8       ClaimStatus;

  if (Pending == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *Pending = FALSE;

  DEBUG ((DEBUG_INFO, "EcLib: EcClaimAcpi -> WriteCmd(0xAC)\n"));
  Status = EcWriteCmd (EC_CMD_OEM_CLAIM_ACPI, Deadline);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "EcLib: EcClaimAcpi WriteCmd failed: %r\n", Status));
    return Status;
  }

  Status = EcReadData (&ClaimStatus, Deadline);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "EcLib: EcClaimAcpi read status failed: %r\n", Status));
    return Status;
  }

  switch (ClaimStatus) {
    case EC_CLAIM_STATUS_ACCEPTED:
    case EC_CLAIM_STATUS_ALREADY_ACPI:
      DEBUG ((DEBUG_INFO, "EcLib: ACPI host interface claimed (status=0x%02x)\n", ClaimStatus));
      return EFI_SUCCESS;

    case EC_CLAIM_STATUS_BUSY:
      DEBUG ((DEBUG_WARN, "EcLib: ACPI claim rejected; another host interface owns the EC\n"));
      return EFI_ACCESS_DENIED;

    case EC_CLAIM_STATUS_PENDING:
      *Pending = TRUE;
      DEBUG ((DEBUG_VERBOSE, "EcLib: ACPI claim is still pending\n"));
      return EFI_NOT_READY;

    default:
      DEBUG ((DEBUG_ERROR, "EcLib: invalid ACPI claim response 0x%02x\n", ClaimStatus));
      return EFI_DEVICE_ERROR;
  }
}

STATIC
UINT64
EcGetElapsedMicroseconds (
  IN CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  return GetTimeInNanoSecond (EcDeadlineElapsedTicks (Deadline)) / 1000U;
}

STATIC
EFI_STATUS
EFIAPI
EcGetVersionInternal (
  OUT UINT8  *Major,
  OUT UINT8  *Minor,
  IN  CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  EFI_STATUS  Status;

  if ((Major == NULL) || (Minor == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  //
  // OEM "Get EC Version" (0x90): pure command, no attached data. The EC pushes
  // two response bytes (major first, then sub) which we drain with the standard
  // OBF handshake.
  //
  DEBUG ((DEBUG_INFO, "EcLib: EcGetVersion -> WriteCmd(0x90)\n"));
  Status = EcWriteCmd (EC_CMD_OEM_GET_VERSION, Deadline);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "EcLib: EcGetVersion WriteCmd failed: %r\n", Status));
    return Status;
  }

  Status = EcReadData (Major, Deadline);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "EcLib: EcGetVersion read major failed: %r\n", Status));
    return Status;
  }

  Status = EcReadData (Minor, Deadline);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "EcLib: EcGetVersion read sub failed: %r\n", Status));
    return Status;
  }

  DEBUG ((DEBUG_INFO, "EcLib: EcGetVersion done: V%02x.%02x\n", *Major, *Minor));
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
EcEnableAcpiEventsInternal (
  IN CONST EC_TRANSACTION_DEADLINE  *Deadline
  )
{
  EFI_STATUS  Status;

  DEBUG ((DEBUG_INFO, "EcLib: EnableAcpiEvents -> WriteCmd(0xAD)\n"));
  Status = EcWriteCmd (EC_CMD_OEM_ENABLE_ACPI_EVENTS, Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // The command has no response byte.  Do not hand the controller to the OS
  // until the EC has consumed it and cleared IBF.
  return EcWaitStatus (EC_FLAG_IBF, FALSE, Deadline);
}

//
// ACPI EC transactions are multi-step handshakes over a shared I/O window.
// Protocol discovery and link recovery may invoke boot services or wait for
// hardware, so all operations run at the caller's TPL. EcHostDxe owns
// serialization; callers must not use raw diagnostics during an update.
//
EFI_STATUS
EFIAPI
SpacemitEcGetStatus (
  OUT UINT8  *EcStatus
  )
{
  EFI_STATUS  Status;

  if (EcStatus == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Status = EcEnsureEspi ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcGetStatusInternal (EcStatus);
  return Status;
}

EFI_STATUS
EFIAPI
SpacemitEcRead (
  IN  UINT8  Index,
  OUT UINT8  *Value
  )
{
  EFI_STATUS               Status;
  EC_TRANSACTION_DEADLINE  Deadline;

  if (Value == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Status = EcEnsureEspi ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDeadlineStart (&Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDrainOutputBuffer (&Deadline);
  if (!EFI_ERROR (Status)) {
    Status = EcReadInternal (Index, Value, &Deadline);
  }

  return Status;
}

EFI_STATUS
EFIAPI
SpacemitEcWrite (
  IN UINT8  Index,
  IN UINT8  Value
  )
{
  EFI_STATUS               Status;
  EC_TRANSACTION_DEADLINE  Deadline;

  Status = EcEnsureEspi ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDeadlineStart (&Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDrainOutputBuffer (&Deadline);
  if (!EFI_ERROR (Status)) {
    Status = EcWriteInternal (Index, Value, &Deadline);
  }

  return Status;
}

EFI_STATUS
EFIAPI
SpacemitEcQuery (
  OUT UINT8  *QueryValue
  )
{
  EFI_STATUS               Status;
  EC_TRANSACTION_DEADLINE  Deadline;

  if (QueryValue == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Status = EcEnsureEspi ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDeadlineStart (&Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDrainOutputBuffer (&Deadline);
  if (!EFI_ERROR (Status)) {
    Status = EcQueryInternal (QueryValue, &Deadline);
  }

  return Status;
}

EFI_STATUS
EFIAPI
SpacemitEcClaimAcpi (
  VOID
  )
{
  EFI_STATUS               Status;
  BOOLEAN                  Pending;
  UINT64                   ElapsedUs;
  UINTN                    Attempt;
  EC_TRANSACTION_DEADLINE  Deadline;

  Status = EcEnsureEspi ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDeadlineStart (&Deadline);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "EcLib: performance counter is unavailable\n"));
    return Status;
  }

  Attempt = 0;

  do {
    Attempt++;
    Pending = FALSE;
    Status  = EcDrainOutputBuffer (&Deadline);
    if (!EFI_ERROR (Status)) {
      Status = EcClaimAcpiInternal (&Pending, &Deadline);
    }

    if (!Pending) {
      return Status;
    }

    //
    // A PENDING response completes this EC transaction.  Wait at the caller's
    // TPL so event notifications are not blocked between complete attempts.
    //
    if (Attempt >= EC_CLAIM_MAX_ATTEMPTS) {
      DEBUG ((DEBUG_ERROR, "EcLib: ACPI claim exceeded maximum attempts\n"));
      return EFI_TIMEOUT;
    }

    ElapsedUs = EcGetElapsedMicroseconds (&Deadline);
    if (ElapsedUs >= EC_CLAIM_TIMEOUT_US) {
      DEBUG ((DEBUG_ERROR, "EcLib: ACPI claim timed out while pending\n"));
      return EFI_TIMEOUT;
    }

    if ((EC_CLAIM_TIMEOUT_US - ElapsedUs) < EC_CLAIM_RETRY_STEP_US) {
      MicroSecondDelay ((UINTN)(EC_CLAIM_TIMEOUT_US - ElapsedUs));
    } else {
      MicroSecondDelay (EC_CLAIM_RETRY_STEP_US);
    }

    if (EcGetElapsedMicroseconds (&Deadline) >= EC_CLAIM_TIMEOUT_US)
    {
      DEBUG ((DEBUG_ERROR, "EcLib: ACPI claim timed out while pending\n"));
      return EFI_TIMEOUT;
    }
  } while (TRUE);
}

EFI_STATUS
EFIAPI
SpacemitEcEnableAcpiEvents (
  VOID
  )
{
  EFI_STATUS               Status;
  EC_TRANSACTION_DEADLINE  Deadline;

  Status = EcEnsureEspi ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDeadlineStart (&Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDrainOutputBuffer (&Deadline);
  if (!EFI_ERROR (Status)) {
    Status = EcEnableAcpiEventsInternal (&Deadline);
  }

  return Status;
}

EFI_STATUS
EFIAPI
SpacemitEcGetVersion (
  OUT UINT8  *Major,
  OUT UINT8  *Minor
  )
{
  EFI_STATUS               Status;
  EC_TRANSACTION_DEADLINE  Deadline;

  if ((Major == NULL) || (Minor == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  Status = EcEnsureEspi ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDeadlineStart (&Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDrainOutputBuffer (&Deadline);
  if (!EFI_ERROR (Status)) {
    Status = EcGetVersionInternal (Major, Minor, &Deadline);
  }

  return Status;
}

EFI_STATUS
EFIAPI
SpacemitEcHostRequest (
  IN CONST UINT8  Request[8],
  OUT UINT8       Response[32]
  )
{
  EFI_STATUS               Status;
  EC_TRANSACTION_DEADLINE  Deadline;
  UINTN                    Index;

  if ((Request == NULL) || (Response == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  Status = EcEnsureEspi ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDeadlineStart (&Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDrainOutputBuffer (&Deadline);
  if (!EFI_ERROR (Status)) {
    Status = EcWriteCmd (0xAE, &Deadline);
  }

  for (Index = 0; !EFI_ERROR (Status) && (Index < 8); Index++) {
    Status = EcWriteData (Request[Index], &Deadline);
  }

  for (Index = 0; !EFI_ERROR (Status) && (Index < 32); Index++) {
    Status = EcReadData (&Response[Index], &Deadline);
  }

  return Status;
}

/**
  Exchange a fixed OEM 0xAF I2C request and response without electing a host mode.

  The caller must serialize EC port access at or below TPL_CALLBACK. A submit
  only queues EC work; the caller obtains completion with a poll request.

  @param[in]  Request   24-byte request packet.
  @param[out] Response  24-byte response packet, valid on success.

  @retval EFI_SUCCESS            The packet exchange completed.
  @retval EFI_INVALID_PARAMETER  A buffer is NULL.
  @retval EFI_UNSUPPORTED        The EC timer is unavailable.
  @retval EFI_TIMEOUT            The exchange deadline expired.
  @return                        Error returned while enabling eSPI.
**/
EFI_STATUS
EFIAPI
SpacemitEcI2cRequest (
  IN CONST UINT8  Request[24],
  OUT UINT8       Response[24]
  )
{
  EFI_STATUS               Status;
  EC_TRANSACTION_DEADLINE  Deadline;
  UINTN                    Index;

  if ((Request == NULL) || (Response == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  Status = EcEnsureEspi ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDeadlineStart (&Deadline);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EcDrainOutputBuffer (&Deadline);
  if (!EFI_ERROR (Status)) {
    Status = EcWriteCmd (0xAF, &Deadline);
  }

  for (Index = 0; !EFI_ERROR (Status) && (Index < 24); Index++) {
    Status = EcWriteData (Request[Index], &Deadline);
  }

  for (Index = 0; !EFI_ERROR (Status) && (Index < 24); Index++) {
    Status = EcReadData (&Response[Index], &Deadline);
  }

  return Status;
}
