/** @file
 *
 *  SpacemiT Embedded Controller (ACPI EC) access library.
 *
 *  Implements the standard ACPI EC host interface (command/status port 0x66,
 *  data port 0x62, IBF/OBF handshake) on top of the SpacemiT eSPI host
 *  protocol.
 *
 *  Transactions are bounded and non-reentrant. EcHostDxe serializes the EC
 *  command/data ports across firmware clients. These low-level operations do
 *  not raise TPL; callers must use BSP context at or below TPL_CALLBACK and
 *  must not run raw diagnostics while an update session is owned.
 *
 *  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#ifndef SPACEMIT_EC_LIB_H_
#define SPACEMIT_EC_LIB_H_

#include <Uefi.h>

/**
  Read the EC status register (EC_SC, port 0x66).

  @param[out] EcStatus  The raw 8-bit EC status (OBF/IBF/BURST/SCI_EVT...).
                        The primitive returns the byte unchanged. On this
                        platform 0xFF is reserved as the undriven/no-response
                        value and must not be treated as a normal EC status.

  @retval EFI_SUCCESS            Status read.
  @retval EFI_INVALID_PARAMETER  EcStatus is NULL.
  @retval EFI_NOT_FOUND          The eSPI protocol is unavailable.
  @retval EFI_NOT_READY          eSPI link remains unavailable after recovery.
  @retval EFI_DEVICE_ERROR       eSPI recovery or I/O failure.
**/
EFI_STATUS
EFIAPI
SpacemitEcGetStatus (
  OUT UINT8  *EcStatus
  );

/**
  Read a byte from EC RAM at the given index (RD_EC command 0x80).

  Index 0 contains the EC version only after ACPI mode has been entered and
  the EC OpRegion cache has been refreshed.  Use SpacemitEcGetVersion() when
  the version is needed before that transition.

  @param[in]  Index  EC RAM offset.
  @param[out] Value  Value read.

  @retval EFI_SUCCESS            Value read.
  @retval EFI_INVALID_PARAMETER  Value is NULL.
  @retval EFI_NOT_FOUND          The eSPI protocol is unavailable.
  @retval EFI_TIMEOUT            Handshake timed out.
  @retval EFI_NOT_READY          eSPI link not ready.
  @retval EFI_NO_RESPONSE        EC_SC is floating; the EC is not answering.
  @retval EFI_UNSUPPORTED        A usable performance counter is unavailable.
  @retval EFI_DEVICE_ERROR       eSPI recovery or I/O failure.
**/
EFI_STATUS
EFIAPI
SpacemitEcRead (
  IN  UINT8  Index,
  OUT UINT8  *Value
  );

/**
  Write a byte to EC RAM at the given index (WR_EC command 0x81).

  @param[in] Index  EC RAM offset.
  @param[in] Value  Value to write.

  @retval EFI_SUCCESS       Value written.
  @retval EFI_NOT_FOUND     The eSPI protocol is unavailable.
  @retval EFI_TIMEOUT       Handshake timed out.
  @retval EFI_NOT_READY     eSPI link not ready.
  @retval EFI_NO_RESPONSE   EC_SC is floating; the EC is not answering.
  @retval EFI_UNSUPPORTED   A usable performance counter is unavailable.
  @retval EFI_DEVICE_ERROR  eSPI recovery or I/O failure.
**/
EFI_STATUS
EFIAPI
SpacemitEcWrite (
  IN UINT8  Index,
  IN UINT8  Value
  );

/**
  Query the EC for a pending event (QR_EC command 0x84).

  @param[out] QueryValue  The returned _Qxx event number (0 if none).

  @retval EFI_SUCCESS            Query completed.
  @retval EFI_INVALID_PARAMETER  QueryValue is NULL.
  @retval EFI_NOT_FOUND          The eSPI protocol is unavailable.
  @retval EFI_TIMEOUT            Handshake timed out.
  @retval EFI_NOT_READY          eSPI link not ready.
  @retval EFI_NO_RESPONSE        EC_SC is floating; the EC is not answering.
  @retval EFI_UNSUPPORTED        A usable performance counter is unavailable.
  @retval EFI_DEVICE_ERROR       eSPI recovery or I/O failure.
**/
EFI_STATUS
EFIAPI
SpacemitEcQuery (
  OUT UINT8  *QueryValue
  );

