/** @file Drive K3 MMC ACPI presence from the firmware enable PCDs.

  IMPORTANT: This worker must be registered AFTER K3AcpiDsdtPcieStatusLib
  in the platform DSC file. Both workers modify the same DSDT by parsing
  and re-serializing Entry->Table. If the order is reversed, PCIe changes
  will be lost.
**/
#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/AmlLib/AmlLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>

#include "K3AcpiDsdtMmcStatusLib.h"

STATIC ACPI_WORKER_OPS                 mOps;
STATIC K3_ACPI_DSDT_MMC_STATUS_PRIVATE mPrivate;
STATIC ACPI_WORKER                     mWorker = {
  .Name    = "K3AcpiDsdtMmcStatus",
  .Ops     = &mOps,
  .Private = &mPrivate
};

//
// The DSDT declares every controller with _STA returning 0x00, so a device the
// firmware did not bring up stays hidden even if this worker never runs.
//
typedef struct {
  CONST CHAR8    *Path;
  BOOLEAN        Enabled;
} MMC_STATUS_ENTRY;

/**
  Replace one device's _STA with a method returning StaValue.

  A missing device is not an error: boards instantiate only the controllers
  they carry, so an absent node just means this SKU has no such controller.

  @retval EFI_SUCCESS  The node was patched, or was absent.
**/
STATIC
EFI_STATUS
PatchOneStatus (
  IN AML_ROOT_NODE_HANDLE  Root,
  IN CONST CHAR8           *Path,
  IN UINT64                StaValue
  )
{
  AML_OBJECT_NODE_HANDLE  Dev;
  AML_OBJECT_NODE_HANDLE  Sta;
  EFI_STATUS              Status;

  Status = AmlFindNode (Root, (CHAR8 *)Path, &Dev);
  if (EFI_ERROR (Status)) {
    return EFI_SUCCESS;
  }

  Status = AmlFindNode (Dev, "_STA", &Sta);
  if (!EFI_ERROR (Status)) {
    Status = AmlDetachNode (Sta);
    if (EFI_ERROR (Status)) {
      return Status;
    }

    AmlDeleteTree (Sta);
  }

  Status = AmlCodeGenMethodRetInteger ("_STA", StaValue, 0, TRUE, 0, Dev, NULL);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "K3 ACPI: %a _STA codegen failed: %r\n", Path, Status));
    return Status;
  }

  DEBUG ((DEBUG_INFO, "K3 ACPI: %a _STA set to 0x%02x\n", Path, (UINT32)StaValue));
  return EFI_SUCCESS;
}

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
  EFI_STATUS                   Status;
  UINTN                        Index;
  MMC_STATUS_ENTRY             Controllers[3];

  Controllers[0].Path    = "\\_SB.SDC0";
  Controllers[0].Enabled = PcdGetBool (PcdSdCardIsEnabled);
  Controllers[1].Path    = "\\_SB.SDC1";
  Controllers[1].Enabled = PcdGetBool (PcdSdioIsEnabled);
  Controllers[2].Path    = "\\_SB.SDC2";
  Controllers[2].Enabled = PcdGetBool (PcdEmmcIsEnabled);

  Entry = AcpiFindTableFromListBySignature (
            TableList,
            EFI_ACPI_6_6_DIFFERENTIATED_SYSTEM_DESCRIPTION_TABLE_SIGNATURE
            );
  if (Entry == NULL) {
    return EFI_NOT_FOUND;
  }

  Status = AmlParseDefinitionBlock ((EFI_ACPI_DESCRIPTION_HEADER *)Entry->Table, &Root);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  for (Index = 0; Index < ARRAY_SIZE (Controllers); Index++) {
    Status = PatchOneStatus (
               Root,
               Controllers[Index].Path,
               Controllers[Index].Enabled ? 0x0F : 0x00
               );
    if (EFI_ERROR (Status)) {
      AmlDeleteTree (Root);
      return Status;
    }
  }

  Status = AmlSerializeDefinitionBlock (Root, &Fixed);
  AmlDeleteTree (Root);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  mPrivate.AcpiDsdtFixup = Fixed;
  Entry->Table           = Fixed;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
Release (
  IN ACPI_WORKER  *This
  )
{
  if (mPrivate.AcpiDsdtFixup != NULL) {
    FreePool (mPrivate.AcpiDsdtFixup);
  }

  mPrivate.AcpiDsdtFixup = NULL;
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
K3AcpiDsdtMmcStatusLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  mPrivate.AcpiDsdtFixup = NULL;
  mOps.GenerateTables    = NULL;
  mOps.FixupTables       = Fixup;
  mOps.ReleaseResources  = Release;
  return AcpiWorkerRegisterInstance (&mWorker);
}

EFI_STATUS
EFIAPI
K3AcpiDsdtMmcStatusLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  return AcpiWorkerDeregisterInstance (mWorker.Name);
}
