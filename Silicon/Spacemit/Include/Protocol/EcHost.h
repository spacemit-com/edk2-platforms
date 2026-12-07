/** @file
  Serialized EC host access and temporary firmware-update sessions.

  This boot-services-only platform protocol is independent of ACPI/DT choice.
  All methods are called on the BSP at TPL_APPLICATION or TPL_CALLBACK. Calls
  never hold a spinlock or elevated TPL while polling hardware. A session is
  exclusive until ReleaseUpdate succeeds; it is not an authentication token.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef SPACEMIT_EC_HOST_PROTOCOL_H_
#define SPACEMIT_EC_HOST_PROTOCOL_H_
#include <Uefi.h>

#define SPACEMIT_EC_HOST_PROTOCOL_GUID \
  { 0x5cbb0b4a, 0xfbe1, 0x43c7, { 0xa0, 0xa4, 0x0a, 0x21, 0x88, 0xdc, 0x94, 0xa7 } }
// UEFI C ABI revision only; this value is never sent to the EC.
// Revision 1.1 appends I2cTransfer without changing the existing methods.
// EC_CONTROL_REVISION and the OEM wire formats remain unchanged. An EC
// without OEM 0xAF cannot provide I2C; callers must handle transfer failure.
#define SPACEMIT_EC_HOST_PROTOCOL_REVISION  0x00010001ULL
#define EC_HOST_SESSION_LEGACY              BIT0
#define EC_HOST_SESSION_ACPI                BIT1
#define EC_HOST_SESSION_SCI                 BIT2
#define EC_HOST_CAP_TEMPORARY_UPDATE        BIT0
#define EC_HOST_CAP_RESTORE_INTERFACE       BIT1
#define EC_HOST_CAP_PLDM_UPDATE             BIT2
#define EC_HOST_CAP_NEUTRAL_UPDATE          (BIT0 | BIT1 | BIT2)
#define EC_HOST_MAX_IMAGE_SIZE              0x3B400U
#define EC_HOST_MAX_PACKET                  340U
#define EC_HOST_MMBI_SIZE                   1024U

// The wire representation is outside this C ABI.
typedef struct {
  UINT32    Cookie;
  UINT16    Epoch;
  UINT16    Flags;
} EC_HOST_SESSION;

typedef struct {
  UINT16    Revision;
  UINT16    Capabilities;
  UINT32    MaximumImageSize;
  UINT16    MaximumPacketSize;
  UINT16    WindowSize;
  UINT32    IdleLeaseMs;
  UINT16    Epoch;
  UINT8     State;
  UINT8     NormalMode;
} EC_HOST_CAPABILITIES;

typedef struct {
  UINTN     Base;
  UINT32    Size;
  UINT16    MaximumPacketSize;
} EC_HOST_UPDATE_CHANNEL;

typedef struct _SPACEMIT_EC_HOST_PROTOCOL  SPACEMIT_EC_HOST_PROTOCOL;
typedef EFI_STATUS                         (EFIAPI *EC_HOST_GET_CAPABILITIES)(
  IN SPACEMIT_EC_HOST_PROTOCOL *This,
  OUT EC_HOST_CAPABILITIES *Capabilities
  );
typedef EFI_STATUS (EFIAPI *EC_HOST_ACQUIRE_UPDATE)(
  IN SPACEMIT_EC_HOST_PROTOCOL *This,
  OUT EC_HOST_SESSION *Session
  );
typedef EFI_STATUS (EFIAPI *EC_HOST_RELEASE_UPDATE)(
  IN SPACEMIT_EC_HOST_PROTOCOL *This,
  IN OUT EC_HOST_SESSION *Session
  );
typedef EFI_STATUS (EFIAPI *EC_HOST_GET_UPDATE_CHANNEL)(
  IN SPACEMIT_EC_HOST_PROTOCOL *This,
  IN CONST EC_HOST_SESSION *Session,
  OUT EC_HOST_UPDATE_CHANNEL *Channel
  );
// Only after a self-contained EC reset: keep host exclusivity, wait for the EC
// control channel to return, and replace the invalidated cookie/epoch. This
// never resets the EC or changes the system's ACPI/DT preference.
typedef EFI_STATUS (EFIAPI *EC_HOST_RECOVER_UPDATE)(
  IN SPACEMIT_EC_HOST_PROTOCOL *This,
  IN OUT EC_HOST_SESSION *Session
  );
typedef EFI_STATUS (EFIAPI *EC_HOST_ACPI_OPERATION)(
  IN SPACEMIT_EC_HOST_PROTOCOL *This
  );

// Actual running version through the mode-neutral OEM version command.
typedef EFI_STATUS (EFIAPI *EC_HOST_GET_VERSION)(
  IN SPACEMIT_EC_HOST_PROTOCOL *This,
  OUT UINT8 *Major,
  OUT UINT8 *Minor
  );

#define EC_HOST_I2C_MAX_BYTES  16U

/**
  Perform a boot-services-only I2C transfer without changing host ownership.

  Supports a write, a read, or a write/repeated-start/read transaction, with up
  to EC_HOST_I2C_MAX_BYTES in each direction. Call at or below TPL_CALLBACK.

  @param[in]  This       EC host protocol instance, revision 0x00010001 or later.
  @param[in]  Bus        EC master bus number, as defined by the board firmware.
  @param[in]  Address    Unshifted 7-bit I2C slave address.
  @param[in]  WriteSize  Number of bytes to write; zero for a read-only transfer.
  @param[in]  WriteData  Write buffer, required when WriteSize is nonzero.
  @param[in]  ReadSize   Number of bytes to read; zero for a write-only transfer.
  @param[out] ReadData   Read buffer, valid on success; required for a read.

  @retval EFI_SUCCESS            The transfer completed.
  @retval EFI_INVALID_PARAMETER  Invalid lengths, address, bus or buffers.
  @retval EFI_ALREADY_STARTED    An EC update session is active.
  @retval EFI_NOT_READY          Another EC protocol call is in progress.
  @retval EFI_ACCESS_DENIED      Boot services handoff has begun.
  @retval EFI_UNSUPPORTED        The TPL, timer or EC service is unsupported.
  @retval EFI_NO_RESPONSE        The slave did not acknowledge the transfer.
  @retval EFI_TIMEOUT            The bounded transfer deadline expired.
  @retval EFI_PROTOCOL_ERROR     The EC returned a malformed response.
  @retval EFI_DEVICE_ERROR       The EC reported another transfer failure.
**/
typedef EFI_STATUS (EFIAPI *EC_HOST_I2C_TRANSFER)(
  IN SPACEMIT_EC_HOST_PROTOCOL *This,
  IN UINT8 Bus,
  IN UINT8 Address,
  IN UINTN WriteSize,
  IN CONST UINT8 *WriteData OPTIONAL,
  IN UINTN ReadSize,
  OUT UINT8 *ReadData OPTIONAL
  );

struct _SPACEMIT_EC_HOST_PROTOCOL {
  UINT64                        Revision;
  EFI_HANDLE                    ControllerHandle;
  EC_HOST_GET_CAPABILITIES      GetCapabilities;
  EC_HOST_GET_VERSION           GetVersion;
  EC_HOST_ACQUIRE_UPDATE        AcquireUpdate;
  EC_HOST_RELEASE_UPDATE        ReleaseUpdate;
  EC_HOST_GET_UPDATE_CHANNEL    GetUpdateChannel;
  EC_HOST_RECOVER_UPDATE        RecoverUpdate;
  EC_HOST_ACPI_OPERATION        ClaimAcpi;
  EC_HOST_ACPI_OPERATION        PrepareAcpiHandoff;
  EC_HOST_I2C_TRANSFER          I2cTransfer;
};

extern EFI_GUID  gSpacemitEcHostProtocolGuid;
#endif