/**
  Claim the EC ACPI host interface for the current host boot epoch.

  The EC returns a one-byte status for OEM command 0xAC. A newly accepted
  claim and an idempotent repeated ACPI claim both succeed. A claim rejected
  because another host interface owns the EC returns EFI_ACCESS_DENIED. While
  the EC reports that its ACPI resources are still being initialized, the
  command is retried with a bounded total timeout.

  @retval EFI_SUCCESS        ACPI mode was claimed or was already active.
  @retval EFI_ACCESS_DENIED  Another host interface owns the EC.
  @retval EFI_NOT_FOUND      The eSPI protocol is unavailable.
  @retval EFI_TIMEOUT        Handshake or bounded pending retry timed out.
  @retval EFI_NOT_READY      eSPI link not ready.
  @retval EFI_NO_RESPONSE    EC_SC is floating; the EC is not answering.
  @retval EFI_UNSUPPORTED    A usable performance counter is unavailable.
  @retval EFI_DEVICE_ERROR   Invalid claim response or eSPI I/O failure.
**/
EFI_STATUS
EFIAPI
SpacemitEcClaimAcpi (
  VOID
  );

/**
  Enable ACPI SCI event delivery using the board command 0xAD.

  The command has no response byte.  The library waits for the EC to consume
  it before returning so a subsequent ReadyToBoot handoff cannot race the
  EC's command parser.

  @retval EFI_SUCCESS        ACPI SCI delivery was enabled.
  @retval EFI_NOT_FOUND      The eSPI protocol is unavailable.
  @retval EFI_TIMEOUT        The EC did not consume the command in time.
  @retval EFI_NOT_READY      eSPI link not ready.
  @retval EFI_NO_RESPONSE    EC_SC is floating; the EC is not answering.
  @retval EFI_UNSUPPORTED    A usable performance counter is unavailable.
  @retval EFI_DEVICE_ERROR   eSPI recovery or I/O failure.
**/
EFI_STATUS
EFIAPI
SpacemitEcEnableAcpiEvents (
  VOID
  );

/**
  Read the EC firmware version via the OEM ACPI command 0x90 ("Get EC Version").

  Command 0x90 is serviced by CSCE2010 board-level firmware that supports this
  OEM command and does not require ACPI mode.  Callers must check the returned
  EFI_STATUS before using Major and Minor.

  @param[out] Major  EC main version byte.
  @param[out] Minor  EC sub version byte.

  @retval EFI_SUCCESS            Version read (Major.Minor valid).
  @retval EFI_INVALID_PARAMETER  Major or Minor is NULL.
  @retval EFI_NOT_FOUND          The eSPI protocol is unavailable.
  @retval EFI_TIMEOUT            Handshake timed out.
  @retval EFI_NOT_READY          eSPI link not ready.
  @retval EFI_NO_RESPONSE        EC_SC floating (0xFF), EC not answering.
  @retval EFI_UNSUPPORTED        A usable performance counter is unavailable.
  @retval EFI_DEVICE_ERROR       eSPI recovery or I/O failure.
**/
EFI_STATUS
EFIAPI
SpacemitEcGetVersion (
  OUT UINT8  *Major,
  OUT UINT8  *Minor
  );

/**
  Perform the fixed OEM 0xAE neutral update-control exchange.
  Caller must serialize the entire exchange through EcHostDxe. This function
  does not raise TPL and is independent of ACPI ownership. Request and response
  buffers contain the fixed OEM control-channel wire representation.
**/
EFI_STATUS
EFIAPI
SpacemitEcHostRequest (
  IN CONST UINT8  Request[8],
  OUT UINT8       Response[32]
  );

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
  );

#endif /* SPACEMIT_EC_LIB_H_ */
