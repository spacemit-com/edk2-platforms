/** @file
  ACPI worker: Fix up PCIe objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiDsdtPcieLib.h"

STATIC
EFI_STATUS
EFIAPI
AcpiDsdtPcieOpFixupTables (
  IN      ACPI_WORKER     *This,
  IN OUT  LIST_ENTRY      *TableList
  )
{
  EFI_STATUS                        Status;
  ACPI_DSDT_PCIE_WORKER_PRIVATE     *Private;
  ACPI_TABLE_LIST_ENTRY             *DsdtEntry;
  EFI_ACPI_DESCRIPTION_HEADER       *DsdtFixup;
  VOID                              *RootNode;

  if (This == NULL || TableList == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_DSDT_PCIE_WORKER_PRIVATE *) This->Private;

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

  Status = AmlDsdtPcieFixup (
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
AcpiDsdtPcieOpReleaseResources (
  IN    ACPI_WORKER     *This
  )
{
  ACPI_DSDT_PCIE_WORKER_PRIVATE   *Private;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_DSDT_PCIE_WORKER_PRIVATE *) This->Private;

  AcpiWorkerAmlReleaseRootNode (&Private->AcpiDsdtRootNode);

  if (Private->AcpiDsdtFixup != NULL) {
    FreePool (Private->AcpiDsdtFixup);
    Private->AcpiDsdtFixup = NULL;
  }

  FdtReleasePcieInfos (Private);

  return EFI_SUCCESS;
}

STATIC ACPI_WORKER_OPS  mAcpiDsdtPcieWorkerOps = {
  .GenerateTables       = NULL,
  .FixupTables          = AcpiDsdtPcieOpFixupTables,
  .ReleaseResources     = AcpiDsdtPcieOpReleaseResources,
};

STATIC ACPI_DSDT_PCIE_WORKER_PRIVATE  mAcpiDsdtPcieWorkerPrivate;

STATIC ACPI_WORKER  mAcpiDsdtPcieWorker = {
  .Name     = "AcpiDsdtPcie",
  .Ops      = &mAcpiDsdtPcieWorkerOps,
  .Private  = &mAcpiDsdtPcieWorkerPrivate,
};

STATIC
VOID
PrintInfos (
  IN CONST  ACPI_DSDT_PCIE_WORKER_PRIVATE   *Private
  )
{
  DEBUG_CODE_BEGIN ();
    LIST_ENTRY                              *Entry;
    UINTN                                   PcieInfoIndex;
    PCIE_HOST_BRIDGE_INFO                   *PcieInfo;
    UINTN                                   Index;
    LIST_ENTRY                              *IrqControllerEntry;
    FDT_PCI_INTERRUPT_MAP_IRQ_CONTROLLER    *IrqController;
    LIST_ENTRY                              *IrqMapListEntry;
    FDT_PCI_INTERRUPT_MAP_ENTRY             *IrqMapEntry;

    DEBUG ((DEBUG_INFO, "ACPI worker [AcpiDsdtPcie] Infos:\n"));

    DEBUG ((DEBUG_INFO, "  Num of PcieHostBridgeInfos: %u\n", Private->NumPcieHostBridgeInfos));
    BASE_LIST_FOR_EACH (Entry, &Private->PcieHostBridgeInfoList) {
      PcieInfo = LIST_ENTRY_TO_PCIE_HOST_BRIDGE_INFO (Entry);

      DEBUG ((DEBUG_INFO, "    PcieHostBridgeInfo[%u]:\n", PcieInfoIndex));
      DEBUG ((DEBUG_INFO, "      Segment: %u\n", PcieInfo->Segment));
      DEBUG ((DEBUG_INFO, "      ConfigBase: 0x%lx, ConfigSize: 0x%lx\n",
              PcieInfo->ConfigBase, PcieInfo->ConfigSize));
      DEBUG ((DEBUG_INFO, "      BusBase: 0x%x, BusLimit: 0x%x\n",
              PcieInfo->BusBase, PcieInfo->BusLimit));

      DEBUG ((DEBUG_INFO, "      NumRangesInfos: %u\n", PcieInfo->NumRangesInfos));
      for (Index = 0; Index < PcieInfo->NumRangesInfos; Index++) {
        DEBUG ((
          DEBUG_INFO,
          "        RangesInfo[%u]: Flags: 0x%lx, ChildAddr: 0x%lx, ParentAddr: 0x%lx, Size: 0x%lx\n",
          Index,
          PcieInfo->RangesInfos[Index].Flags,
          PcieInfo->RangesInfos[Index].ChildAddr,
          PcieInfo->RangesInfos[Index].ParentAddr,
          PcieInfo->RangesInfos[Index].Size
          ));
      }

      DEBUG ((DEBUG_INFO, "      NumDmaRangesInfos: %u\n", PcieInfo->NumDmaRangesInfos));
      for (Index = 0; Index < PcieInfo->NumDmaRangesInfos; Index++) {
        DEBUG ((
          DEBUG_INFO,
          "        DmaRangesInfo[%u]: Flags: 0x%lx, ChildAddr: 0x%lx, ParentAddr: 0x%lx, Size: 0x%lx\n",
          Index,
          PcieInfo->DmaRangesInfos[Index].Flags,
          PcieInfo->DmaRangesInfos[Index].ChildAddr,
          PcieInfo->DmaRangesInfos[Index].ParentAddr,
          PcieInfo->DmaRangesInfos[Index].Size
          ));
      }

      if (PcieInfo->IrqMapInfo == NULL) {
        DEBUG ((DEBUG_INFO, "      IrqMapInfo: (NULL)\n"));
      } else {
        DEBUG ((DEBUG_INFO, "      IrqMapInfo:\n"));
        DEBUG ((DEBUG_INFO, "        Mask: DevMask: 0x%x, IrqMask: 0x%x\n",
                PcieInfo->IrqMapInfo->Mask.DevMask, PcieInfo->IrqMapInfo->Mask.IrqMask));

        DEBUG ((DEBUG_INFO, "        NumIrqControllers: %u\n", PcieInfo->IrqMapInfo->NumIrqControllers));
        Index = 0;
        BASE_LIST_FOR_EACH (IrqControllerEntry, &PcieInfo->IrqMapInfo->IrqControllerList) {
          IrqController = LIST_ENTRY_TO_FDT_PCI_INTERRUPT_MAP_IRQ_CONTROLLER (IrqControllerEntry);
          DEBUG ((DEBUG_INFO,
                  "          IrqController[%u] (0x%p): NodeOffset: %d, AddrCells: %u, IrqCells: %u\n",
                  Index,
                  IrqController,
                  IrqController->NodeOffset,
                  IrqController->AddrCells,
                  IrqController->IrqCells));
          Index++;
        }

        DEBUG ((DEBUG_INFO, "        NumMapEntries: %u\n", PcieInfo->IrqMapInfo->NumMapEntries));
        Index = 0;
        BASE_LIST_FOR_EACH (IrqMapListEntry, &PcieInfo->IrqMapInfo->MapEntryList) {
          IrqMapEntry = LIST_ENTRY_TO_FDT_PCI_INTERRUPT_MAP_ENTRY (IrqMapListEntry);
          DEBUG ((
            DEBUG_INFO,
            "          MapEntry[%u]: DevNum: 0x%x, PciIrqPin: %d, IrqController: 0x%p, IrqNum: %u, IrqType: 0x%x\n",
            Index,
            IrqMapEntry->DevNum,
            IrqMapEntry->PciIrqPin,
            IrqMapEntry->IrqController,
            IrqMapEntry->IrqNum,
            IrqMapEntry->IrqType
            ));
          Index++;
        }
      }

      DEBUG ((DEBUG_INFO, "      IsCacheCoherent: %d\n", PcieInfo->IsCacheCoherent));

      DEBUG ((DEBUG_INFO, "      IsEnabled: %d\n", PcieInfo->IsEnabled));

      PcieInfoIndex++;
    }
  DEBUG_CODE_END();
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
AcpiDsdtPcieLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                        Status;
  ACPI_DSDT_PCIE_WORKER_PRIVATE     *Private;
  CONST VOID                        *Fdt;

  Private = mAcpiDsdtPcieWorker.Private;

  InitializeListHead (&Private->PcieHostBridgeInfoList);
  Private->NumPcieHostBridgeInfos = 0;
  Private->AcpiDsdtRootNode = NULL;
  Private->AcpiDsdtFixup    = NULL;

  Status = AcpiWorkerRegisterInstance (&mAcpiDsdtPcieWorker);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to register ACPI worker \"%a\"\n",
            __func__, mAcpiDsdtPcieWorker.Name));
    goto ErrOut;
  }

  Fdt = AcpiWorkerGetFdtBase ();
  if (Fdt == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get FDT base address\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  Status = FdtGetPcieInfos (Fdt, Private);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get PCIe information form FDT\n", __func__));
    goto ErrOut;
  }

  PrintInfos (Private);

  return EFI_SUCCESS;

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
AcpiDsdtPcieLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS    Status;

  //
  // Since the Infos are allocated in Constructor, to avoid some unexpected
  // circumstances that they are not released in the ReleaseResources() in
  // ACPI_WORKER_OPS, always perform the release here.
  //
  // The release function itself needs to ensure that it can be executed
  // multiple times safely.
  //
  FdtReleasePcieInfos (mAcpiDsdtPcieWorker.Private);

  Status = AcpiWorkerDeregisterInstance (mAcpiDsdtPcieWorker.Name);
  if (Status != EFI_SUCCESS){
    DEBUG ((DEBUG_ERROR, "%a: Failed to deregister ACPI worker \"%a\"\n",
            __func__, mAcpiDsdtPcieWorker.Name));
  }

  return EFI_SUCCESS;
}
