/** @file
  ACPI worker: Fix up DesignWare PCIe related objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/DebugLib.h>
#include <Library/DesignWarePcieControllerConfig.h>
#include <Library/DesignWarePcieEcamModeLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <Library/PciRootBrdigeResourceConfig.h>

#include "AcpiDsdtDwPcieLib.h"

STATIC
EFI_STATUS
EFIAPI
AcpiDsdtDwPcieOpFixupTables (
  IN      ACPI_WORKER     *This,
  IN OUT  LIST_ENTRY      *TableList
  )
{
  EFI_STATUS                          Status;
  ACPI_DSDT_DW_PCIE_WORKER_PRIVATE    *Private;
  ACPI_TABLE_LIST_ENTRY               *DsdtEntry;
  EFI_ACPI_DESCRIPTION_HEADER         *DsdtFixup;
  VOID                                *RootNode;

  if (This == NULL || TableList == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_DSDT_DW_PCIE_WORKER_PRIVATE *) This->Private;

  DsdtEntry = AcpiFindTableFromListBySignature (
                TableList,
                EFI_ACPI_6_6_DIFFERENTIATED_SYSTEM_DESCRIPTION_TABLE_SIGNATURE
                );
  if (DsdtEntry == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: DSDT not found in the list\n", __func__));
    return EFI_NOT_FOUND;
  }

  Status = AcpiWorkerAmlGetRootNode (
             (EFI_ACPI_DESCRIPTION_HEADER *) DsdtEntry->Table,
             &RootNode
             );
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get DSDT RootNode\n", __func__));
    return Status;
  }

  Private->AcpiDsdtRootNode = RootNode;

  Status = AmlDsdtDwPcieFixup (
              Private,
              &DsdtFixup
              );
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to fix up DSDT\n", __func__));
    return Status;
  }

  // Save pointer to the DSDT after fixup for future release.
  Private->AcpiDsdtFixup = DsdtFixup;

  // Update the pointer to DSDT passed in.
  DsdtEntry->Table = DsdtFixup;

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
AcpiDsdtDwPcieOpReleaseResources (
  IN    ACPI_WORKER     *This
  )
{
  ACPI_DSDT_DW_PCIE_WORKER_PRIVATE  *Private;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_DSDT_DW_PCIE_WORKER_PRIVATE *) This->Private;

  AcpiWorkerAmlReleaseRootNode (&Private->AcpiDsdtRootNode);

  if (Private->AcpiDsdtFixup != NULL) {
    FreePool (Private->AcpiDsdtFixup);
    Private->AcpiDsdtFixup = NULL;
  }

  return EFI_SUCCESS;
}

STATIC ACPI_WORKER_OPS  mAcpiDsdtDwPcieWorkerOps = {
  .GenerateTables       = NULL,
  .FixupTables          = AcpiDsdtDwPcieOpFixupTables,
  .ReleaseResources     = AcpiDsdtDwPcieOpReleaseResources,
};

STATIC ACPI_DSDT_DW_PCIE_WORKER_PRIVATE   mAcpiDsdtDwPcieWorkerPrivate;

STATIC ACPI_WORKER  mAcpiDsdtDwPcieWorker = {
  .Name     = "AcpiDsdtDwPcie",
  .Ops      = &mAcpiDsdtDwPcieWorkerOps,
  .Private  = &mAcpiDsdtDwPcieWorkerPrivate,
};

/**
  Constructor to do initializations.

  @param  ImageHandle   The image handle.
  @param  SystemTable   The system table.

  @retval EFI_SUCCESS   Succeed.
  @retval Other         Return error status.

**/
EFI_STATUS
EFIAPI
AcpiDsdtDwPcieLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                          Status;
  ACPI_DSDT_DW_PCIE_WORKER_PRIVATE    *Private;

  Private = mAcpiDsdtDwPcieWorker.Private;

  Private->EcamMode = DwPcieEcamModeGet ();

  //
  // If the ECAM is not emulated by Cfg Shift Mode, not need to fix up DSDT.
  //
  if (Private->EcamMode != DwPcieEcamModeEmulated) {
    return EFI_SUCCESS;
  }

  Private->PciRbResConfig = (PCI_ROOT_BRIDGE_RESOURCE_CONFIG_ARRAY *) PcdGetPtr (
                                PcdBoardPciRootBridgeResourceConfigTable);
  if (Private->PciRbResConfig == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get PcdBoardPciRootBridgeResourceConfigTable\n", __func__));
    return EFI_UNSUPPORTED;
  }

  Private->DwPcieConfig = (DW_PCIE_CONTROLLER_CONFIGS *) PcdGetPtr (PcdDwPcieControllerConfigTable);
  if (Private->DwPcieConfig == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get PcdDwPcieControllerConfigTable\n", __func__));
    return EFI_UNSUPPORTED;
  }

  if (Private->PciRbResConfig->ArrayNum != Private->DwPcieConfig->Num) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: ArrayNum of PcdBoardPciRootBridgeResourceConfigTable (%u) not equal"
      " to Num of PcdDwPcieControllerConfigTable (%u)\n",
      __func__,
      Private->PciRbResConfig->ArrayNum,
      Private->DwPcieConfig->Num
      ));
    return EFI_UNSUPPORTED;
  }

  Private->AcpiDsdtRootNode = NULL;
  Private->AcpiDsdtFixup    = NULL;

  Status = AcpiWorkerRegisterInstance (&mAcpiDsdtDwPcieWorker);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to register ACPI worker \"%a\"\n",
            __func__, mAcpiDsdtDwPcieWorker.Name));
    return Status;
  }

  return EFI_SUCCESS;
}

/**
  Destructor to free resources.

  @param  ImageHandle   The image handle.
  @param  SystemTable   The system table.

  @retval EFI_SUCCESS   Always returns EFI_SUCCESS.

**/
EFI_STATUS
EFIAPI
AcpiDsdtDwPcieLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                          Status;
  ACPI_DSDT_DW_PCIE_WORKER_PRIVATE    *Private;

  Private = mAcpiDsdtDwPcieWorker.Private;

  if (Private->EcamMode != DwPcieEcamModeEmulated) {
    return EFI_SUCCESS;
  }

  Status = AcpiWorkerDeregisterInstance (mAcpiDsdtDwPcieWorker.Name);
  if (Status != EFI_SUCCESS){
    DEBUG ((DEBUG_ERROR, "%a: Failed to deregister ACPI worker \"%a\"\n",
            __func__, mAcpiDsdtDwPcieWorker.Name));
  }

  return EFI_SUCCESS;
}
