/** @file
  ACPI worker: Fix up RISC-V RPMI System MSI interrupt controller object in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <Library/DebugLib.h>
#include <Library/FdtHelperLib.h>
#include <Library/FdtLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiDsdtSysmsiLib.h"

STATIC
EFI_STATUS
FdtGetNumMsisMax (
  IN CONST  VOID      *Fdt,
  IN        INT32     NodeOffset,
  OUT       UINTN     *NumMsisMax
  )
{
  CONST UINT32    *Val;
  INT32           Len;
  UINT32          Phandle;
  INT32           ImsicOffset;

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "msi-parent", &Len);
  if (Val == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: \"msi-parent\" not found in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    return EFI_NOT_FOUND;
  }
  Phandle = Fdt32ToCpu (*Val);

  ImsicOffset = FdtNodeOffsetByPhandle (Fdt, Phandle);
  if (ImsicOffset < 0) {
    DEBUG ((DEBUG_ERROR, "%a: Invalid phandle to IMSIC in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    return EFI_UNSUPPORTED;
  }

  Val = (CONST UINT32 *) FdtGetProp (Fdt, ImsicOffset, "riscv,num-ids", &Len);
  if (Val == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: \"riscv,num-ids\" not found in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, ImsicOffset, NULL)));
    return EFI_UNSUPPORTED;
  }

  *NumMsisMax = Fdt32ToCpu (*Val);

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
FdtGetRpmiSysmsiInfo (
  IN CONST  VOID                              *Fdt,
  IN OUT    ACPI_DSDT_SYSMSI_WORKER_PRIVATE   *Private
  )
{
  EFI_STATUS          Status;
  INT32               FdtErr;
  INT32               NodeOffset;
  RPMI_SYSMSI_INFO    *Info;
  UINTN               NumMsisMax;

  NodeOffset = FdtNodeOffsetByCompatible (Fdt, 0, "riscv,rpmi-system-msi");
  if (NodeOffset < 0) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to find RPMI system MSI device node in FDT\n", __func__));
    Status = EFI_NOT_FOUND;
    goto ErrOut;
  }

  if (!FdtNodeIsEnabled (Fdt, NodeOffset)) {
    DEBUG ((DEBUG_ERROR, "%a: RPMI system MSI is disabled in FDT, not supported\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  Info = AllocateZeroPool (sizeof (RPMI_SYSMSI_INFO));
  if (Info == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RPMI_SYSMSI_INFO\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  Info->FdtNodeOffset = NodeOffset;

  FdtErr = FdtGetPath ((VOID *) Fdt, NodeOffset, Info->FdtPath, FDT_PATH_BUF_SIZE);
  if (FdtErr == -FDT_ERR_NOSPACE) {
    DEBUG ((DEBUG_ERROR, "%a: Buffer too small to save the FDT path\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeInfo;
  } else if (FdtErr < 0) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get FDT path\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto FreeInfo;
  }

  Status = FdtGetNumMsisMax (Fdt, NodeOffset, &NumMsisMax);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get max number of MSIs\n", __func__));
    goto FreeInfo;
  }
  //
  // For convenience, rather than getting the actual number of system MSIs via
  // RPMI, here we use the max number of interrupt identities supported by IMSIC
  // hardware as the number of MSIs that the system MSI interrupt controller
  // support.
  //
  Info->NumMsis = NumMsisMax;

  Private->RpmiSysmsiInfo = Info;

  return EFI_SUCCESS;

FreeInfo:
  FreePool (Info);
ErrOut:
  return Status;
}

// This function needs to ensure that it can be executed multiple times safely.
VOID
EFIAPI
FdtReleaseRpmiSysmsiInfo (
  IN OUT  ACPI_DSDT_SYSMSI_WORKER_PRIVATE   *Private
  )
{
  if (Private->RpmiSysmsiInfo != NULL) {
    FreePool (Private->RpmiSysmsiInfo);
    Private->RpmiSysmsiInfo = NULL;
  }
}
