/** @file
  EC-specific PLDM firmware update over MCTP/MMBI.
  Caller owns a host session for the complete operation and releases it on all
  return paths. A successful update has independently queried the active EC
  after activation; capsule metadata is never reported as observed firmware.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef EC_PLDM_UPDATE_LIB_H_
#define EC_PLDM_UPDATE_LIB_H_
#include <Uefi.h>
#include <Protocol/FirmwareManagement.h>
#include <Protocol/EcHost.h>
#define EC_FW_VERSION_NAME_LENGTH  16U

typedef struct {
  UINT32    Version;
  UINT16    ActivationMethods;
  CHAR16    VersionName[EC_FW_VERSION_NAME_LENGTH];
} EC_FIRMWARE_INFO;

EFI_STATUS
EFIAPI
EcPldmGetFirmwareInfo (
  IN SPACEMIT_EC_HOST_PROTOCOL  *Host,
  IN CONST EC_HOST_SESSION      *Session,
  OUT EC_FIRMWARE_INFO          *Information
  );

EFI_STATUS
EFIAPI
EcPldmUpdateFirmware (
  IN SPACEMIT_EC_HOST_PROTOCOL                      *Host,
  IN OUT EC_HOST_SESSION                            *Session,
  IN CONST VOID                                     *Image,
  IN UINTN                                          ImageSize,
  IN UINT32                                         FirmwareVersion,
  IN EFI_FIRMWARE_MANAGEMENT_UPDATE_IMAGE_PROGRESS  Progress OPTIONAL,
  OUT CHAR16                                        **AbortReason
  );

#endif
