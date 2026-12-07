/** @file

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/CustomizedRiscVSbiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseRiscVSbiLib.h>

/**
  Get the CPU's vendor ID

  Reads the mvendorid CSR.

  @param[out] MachineVendorId      The CPU's vendor ID.

**/
EFI_STATUS
EFIAPI
SbiGetMachineVendorId (
  OUT UINTN  *MachineVendorId
  )
{
  SBI_RET  Ret;

  if (MachineVendorId == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Ret = SbiCall (SBI_EXT_BASE, SBI_EXT_BASE_GET_MVENDORID, 0);
  if (Ret.Error == SBI_SUCCESS) {
    *MachineVendorId = (UINTN) Ret.Value;
  }

  return TranslateError (Ret.Error);
}

/**
  Get the CPU's architecture ID

  Reads the marchid CSR.

  @param[out] MachineArchId        The CPU's architecture ID.

**/
EFI_STATUS
EFIAPI
SbiGetMachineArchId (
  OUT UINTN  *MachineArchId
  )
{
  SBI_RET  Ret;

  if (MachineArchId == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Ret = SbiCall (SBI_EXT_BASE, SBI_EXT_BASE_GET_MARCHID, 0);
  if (Ret.Error == SBI_SUCCESS) {
    *MachineArchId = (UINTN) Ret.Value;
  }

  return TranslateError (Ret.Error);
}

/**
  Get the CPU's architecture ID

  Reads the marchid CSR.

  @param[out] MachineImplId        The CPU's implementation ID.

**/
EFI_STATUS
EFIAPI
SbiGetMachineImplId (
  OUT UINTN  *MachineImplId
  )
{
  SBI_RET  Ret;

  if (MachineImplId == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Ret = SbiCall (SBI_EXT_BASE, SBI_EXT_BASE_GET_MIMPID, 0);
  if (Ret.Error == SBI_SUCCESS) {
    *MachineImplId = (UINTN) Ret.Value;
  }

  return TranslateError (Ret.Error);
}
