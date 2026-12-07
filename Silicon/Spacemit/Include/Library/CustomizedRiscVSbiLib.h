/** @file

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __CUSTOMIZED_RISCV_SBI_LIB_H__
#define __CUSTOMIZED_RISCV_SBI_LIB_H__

/**
  Get the CPU's vendor ID

  Reads the mvendorid CSR.

  @param[out] MachineVendorId      The CPU's vendor ID.

**/
EFI_STATUS
EFIAPI
SbiGetMachineVendorId (
  OUT UINTN  *MachineVendorId
  );

/**
  Get the CPU's architecture ID

  Reads the marchid CSR.

  @param[out] MachineArchId        The CPU's architecture ID.

**/
EFI_STATUS
EFIAPI
SbiGetMachineArchId (
  OUT UINTN  *MachineArchId
  );

/**
  Get the CPU's implementation ID

  Reads the mimpid CSR.

  @param[out] MachineImplId        The CPU's implementation ID.

**/
EFI_STATUS
EFIAPI
SbiGetMachineImplId (
  OUT UINTN  *MachineImplId
  );

#endif // __CUSTOMIZED_RISCV_SBI_LIB_H__
