/** @file
  Fixed-platform EC ownership and neutral update-session manager.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Uefi.h>
#include <Guid/EventGroup.h>
#include <Guid/PlatformHasAcpi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <Library/SpacemitEcLib.h>
#include <Library/TimerLib.h>
#include <Library/SynchronizationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Protocol/EcHost.h>
#include <Protocol/Espi.h>

#define EC_CONTROL_REVISION  1
#define EC_CONTROL_CAPS      0
#define EC_CONTROL_BEGIN     1
#define EC_CONTROL_STATUS    2
#define EC_CONTROL_END       3
#define EC_STATE_DISCOVERY   1
#define EC_STATE_ACPI        4
#define EC_STATE_CROSEC      5
#define EC_STATE_UPDATE      8
#define EC_WAIT_US           3000000ULL
#define EC_RECOVERY_US       30000000ULL

typedef struct {
  SPACEMIT_EC_HOST_PROTOCOL    Protocol;
  SPACEMIT_ESPI_PROTOCOL       *Espi;
  volatile UINT32              InCall;
  BOOLEAN                      Exiting;
  BOOLEAN                      Updating;
  BOOLEAN                      Orphaned;
  BOOLEAN                      AcpiClaimed;
  BOOLEAN                      AcpiPending;
  BOOLEAN                      SciEnabled;
  BOOLEAN                      HandoffPending;
  BOOLEAN                      Recovered;
  UINT32                       CookieSequence;
  UINT16                       I2cSequence;
  EC_HOST_SESSION              Session;
  EFI_EVENT                    ExitEvent;
} EC_HOST_PRIVATE;
#define PRIVATE(a)  BASE_CR (a, EC_HOST_PRIVATE, Protocol)

typedef struct {
  UINT64    Start;
  UINT64    First;
  UINT64    Last;
} EC_DEADLINE;

STATIC UINT16
Read16 (
  CONST UINT8  *P
  )
{
  return (UINT16)(P[0] | ((UINT16)P[1] << 8));
}

STATIC UINT32
Read32 (
  CONST UINT8  *P
  )
{
  return (UINT32)P[0] | ((UINT32)P[1] << 8) |
         ((UINT32)P[2] << 16) | ((UINT32)P[3] << 24);
}

STATIC BOOLEAN
StartDeadline (
  EC_DEADLINE  *D
  )
{
  if (GetPerformanceCounterProperties (&D->First, &D->Last) == 0) {
    return FALSE;
  }

  D->Start = GetPerformanceCounter ();
  return D->First != D->Last;
}

STATIC BOOLEAN
Expired (
  CONST EC_DEADLINE  *D,
  UINT64             Us
  )
{
  UINT64  Now;
  UINT64  Delta;

  Now = GetPerformanceCounter ();
  if (D->First < D->Last) {
    Delta = (Now >= D->Start) ? Now - D->Start :
            (D->Last - D->Start) + (Now - D->First) + 1;
  } else {
    Delta = (Now <= D->Start) ? D->Start - Now :
            (D->Start - D->Last) + (D->First - Now) + 1;
  }

  return GetTimeInNanoSecond (Delta) / 1000 >= Us;
}

STATIC EFI_STATUS
Enter (
  EC_HOST_PRIVATE  *P
  )
{
  if (EfiGetCurrentTpl () > TPL_CALLBACK) {
    return EFI_UNSUPPORTED;
  }

  if (InterlockedCompareExchange32 (&P->InCall, 0, 1) != 0) {
    return EFI_NOT_READY;
  }

  if (P->Exiting) {
    P->InCall = 0;
    return EFI_ACCESS_DENIED;
  }

  return EFI_SUCCESS;
}

STATIC VOID
Leave (
  EC_HOST_PRIVATE  *P
  )
{
  InterlockedCompareExchange32 (&P->InCall, 1, 0);
}

STATIC BOOLEAN
NormalState (
  UINT8  State
  )
{
  return (State == EC_STATE_DISCOVERY) || (State == EC_STATE_ACPI) ||
         (State == EC_STATE_CROSEC);
}

STATIC EFI_STATUS
Control (
  UINT8                 Op,
  UINT32                Cookie,
  EC_HOST_CAPABILITIES  *Caps,
  UINT32                *ActiveCookie
  )
{
  UINT8       Request[8];
  UINT8       Response[32];
  EFI_STATUS  Status;

  ZeroMem (Request, sizeof (Request));
  Request[0] = EC_CONTROL_REVISION;
  Request[1] = Op;
  Request[4] = (UINT8)Cookie;
  Request[5] = (UINT8)(Cookie >> 8);
  Request[6] = (UINT8)(Cookie >> 16);
  Request[7] = (UINT8)(Cookie >> 24);
  Status     = SpacemitEcHostRequest (Request, Response);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if ((CompareMem (Response, "ECU1", 4) != 0) ||
      (Response[4] != EC_CONTROL_REVISION) ||
      (Read32 (&Response[28]) != 0))
  {
    return EFI_PROTOCOL_ERROR;
  }

  ZeroMem (Caps, sizeof (*Caps));
  Caps->Revision          = Response[4];
  Caps->State             = Response[6];
  Caps->NormalMode        = Response[7];
  *ActiveCookie           = Read32 (&Response[8]);
  Caps->Epoch             = Read16 (&Response[12]);
  Caps->Capabilities      = Read16 (&Response[14]);
  Caps->MaximumImageSize  = Read32 (&Response[16]);
  Caps->MaximumPacketSize = Read16 (&Response[20]);
  Caps->WindowSize        = Read16 (&Response[22]);
  Caps->IdleLeaseMs       = Read32 (&Response[24]);
  if (((Caps->Capabilities & EC_HOST_CAP_NEUTRAL_UPDATE) != EC_HOST_CAP_NEUTRAL_UPDATE) ||
      (Caps->MaximumImageSize != EC_HOST_MAX_IMAGE_SIZE) ||
      (Caps->MaximumPacketSize < EC_HOST_MAX_PACKET) ||
      (Caps->WindowSize != EC_HOST_MMBI_SIZE) ||
      (Caps->IdleLeaseMs < 1000) || (Caps->State > 9))
  {
    return EFI_UNSUPPORTED;
  }

  switch (Response[5]) {
    case 0: return EFI_SUCCESS;
    case 1: return EFI_ALREADY_STARTED;
    case 2: return EFI_NOT_READY;
    case 3: return EFI_UNSUPPORTED;
    case 4: return EFI_INVALID_PARAMETER;
    case 5: return EFI_ACCESS_DENIED;
    default: return EFI_DEVICE_ERROR;
  }
}

STATIC EFI_STATUS
Capabilities (
  EC_HOST_CAPABILITIES  *Caps
  )
{
  UINT32      ActiveCookie;
  UINT8       Major;
  UINT8       Minor;
  EFI_STATUS  Status;

  Status = Control (EC_CONTROL_CAPS, 0, Caps, &ActiveCookie);
  // An unknown 0xAE on legacy EC produces no reply. Require a working OEM
  // version command before classifying that timeout as legacy capability.
  if ((Status == EFI_TIMEOUT) &&
      !EFI_ERROR (SpacemitEcGetVersion (&Major, &Minor)))
  {
    ZeroMem (Caps, sizeof (*Caps));
    Caps->MaximumImageSize  = EC_HOST_MAX_IMAGE_SIZE;
    Caps->MaximumPacketSize = EC_HOST_MAX_PACKET;
    Caps->WindowSize        = EC_HOST_MMBI_SIZE;
    return EFI_SUCCESS;
  }

  return Status;
}

STATIC BOOLEAN
SessionMatches (
  EC_HOST_PRIVATE        *P,
  CONST EC_HOST_SESSION  *S
  )
{
  return P->Updating && (S != NULL) && (S->Cookie == P->Session.Cookie) &&
         (S->Epoch == P->Session.Epoch) && (S->Flags == P->Session.Flags);
}

STATIC EFI_STATUS
FinishAcpi (
  EC_HOST_PRIVATE  *P,
  BOOLEAN          Handoff
  )
{
  EFI_STATUS  Status;

  Status = SpacemitEcClaimAcpi ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  P->AcpiClaimed = TRUE;
  P->AcpiPending = FALSE;
  if (!Handoff) {
    return EFI_SUCCESS;
  }

  if ((P->Espi->Revision < SPACEMIT_ESPI_PROTOCOL_REVISION) ||
      (P->Espi->PrepareNativeHandoff == NULL))
  {
    return EFI_UNSUPPORTED;
  }

  Status = P->Espi->PrepareNativeHandoff (P->Espi);
  if (!EFI_ERROR (Status)) {
    Status = SpacemitEcEnableAcpiEvents ();
  }

  if (!EFI_ERROR (Status)) {
    P->SciEnabled     = TRUE;
    P->HandoffPending = FALSE;
    DEBUG ((DEBUG_INFO, "EcHostDxe: ACPI handoff complete; SCI enable command consumed\n"));
  }

  return Status;
}

STATIC EFI_STATUS
CloseSession (
  EC_HOST_PRIVATE  *P
  )
{
  EFI_STATUS            Status;
  EC_HOST_CAPABILITIES  Caps;
  EC_DEADLINE           Deadline;
  UINT32                Cookie;

  if ((P->Session.Flags & EC_HOST_SESSION_LEGACY) == 0) {
    if (!StartDeadline (&Deadline)) {
      return EFI_UNSUPPORTED;
    }

    do {
      Status = Control (EC_CONTROL_END, P->Session.Cookie, &Caps, &Cookie);
      if (!EFI_ERROR (Status) && (Cookie == 0) && NormalState (Caps.State)) {
        break;
      }

      if ((Status == EFI_ACCESS_DENIED) && (Cookie == 0) && NormalState (Caps.State)) {
        // Reset or lease expiry invalidated the token and already restored a
        // normal profile. No update owner remains to release on the EC.
        P->Recovered = TRUE;
        Status       = EFI_SUCCESS;
        break;
      }

      if ((Status != EFI_NOT_READY) && EFI_ERROR (Status)) {
        return Status;
      }

      gBS->Stall (10000);
    } while (!Expired (&Deadline, EC_WAIT_US));

    if (EFI_ERROR (Status) || (Cookie != 0) || !NormalState (Caps.State)) {
      return EFI_TIMEOUT;
    }

    DEBUG ((DEBUG_INFO, "EcHostDxe: update session closed, normal state=%u epoch=%u\n", Caps.State, Caps.Epoch));
  }

  if (P->AcpiPending || P->HandoffPending || (P->Recovered && P->AcpiClaimed)) {
    Status = FinishAcpi (P, P->HandoffPending || P->SciEnabled);
    if (EFI_ERROR (Status)) {
      return Status;
    }
  }

  P->Updating  = FALSE;
  P->Orphaned  = FALSE;
  P->Recovered = FALSE;
  ZeroMem (&P->Session, sizeof (P->Session));
  return EFI_SUCCESS;
}

STATIC EFI_STATUS
BeginSession (
  EC_HOST_PRIVATE  *P
  )
{
  EC_HOST_CAPABILITIES  Caps;
  EC_DEADLINE           Deadline;
  EFI_STATUS            Status;
  UINT32                Cookie;
  EC_HOST_SESSION       PreviousSession;
  BOOLEAN               PreviousUpdating;
  BOOLEAN               PreviousOrphaned;

  PreviousSession  = P->Session;
  PreviousUpdating = P->Updating;
  PreviousOrphaned = P->Orphaned;
  Status           = Capabilities (&Caps);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  P->CookieSequence++;
  if (P->CookieSequence == 0) {
    P->CookieSequence++;
  }

  P->Session.Cookie = P->CookieSequence;
  P->Session.Epoch  = Caps.Epoch;
  P->Session.Flags  = (UINT16)((P->AcpiClaimed ? EC_HOST_SESSION_ACPI : 0) |
                               (P->SciEnabled ? EC_HOST_SESSION_SCI : 0));
  if (Caps.Revision == 0) {
    // Compatibility is explicitly conditional on the runtime ACPI selection.
    VOID  *Acpi;
    Status = gBS->LocateProtocol (&gEdkiiPlatformHasAcpiGuid, NULL, &Acpi);
    if (EFI_ERROR (Status)) {
      return EFI_UNSUPPORTED;
    }

    Status = SpacemitEcClaimAcpi ();
    if (!EFI_ERROR (Status)) {
      P->Session.Flags |= EC_HOST_SESSION_LEGACY;
      P->AcpiClaimed    = TRUE;
      P->Updating       = TRUE;
      P->Orphaned       = FALSE;
    } else {
      P->Session = PreviousSession;
    }

    return Status;
  }

  if (!StartDeadline (&Deadline)) {
    return EFI_UNSUPPORTED;
  }

  // Treat a lost BEGIN reply as potentially accepted, so it is unwound by END.
  P->Updating = TRUE;
  P->Orphaned = TRUE;
  Status      = Control (EC_CONTROL_BEGIN, P->Session.Cookie, &Caps, &Cookie);
  if ((Status != EFI_NOT_READY) && EFI_ERROR (Status)) {
    if ((Status != EFI_TIMEOUT) && (Status != EFI_NO_RESPONSE) &&
        (Status != EFI_DEVICE_ERROR) && (Status != EFI_PROTOCOL_ERROR))
    {
      P->Session  = PreviousSession;
      P->Updating = PreviousUpdating;
      P->Orphaned = PreviousOrphaned;
    }

    return Status;
  }

  do {
    if (!EFI_ERROR (Status) && (Caps.State == EC_STATE_UPDATE) &&
        (Cookie == P->Session.Cookie) && (Caps.Epoch == P->Session.Epoch))
    {
      P->Orphaned = FALSE;
      return EFI_SUCCESS;
    }

    if ((Cookie != P->Session.Cookie) || (Caps.Epoch != P->Session.Epoch)) {
      return EFI_ACCESS_DENIED;
    }

    gBS->Stall (10000);
    Status = Control (EC_CONTROL_STATUS, P->Session.Cookie, &Caps, &Cookie);
    if ((Status != EFI_NOT_READY) && EFI_ERROR (Status)) {
      return Status;
    }
  } while (!Expired (&Deadline, EC_WAIT_US));

  return EFI_TIMEOUT;
}

STATIC EFI_STATUS EFIAPI
HostGetVersion (
  SPACEMIT_EC_HOST_PROTOCOL  *This,
  UINT8                      *Major,
  UINT8                      *Minor
  )
{
  EC_HOST_PRIVATE  *P;
  EFI_STATUS       Status;

  if ((This == NULL) || (Major == NULL) || (Minor == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  P      = PRIVATE (This);
  Status = Enter (P);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = P->Updating ? EFI_NOT_READY : SpacemitEcGetVersion (Major, Minor);
  Leave (P);
  return Status;
}

STATIC EFI_STATUS EFIAPI
HostGetCapabilities (
  SPACEMIT_EC_HOST_PROTOCOL  *This,
  EC_HOST_CAPABILITIES       *Caps
  )
{
  EC_HOST_PRIVATE  *P;
  EFI_STATUS       Status;

  if ((This == NULL) || (Caps == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  P      = PRIVATE (This);
  Status = Enter (P);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = Capabilities (Caps);
  Leave (P);
  return Status;
}

STATIC EFI_STATUS EFIAPI
HostAcquire (
  SPACEMIT_EC_HOST_PROTOCOL  *This,
  EC_HOST_SESSION            *Session
  )
{
  EC_HOST_PRIVATE  *P;
  EFI_STATUS       Status;

  if ((This == NULL) || (Session == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  ZeroMem (Session, sizeof (*Session));
  P      = PRIVATE (This);
  Status = Enter (P);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (P->Updating && P->Orphaned) {
    Status = CloseSession (P);
  } else if (P->Updating) {
    Status = EFI_ALREADY_STARTED;
  }

  if (!EFI_ERROR (Status)) {
    Status = BeginSession (P);
    if (!EFI_ERROR (Status)) {
      *Session = P->Session;
    } else if (P->Updating && P->Orphaned) {
      CloseSession (P);
    }
  }

  Leave (P);
  return Status;
}

STATIC EFI_STATUS EFIAPI
HostRelease (
  SPACEMIT_EC_HOST_PROTOCOL  *This,
  EC_HOST_SESSION            *Session
  )
{
  EC_HOST_PRIVATE  *P;
  EFI_STATUS       Status;

  if ((This == NULL) || (Session == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  P      = PRIVATE (This);
  Status = Enter (P);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (!SessionMatches (P, Session)) {
    Status = EFI_ACCESS_DENIED;
  } else {
    Status = CloseSession (P);
    if (!EFI_ERROR (Status)) {
      ZeroMem (Session, sizeof (*Session));
    } else {
      // The caller may return after a failed release. Retain ownership and
      // retry restoration before a later Acquire can begin a different update.
      P->Orphaned = TRUE;
    }
  }

  Leave (P);
  return Status;
}

STATIC EFI_STATUS EFIAPI
HostChannel (
  SPACEMIT_EC_HOST_PROTOCOL  *This,
  CONST EC_HOST_SESSION      *Session,
  EC_HOST_UPDATE_CHANNEL     *Channel
  )
{
  EC_HOST_PRIVATE       *P;
  EC_HOST_CAPABILITIES  Caps;
  UINT32                Cookie;
  EFI_STATUS            Status;

  if ((This == NULL) || (Session == NULL) || (Channel == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  P      = PRIVATE (This);
  Status = Enter (P);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (!SessionMatches (P, Session)) {
    Status = EFI_ACCESS_DENIED;
  } else if ((Session->Flags & EC_HOST_SESSION_LEGACY) == 0) {
    Status = Control (EC_CONTROL_STATUS, Session->Cookie, &Caps, &Cookie);
    if (!EFI_ERROR (Status) && ((Cookie != Session->Cookie) ||
                                (Caps.Epoch != Session->Epoch) || (Caps.State != EC_STATE_UPDATE)))
    {
      Status = EFI_ACCESS_DENIED;
    }
  }

  if (!EFI_ERROR (Status)) {
    Channel->Base              = (UINTN)FixedPcdGet64 (PcdEspiShmBaseAddress);
    Channel->Size              = EC_HOST_MMBI_SIZE;
    Channel->MaximumPacketSize = EC_HOST_MAX_PACKET;
  }

  Leave (P);
  return Status;
}

STATIC EFI_STATUS EFIAPI
HostRecover (
  SPACEMIT_EC_HOST_PROTOCOL  *This,
  EC_HOST_SESSION            *Session
  )
{
  EC_HOST_PRIVATE       *P;
  EFI_STATUS            Status;
  EC_DEADLINE           Deadline;
  EC_HOST_CAPABILITIES  Caps;
  UINTN                 LinkRecoveryAttempts;

  if ((This == NULL) || (Session == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  P      = PRIVATE (This);
  Status = Enter (P);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (!SessionMatches (P, Session)) {
    Status = EFI_ACCESS_DENIED;
    goto Done;
  }

  if (!StartDeadline (&Deadline)) {
    Status = EFI_UNSUPPORTED;
    goto Done;
  }

  LinkRecoveryAttempts = 0;
  do {
    Status = Capabilities (&Caps);
    if (!EFI_ERROR (Status) &&
        ((Caps.Revision == 0) || NormalState (Caps.State)))
    {
      Status = BeginSession (P);
      // Even a partially accepted recovery BEGIN changes the session token.
      // Return that token so the caller can attempt a matching release.
      *Session     = P->Session;
      P->Recovered = TRUE;
      goto Done;
    }

    if (((Status == EFI_NO_RESPONSE) || (Status == EFI_DEVICE_ERROR) ||
         (Status == EFI_TIMEOUT) || (Status == EFI_NOT_READY)) &&
        (LinkRecoveryAttempts < 3))
    {
      // SlaveReady records the earlier negotiation; it cannot prove the EC
      // retained peripheral-channel configuration across its firmware reset.
      // Recover the eSPI link while this host still owns the update. This is
      // controller/link reinitialization, not an EC MCU or system reset.
      LinkRecoveryAttempts++;
      DEBUG ((DEBUG_INFO, "EcHostDxe: renegotiate eSPI after EC activation (%u)\n", LinkRecoveryAttempts));
      P->Espi->Recover (P->Espi);
      gBS->Stall (100000);
    } else {
      gBS->Stall (20000);
    }
  } while (!Expired (&Deadline, EC_RECOVERY_US));

  Status = EFI_TIMEOUT;
Done:
  Leave (P);
  return Status;
}

/**
  Execute a bounded, mode-neutral EC I2C transfer.

  @param[in]  This       EC host protocol instance.
  @param[in]  Bus        EC master bus number.
  @param[in]  Address    Unshifted 7-bit slave address.
  @param[in]  WriteSize  Number of bytes to write, up to EC_HOST_I2C_MAX_BYTES.
  @param[in]  WriteData  Write buffer, or NULL when WriteSize is zero.
  @param[in]  ReadSize   Number of bytes to read, up to EC_HOST_I2C_MAX_BYTES.
  @param[out] ReadData   Read buffer, or NULL when ReadSize is zero.

  @return Status defined by EC_HOST_I2C_TRANSFER. Reads are copied only on success.
**/
STATIC
EFI_STATUS
EFIAPI
HostI2cTransfer (
  IN SPACEMIT_EC_HOST_PROTOCOL  *This,
  IN UINT8                      Bus,
  IN UINT8                      Address,
  IN UINTN                      WriteSize,
  IN CONST UINT8                *WriteData OPTIONAL,
  IN UINTN                      ReadSize,
  OUT UINT8                     *ReadData OPTIONAL
  )
{
  EC_HOST_PRIVATE  *Private;
  EC_DEADLINE      Deadline;
  EFI_STATUS       Status;
  UINT8            Request[24];
  UINT8            Response[24];

  if ((This == NULL) || (Address > 0x7F) ||
      ((WriteSize == 0) && (ReadSize == 0)) ||
      (WriteSize > EC_HOST_I2C_MAX_BYTES) ||
      (ReadSize > EC_HOST_I2C_MAX_BYTES) ||
      ((WriteSize != 0) && (WriteData == NULL)) ||
      ((ReadSize != 0) && (ReadData == NULL)))
  {
    return EFI_INVALID_PARAMETER;
  }

  Private = PRIVATE (This);
  Status  = Enter (Private);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (Private->Updating || Private->Orphaned) {
    Leave (Private);
    return EFI_ALREADY_STARTED;
  }

  if (!StartDeadline (&Deadline)) {
    Leave (Private);
    return EFI_UNSUPPORTED;
  }

  ZeroMem (Request, sizeof (Request));
  Request[0] = 1;
  Request[1] = Bus;
  Request[2] = Address;
  Request[3] = (UINT8)WriteSize;
  Request[4] = (UINT8)ReadSize;
  if (++Private->I2cSequence == 0) {
    ++Private->I2cSequence;
  }

  Request[6] = (UINT8)Private->I2cSequence;
  Request[7] = (UINT8)(Private->I2cSequence >> 8);
  if (WriteSize != 0) {
    CopyMem (&Request[8], WriteData, WriteSize);
  }

  do {
    Status = SpacemitEcI2cRequest (Request, Response);
    if (EFI_ERROR (Status)) {
      break;
    }

    if ((Response[0] != 1) || (Read16 (&Response[4]) != Private->I2cSequence) ||
        (Response[3] != 0) || (Read16 (&Response[6]) != 0))
    {
      Status = EFI_PROTOCOL_ERROR;
      break;
    }

    switch (Response[1]) {
      case 0:
        Status = (Response[2] == ReadSize) ? EFI_SUCCESS : EFI_PROTOCOL_ERROR;
        if (!EFI_ERROR (Status) && (ReadSize != 0)) {
          CopyMem (ReadData, &Response[8], ReadSize);
        }

        break;
      case 1:
        Status = EFI_INVALID_PARAMETER;
        break;
      case 2:
        Status = EFI_ALREADY_STARTED;
        break;
      case 3:
        Status = EFI_NO_RESPONSE;
        break;
      case 4:
        Status = EFI_TIMEOUT;
        break;
      case 6:
        Status = EFI_UNSUPPORTED;
        break;
      case 7:
        Status = EFI_NOT_READY;
        break;
      default:
        Status = EFI_DEVICE_ERROR;
        break;
    }

    if (Status != EFI_NOT_READY) {
      break;
    }

    Request[5] = 1; // Poll the same token; never resubmit a write.
    gBS->Stall (1000);
  } while (!Expired (&Deadline, 250000));

  if (Status == EFI_NOT_READY) {
    Status = EFI_TIMEOUT;
  }

  Leave (Private);
  return Status;
}
STATIC EFI_STATUS
AcpiOperation (
  EC_HOST_PRIVATE  *P,
  BOOLEAN          Handoff
  )
{
  EFI_STATUS  Status;
  VOID        *Acpi;

  Status = gBS->LocateProtocol (&gEdkiiPlatformHasAcpiGuid, NULL, &Acpi);
  if (EFI_ERROR (Status)) {
    return EFI_UNSUPPORTED;
  }

  // Record intent before the call gate: ReadyToBoot can be signalled by a
  // callback during a bounded transaction and will not necessarily repeat.
  P->AcpiPending = TRUE;
  if (Handoff) {
    P->HandoffPending = TRUE;
  }

  Status = Enter (P);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (P->Updating) {
    Status = EFI_NOT_READY;
  } else {
    Status = FinishAcpi (P, Handoff);
  }

  Leave (P);
  return Status;
}

