/** @file
  Remove the K3 eSPI namespace when runtime SKU selection disables eSPI.

  IMPORTANT: Register this worker after every worker that re-serializes the
  DSDT, so a later worker cannot restore the namespace after it is removed.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/AmlLib/AmlLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>

STATIC ACPI_WORKER_OPS  mOps;
STATIC VOID             *mAcpiDsdtFixup;
STATIC ACPI_WORKER      mWorker = {
  .Name    = "K3AcpiDsdtEspiGate",
  .Ops     = &mOps,
  .Private = NULL
};

STATIC
EFI_STATUS
EFIAPI
Fixup (
  IN ACPI_WORKER     *This,
  IN OUT LIST_ENTRY  *TableList
  )
{
  ACPI_TABLE_LIST_ENTRY        *Entry;
  EFI_ACPI_DESCRIPTION_HEADER  *Fixed;
  AML_ROOT_NODE_HANDLE         Root;
  AML_OBJECT_NODE_HANDLE       Espi;
  EFI_STATUS                   Status;
  BOOLEAN                      EspiEnabled;
  CHAR8                        EspiPath[] = "\\_SB.ESPI";

  Entry = AcpiFindTableFromListBySignature (
            TableList,
            EFI_ACPI_6_6_DIFFERENTIATED_SYSTEM_DESCRIPTION_TABLE_SIGNATURE
            );
  if (Entry == NULL) {
    return EFI_NOT_FOUND;
  }

  Status = AmlParseDefinitionBlock (
             (EFI_ACPI_DESCRIPTION_HEADER *)Entry->Table,
             &Root
             );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  EspiEnabled = PcdGetBool (PcdEspiModeEnable);
  Status      = AmlFindNode (Root, EspiPath, &Espi);
  if (EspiEnabled) {
    if (Status == EFI_NOT_FOUND) {
      DEBUG ((DEBUG_ERROR, "K3 ACPI: enabled eSPI namespace is missing: %r\n", Status));
      AmlDeleteTree (Root);
      // Keep installing the remaining ACPI tables.  A namespace/configuration
      // mismatch must not turn one missing optional bus into a system-wide
      // ACPI installation failure.
      return EFI_SUCCESS;
    }

    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "K3 ACPI: failed to locate enabled eSPI namespace: %r\n", Status));
      AmlDeleteTree (Root);
      return Status;
    }

    DEBUG ((DEBUG_INFO, "K3 ACPI: keeping enabled eSPI namespace\n"));
    AmlDeleteTree (Root);
    return EFI_SUCCESS;
  }

  if (Status == EFI_NOT_FOUND) {
    DEBUG ((DEBUG_INFO, "K3 ACPI: disabled eSPI namespace is already absent\n"));
    AmlDeleteTree (Root);
    return EFI_SUCCESS;
  }

  if (EFI_ERROR (Status)) {
    AmlDeleteTree (Root);
    return Status;
  }

  Status = AmlDetachNode (Espi);
  if (EFI_ERROR (Status)) {
    AmlDeleteTree (Root);
    return Status;
  }

  AmlDeleteTree (Espi);
  Status = AmlSerializeDefinitionBlock (Root, &Fixed);
  AmlDeleteTree (Root);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  DEBUG ((DEBUG_INFO, "K3 ACPI: removed disabled eSPI namespace\n"));
  if (mAcpiDsdtFixup != NULL) {
    FreePool (mAcpiDsdtFixup);
  }

  mAcpiDsdtFixup = Fixed;
  Entry->Table   = Fixed;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
Release (
  IN ACPI_WORKER  *This
  )
{
  if (mAcpiDsdtFixup != NULL) {
    FreePool (mAcpiDsdtFixup);
  }

  mAcpiDsdtFixup = NULL;
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
K3AcpiDsdtEspiGateLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  mAcpiDsdtFixup        = NULL;
  mOps.GenerateTables   = NULL;
  mOps.FixupTables      = Fixup;
  mOps.ReleaseResources = Release;
  return AcpiWorkerRegisterInstance (&mWorker);
}

EFI_STATUS
EFIAPI
K3AcpiDsdtEspiGateLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  return AcpiWorkerDeregisterInstance (mWorker.Name);
}
