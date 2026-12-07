/** @file
  ACPI worker: generate MCFG

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <IndustryStandard/MemoryMappedConfigurationSpaceAccessTable.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <Library/PciRootBrdigeResourceConfig.h>

#include "AcpiMcfgLib.h"

STATIC
UINTN
GetNumMcfgStructs (
  IN CONST  PCI_ROOT_BRIDGE_RESOURCE_CONFIG_ARRAY   *PciRbResConfig
  )
{
  UINTN   Num;
  UINTN   Index;

  Num = 0;
  for (Index = 0; Index < PciRbResConfig->ArrayNum; Index++) {
    if (PciRbResConfig->ArrayData[Index].IsEnabled) {
      Num++;
    }
  }

  return Num;
}

STATIC
EFI_STATUS
EFIAPI
AcpiMcfgOpGenerateTables (
  IN    ACPI_WORKER     *This,
  OUT   VOID            ***Tables,
  OUT   UINTN           *NumTables
  )
{
  EFI_STATUS                    Status;
  ACPI_MCFG_WORKER_PRIVATE      *Private;
  UINTN                         NumMcfgStructs;
  UINTN                         McfgSize;
  VOID                          *Mcfg;
  VOID                          **TableArray;

  if (This == NULL || Tables == NULL || NumTables == NULL) {
    Status = EFI_INVALID_PARAMETER;
    goto ErrOut;
  }

  Private = (ACPI_MCFG_WORKER_PRIVATE *) This->Private;

  NumMcfgStructs = GetNumMcfgStructs (Private->PciRbResConfig);
  if (NumMcfgStructs == 0) {
    DEBUG ((DEBUG_INFO, "%a: No PCI Root Bridge is enabled, not need to generate MCFG\n", __func__));
    *NumTables = 0;
    return EFI_SUCCESS;
  }

  McfgSize = 0;
  McfgSize += sizeof (EFI_ACPI_MEMORY_MAPPED_CONFIGURATION_BASE_ADDRESS_TABLE_HEADER);
  McfgSize +=
    sizeof (EFI_ACPI_MEMORY_MAPPED_ENHANCED_CONFIGURATION_SPACE_BASE_ADDRESS_ALLOCATION_STRUCTURE)
    * NumMcfgStructs;

  Mcfg = AllocateZeroPool (McfgSize);
  if (Mcfg == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for ACPI MCFG\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  Status = McfgConstruct (Mcfg, McfgSize, Private);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to construct ACPI MCFG\n", __func__));
    goto FreeMcfg;
  }

  // An array with only one element, which is used to store the pointer to MCFG.
  TableArray = AllocateZeroPool (sizeof (VOID *));
  if (TableArray == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for a ACPI table array\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeMcfg;
  }
  TableArray[0] = Mcfg;

  Private->AcpiMcfg = TableArray;

  *Tables = TableArray;
  *NumTables = 1;

  return EFI_SUCCESS;

FreeMcfg:
  FreePool (Mcfg);
ErrOut:
  return Status;
}

STATIC
EFI_STATUS
EFIAPI
AcpiMcfgOpReleaseResources (
  IN    ACPI_WORKER     *This
  )
{
  ACPI_MCFG_WORKER_PRIVATE    *Private;
  VOID                        *Mcfg;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_MCFG_WORKER_PRIVATE *) This->Private;

  if (Private->AcpiMcfg != NULL) {
    Mcfg = *(Private->AcpiMcfg);
    if (Mcfg != NULL) {
      // Free memory of MCFG.
      FreePool (Mcfg);
      Mcfg = NULL;
    }
    // Free memory of the pointer to MCFG.
    FreePool (Private->AcpiMcfg);
    Private->AcpiMcfg = NULL;
  }

  return EFI_SUCCESS;
}

STATIC ACPI_WORKER_OPS mAcpiMcfgWorkerOps = {
  .GenerateTables       = AcpiMcfgOpGenerateTables,
  .FixupTables          = NULL,
  .ReleaseResources     = AcpiMcfgOpReleaseResources,
};

STATIC ACPI_MCFG_WORKER_PRIVATE mAcpiMcfgWorkerPrivate;

STATIC ACPI_WORKER mAcpiMcfgWorker = {
  .Name     = "AcpiMcfg",
  .Ops      = &mAcpiMcfgWorkerOps,
  .Private  = &mAcpiMcfgWorkerPrivate,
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
AcpiMcfgLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                  Status;
  ACPI_MCFG_WORKER_PRIVATE    *Private;

  Private = mAcpiMcfgWorker.Private;

  Private->PciRbResConfig = (PCI_ROOT_BRIDGE_RESOURCE_CONFIG_ARRAY *) PcdGetPtr (
                                PcdBoardPciRootBridgeResourceConfigTable);
  if (Private->PciRbResConfig == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get PCI Root Bridge resource configs from PCD\n", __func__));
    return EFI_UNSUPPORTED;
  }

  Private->AcpiMcfg = NULL;

  Status = AcpiWorkerRegisterInstance (&mAcpiMcfgWorker);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to register ACPI worker \"%a\"\n",
            __func__, mAcpiMcfgWorker.Name));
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
AcpiMcfgLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS    Status;

  Status = AcpiWorkerDeregisterInstance (mAcpiMcfgWorker.Name);
  if (Status != EFI_SUCCESS){
    DEBUG ((DEBUG_ERROR, "%a: Failed to deregister ACPI worker \"%a\"\n",
            __func__, mAcpiMcfgWorker.Name));
  }

  return EFI_SUCCESS;
}