STATIC EFI_STATUS EFIAPI
HostClaimAcpi (
  SPACEMIT_EC_HOST_PROTOCOL  *This
  )
{
  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  return AcpiOperation (PRIVATE (This), FALSE);
}

STATIC EFI_STATUS EFIAPI
HostHandoff (
  SPACEMIT_EC_HOST_PROTOCOL  *This
  )
{
  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  return AcpiOperation (PRIVATE (This), TRUE);
}

STATIC VOID EFIAPI
ExitBootServices (
  EFI_EVENT  Event,
  VOID       *Context
  )
{
  EC_HOST_PRIVATE  *P = Context;

  // No I/O, waiting, flash cancellation or interface transition at EBS.
  P->Exiting = TRUE;
}

EFI_STATUS EFIAPI
EcHostDxeEntryPoint (
  EFI_HANDLE        ImageHandle,
  EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EC_HOST_PRIVATE  *P;
  EFI_HANDLE       *Handles;
  UINTN            Count;
  EFI_STATUS       Status;
  UINT64           Base;

  Base = FixedPcdGet64 (PcdEspiShmBaseAddress);
  if ((Base > MAX_UINTN) || ((Base & 3) != 0) ||
      (FixedPcdGet64 (PcdEspiShmSize) < EC_HOST_MMBI_SIZE) ||
      (Base > MAX_UINTN - EC_HOST_MMBI_SIZE))
  {
    return EFI_UNSUPPORTED;
  }

  Status = gBS->LocateHandleBuffer (ByProtocol, &gSpacemitEspiProtocolGuid, NULL, &Count, &Handles);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // K3 has one EC. Never select an arbitrary controller on a future platform.
  if (Count != 1) {
    FreePool (Handles);
    return EFI_UNSUPPORTED;
  }

  P = AllocateZeroPool (sizeof (*P));
  if (P == NULL) {
    FreePool (Handles);
    return EFI_OUT_OF_RESOURCES;
  }

  P->Protocol.ControllerHandle = Handles[0];
  Status                       = gBS->HandleProtocol (Handles[0], &gSpacemitEspiProtocolGuid, (VOID **)&P->Espi);
  FreePool (Handles);
  if (EFI_ERROR (Status)) {
    FreePool (P);
    return Status;
  }

  P->CookieSequence              = (UINT32)GetPerformanceCounter () | 1;
  P->Protocol.Revision           = SPACEMIT_EC_HOST_PROTOCOL_REVISION;
  P->Protocol.GetCapabilities    = HostGetCapabilities;
  P->Protocol.GetVersion         = HostGetVersion;
  P->Protocol.AcquireUpdate      = HostAcquire;
  P->Protocol.ReleaseUpdate      = HostRelease;
  P->Protocol.GetUpdateChannel   = HostChannel;
  P->Protocol.RecoverUpdate      = HostRecover;
  P->Protocol.ClaimAcpi          = HostClaimAcpi;
  P->Protocol.PrepareAcpiHandoff = HostHandoff;
  P->Protocol.I2cTransfer        = HostI2cTransfer;
  P->I2cSequence                = (UINT16)GetPerformanceCounter ();
  Status                         = gBS->CreateEventEx (
                                          EVT_NOTIFY_SIGNAL,
                                          TPL_NOTIFY,
                                          ExitBootServices,
                                          P,
                                          &gEfiEventExitBootServicesGuid,
                                          &P->ExitEvent
                                          );
  if (!EFI_ERROR (Status)) {
    Status = gBS->InstallProtocolInterface (
                    &P->Protocol.ControllerHandle,
                    &gSpacemitEcHostProtocolGuid,
                    EFI_NATIVE_INTERFACE,
                    &P->Protocol
                    );
  }

  if (EFI_ERROR (Status)) {
    if (P->ExitEvent != NULL) {
      gBS->CloseEvent (P->ExitEvent);
    }

    FreePool (P);
  }

  return Status;
}
