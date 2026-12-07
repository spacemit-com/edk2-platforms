/** @file
  ACPI worker: Fix up RISC-V RPMI System MSI interrupt controller object in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiDsdtSysmsiLib.h"

STATIC
EFI_STATUS
EFIAPI
AcpiDsdtSysmsiOpFixupTables (
  IN      ACPI_WORKER     *This,
  IN OUT  LIST_ENTRY      *TableList
  )
{
  EFI_STATUS                            Status;
  ACPI_DSDT_SYSMSI_WORKER_PRIVATE       *Private;
  ACPI_TABLE_LIST_ENTRY                 *DsdtEntry;
  EFI_ACPI_DESCRIPTION_HEADER           *DsdtFixup;
  VOID                                  *RootNode;

  if (This == NULL || TableList == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_DSDT_SYSMSI_WORKER_PRIVATE *) This->Private;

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

  Status = AmlDsdtSysmsiFixup (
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
AcpiDsdtSysmsiOpReleaseResources (
  IN    ACPI_WORKER     *This
  )
{
  ACPI_DSDT_SYSMSI_WORKER_PRIVATE       *Private;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_DSDT_SYSMSI_WORKER_PRIVATE *) This->Private;

  AcpiWorkerAmlReleaseRootNode (&Private->AcpiDsdtRootNode);

  if (Private->AcpiDsdtFixup != NULL) {
    FreePool (Private->AcpiDsdtFixup);
    Private->AcpiDsdtFixup = NULL;
  }

  FdtReleaseRpmiSysmsiInfo (Private);

  return EFI_SUCCESS;
}

STATIC ACPI_WORKER_OPS mAcpiDsdtSysmsiWorkerOps = {
  .GenerateTables       = NULL,
  .FixupTables          = AcpiDsdtSysmsiOpFixupTables,
  .ReleaseResources     = AcpiDsdtSysmsiOpReleaseResources,
};

STATIC ACPI_DSDT_SYSMSI_WORKER_PRIVATE mAcpiDsdtSysmsiWorkerPrivate;

STATIC ACPI_WORKER mAcpiDsdtSysmsiWorker = {
  .Name     = "AcpiDsdtSysmsi",
  .Ops      = &mAcpiDsdtSysmsiWorkerOps,
  .Private  = &mAcpiDsdtSysmsiWorkerPrivate,
};

STATIC
EFI_STATUS
UpdateIntcAcpiInfos (
  IN OUT    ACPI_DSDT_SYSMSI_WORKER_PRIVATE   *Private
  )
{
  RPMI_SYSMSI_INFO        *SysmsiInfo;
  ACPI_WORKER_INTC_INFO   *IntcInfo;

  SysmsiInfo = Private->RpmiSysmsiInfo;

  SysmsiInfo->AslPath = AcpiWorkerPcdFindAslPathByFdtPath (SysmsiInfo->FdtPath);
  if (SysmsiInfo->AslPath == NULL) {
    DEBUG ((DEBUG_ERROR,
            "%a: Cannot find matching ASL path of FDT path %a\n",
            __func__,
            SysmsiInfo->FdtPath));
    return EFI_NOT_FOUND;
  }

  IntcInfo = AcpiWorkerRegisterIntcInfo (SysmsiInfo->FdtNodeOffset,
                                         SysmsiInfo->AslPath,
                                         SysmsiInfo->NumMsis);
  if (IntcInfo == NULL) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: RPMI SYSMSI: Failed to register interrupt controller info to ACPI worker\n",
      __func__
      ));
    return EFI_UNSUPPORTED;
  }
  SysmsiInfo->GsiBase = IntcInfo->GsiBase;

  return EFI_SUCCESS;
}

/**
  Constructor to do initializations.

  @param  ImageHandle   The image handle.
  @param  SystemTable   The system table.

  @retval EFI_SUCCESS   Succeed.
  @retval Other         Return error status.

**/
EFI_STATUS
EFIAPI
AcpiDsdtSysmsiLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                          Status;
  ACPI_DSDT_SYSMSI_WORKER_PRIVATE     *Private;
  CONST VOID                          *Fdt;

  Private = mAcpiDsdtSysmsiWorker.Private;

  Private->RpmiSysmsiInfo = NULL;
  Private->AcpiDsdtRootNode = NULL;
  Private->AcpiDsdtFixup    = NULL;

  Status = AcpiWorkerRegisterInstance (&mAcpiDsdtSysmsiWorker);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to register ACPI worker \"%a\"\n",
            __func__, mAcpiDsdtSysmsiWorker.Name));
    goto ErrOut;
  }

  Fdt = AcpiWorkerGetFdtBase ();
  if (Fdt == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get FDT base address\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  Status = FdtGetRpmiSysmsiInfo (Fdt, Private);
  if (Status != EFI_SUCCESS) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Failed to get RPMI system MSI interrupt controller information from FDT\n",
      __func__
      ));
    goto ErrOut;
  }

  Status = UpdateIntcAcpiInfos (Private);
  if (Status != EFI_SUCCESS) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Failed to update RPMI system MSI interrupt controller ACPI information\n",
      __func__
      ));
    goto ReleaseRpmiSysmsiInfo;
  }

  return EFI_SUCCESS;

ReleaseRpmiSysmsiInfo:
  FdtReleaseRpmiSysmsiInfo (Private);
ErrOut:
  return Status;
}

/**
  Destructor to free resources.

  @param  ImageHandle   The image handle.
  @param  SystemTable   The system table.

  @retval EFI_SUCCESS   Always returns EFI_SUCCESS.

**/
EFI_STATUS
EFIAPI
AcpiDsdtSysmsiLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                          Status;
  ACPI_DSDT_SYSMSI_WORKER_PRIVATE     *Private;

  Private = mAcpiDsdtSysmsiWorker.Private;

  //
  // Since the Infos are allocated in Constructor, to avoid some unexpected
  // circumstances that they are not released in the ReleaseResources() in
  // ACPI_WORKER_OPS, always perform the release here.
  //
  // The release function itself needs to ensure that it can be executed
  // multiple times safely.
  //
  FdtReleaseRpmiSysmsiInfo (Private);

  Status = AcpiWorkerDeregisterInstance (mAcpiDsdtSysmsiWorker.Name);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to deregister ACPI worker \"%a\"\n",
            __func__, mAcpiDsdtSysmsiWorker.Name));
  }

  return EFI_SUCCESS;
}
