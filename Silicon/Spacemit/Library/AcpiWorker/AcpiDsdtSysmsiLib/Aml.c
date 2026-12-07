/** @file
  ACPI worker: Fix up RISC-V RPMI System MSI interrupt controller object in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/AmlLib/AmlLib.h>
#include <Library/DebugLib.h>

#include "AcpiDsdtSysmsiLib.h"

EFI_STATUS
EFIAPI
AmlDsdtSysmsiFixup (
  IN CONST  ACPI_DSDT_SYSMSI_WORKER_PRIVATE     *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER         **DsdtFixup
  )
{
  EFI_STATUS                  Status;
  RPMI_SYSMSI_INFO            *SysmsiInfo;
  AML_ROOT_NODE_HANDLE        RootNode;
  AML_OBJECT_NODE_HANDLE      DevNode;
  AML_OBJECT_NODE_HANDLE      ObjNode;

  SysmsiInfo = Private->RpmiSysmsiInfo;

  RootNode = (AML_ROOT_NODE_HANDLE) Private->AcpiDsdtRootNode;
  if (RootNode == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Find AML Device node of System MSI interrupt controller
  Status = AmlFindNode (RootNode, SysmsiInfo->AslPath, &DevNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: not found in DSDT\n", __func__, SysmsiInfo->AslPath));
    goto Out;
  }

  // Find ASL: Name (_GSB, x)
  Status = AmlFindNode (DevNode, "_GSB", &ObjNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: _GSB not found\n", __func__, SysmsiInfo->AslPath));
    goto Out;
  }

  // Update _GSB
  Status = AmlNameOpUpdateInteger (ObjNode, SysmsiInfo->GsiBase);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to update _GSB\n", __func__, SysmsiInfo->AslPath));
    goto Out;
  }

  Status = AmlSerializeDefinitionBlock (RootNode, DsdtFixup);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to serialize DSDT\n", __func__));
    goto Out;
  }

  Status = EFI_SUCCESS;

Out:
  return Status;
}
