/** @file Freeze K3 Port B ACPI presence to the firmware lane decision. */
#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/AmlLib/AmlLib.h>
#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/MemoryAllocationLib.h>

#include "K3AcpiDsdtPcieStatusLib.h"

STATIC ACPI_WORKER_OPS                   mOps;
STATIC K3_ACPI_DSDT_PCIE_STATUS_PRIVATE  mPrivate;
STATIC ACPI_WORKER                       mWorker = {
  .Name    = "K3AcpiDsdtPcieStatus",
  .Ops     = &mOps,
  .Private = &mPrivate
};

STATIC EFI_STATUS EFIAPI
Fixup (
  IN ACPI_WORKER     *This,
  IN OUT LIST_ENTRY  *TableList
  )
{
  ACPI_TABLE_LIST_ENTRY        *Entry;
  EFI_ACPI_DESCRIPTION_HEADER  *Fixed;
  AML_ROOT_NODE_HANDLE         Root;
  AML_OBJECT_NODE_HANDLE       Dev;
  AML_OBJECT_NODE_HANDLE       Sta;
  EFI_STATUS                   Status;
  UINT64                       StaValue;
  UINTN                        Index;
  CHAR8                        Path[] = "\\_SB.PCI0";

  Entry = AcpiFindTableFromListBySignature (TableList, EFI_ACPI_6_6_DIFFERENTIATED_SYSTEM_DESCRIPTION_TABLE_SIGNATURE);
  if (Entry == NULL) {
    return EFI_NOT_FOUND;
  }

  Status = AmlParseDefinitionBlock ((EFI_ACPI_DESCRIPTION_HEADER *)Entry->Table, &Root);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  for (Index = 0; Index < 5; Index++) {
    Path[8] = (CHAR8)('0' + Index);
    Status = AmlFindNode (Root, Path, &Dev);
    if (EFI_ERROR (Status)) {
      continue;
    }

    Status = AmlFindNode (Dev, "_STA", &Sta);
    if (!EFI_ERROR (Status)) {
      Status = AmlDetachNode (Sta);
      if (EFI_ERROR (Status)) {
        AmlDeleteTree (Root);
        return Status;
      }

      AmlDeleteTree (Sta);
    }

    StaValue = ((mPrivate.HostReadyMask & (1U << Index)) != 0) ? 0x0F : 0x00;
    Status = AmlCodeGenMethodRetInteger ("_STA", StaValue, 0, TRUE, 0, Dev, NULL);
    if (EFI_ERROR (Status)) {
      AmlDeleteTree (Root);
      return Status;
    }

    DEBUG ((DEBUG_INFO, "K3 ACPI: PCI%u _STA frozen to 0x%02x (ready-mask=0x%02x)\n",
            (UINT32)Index, (UINT32)StaValue, mPrivate.HostReadyMask));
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

STATIC EFI_STATUS EFIAPI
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

EFI_STATUS EFIAPI
K3AcpiDsdtPcieStatusLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  UINT8       *HostReadyMask;
  EFI_STATUS  Status;

  Status = gBS->LocateProtocol (
                  &gSpacemitK3PcieHostReadyMaskProtocolGuid,
                  NULL,
                  (VOID **)&HostReadyMask
                  );
  if (EFI_ERROR (Status) || (HostReadyMask == NULL)) {
    DEBUG ((DEBUG_WARN, "K3 ACPI: host-ready protocol missing; hiding PCI roots\n"));
    mPrivate.HostReadyMask = 0;
  } else {
    mPrivate.HostReadyMask = *HostReadyMask;
  }

  mPrivate.AcpiDsdtFixup = NULL;
  mOps.GenerateTables    = NULL;
  mOps.FixupTables       = Fixup;
  mOps.ReleaseResources  = Release;
  return AcpiWorkerRegisterInstance (&mWorker);
}

EFI_STATUS EFIAPI
K3AcpiDsdtPcieStatusLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  return AcpiWorkerDeregisterInstance (mWorker.Name);
}
