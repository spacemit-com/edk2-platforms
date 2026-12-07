/** @file
  ACPI worker: Fix up PCIe objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtHelperLib.h>
#include <Library/FdtLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiDsdtPcieLib.h"

STATIC
EFI_STATUS
FdtGetPcieHostBridgeInfo (
  IN CONST  VOID                    *Fdt,
  IN        INT32                   NodeOffset,
  OUT       PCIE_HOST_BRIDGE_INFO   **PcieInfo
  )
{
  EFI_STATUS                        Status;
  PCIE_HOST_BRIDGE_INFO             *Info;
  CONST UINT32                      *Val;
  INT32                             Len;
  UINT64                            Addr;
  UINT64                            Size;
  FDT_PCI_BUS_BRIDGE_RANGES_INFO    *RangesInfos;
  UINTN                             NumRangesInfos;
  FDT_PCI_BUS_BRIDGE_RANGES_INFO    *DmaRangesInfos;
  UINTN                             NumDmaRangesInfos;
  FDT_PCI_INTERRUPT_MAP_INFO        *IrqMapInfo;

  Info = AllocateZeroPool (sizeof (PCIE_HOST_BRIDGE_INFO));
  if (Info == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for PCIE_HOST_BRIDGE_INFO\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "linux,pci-domain", &Len);
  if (Val == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: No valid \"linux,pci-domain\" in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_NOT_FOUND;
    goto FreePcieInfo;
  }
  Info->Segment = Fdt32ToCpu (*Val);

  // Try to get config space range from the "reg" property named "config" first.
  Status = FdtGetNodeAddrSizeByName (Fdt, NodeOffset, "config", &Addr, &Size);
  if (Status != EFI_SUCCESS) {
    // If not found, get the first address-size pair in "reg" property as the
    // config space range.
    Status = FdtGetNodeAddrSize (Fdt, NodeOffset, 0, &Addr, &Size);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR,
              "%a: PCIe Segment %u: Failed to get config space range in FDT %a\n",
              __func__,
              Info->Segment,
              FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
      Status = EFI_NOT_FOUND;
      goto FreePcieInfo;
    }
  }
  Info->ConfigBase = Addr;
  Info->ConfigSize = Size;

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "bus-range", &Len);
  if ((Val == NULL) || (Len != sizeof (UINT32) * 2)) {
    DEBUG ((DEBUG_ERROR, "%a: PCIe Segment %u: No valid \"bus-range\" in FDT %a\n",
            __func__, Info->Segment, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_NOT_FOUND;
    goto FreePcieInfo;
  }
  Info->BusBase = Fdt32ToCpu (*Val);
  Info->BusLimit = Fdt32ToCpu (*(Val + 1));

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "numa-node-id", &Len);
  if ((Val != NULL) && (Len == sizeof (UINT32))) {
    Info->NumaNodeId = Fdt32ToCpu (*Val);
    Info->HasNumaNodeId = TRUE;
  }

  Status = FdtGetPciBusBridgeRangesInfo (Fdt, NodeOffset, "ranges", &RangesInfos, &NumRangesInfos);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: PCIe Segment %u: Failed to get \"ranges\" in FDT %a\n",
            __func__, Info->Segment, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    goto FreePcieInfo;
  }
  Info->RangesInfos = RangesInfos;
  Info->NumRangesInfos = NumRangesInfos;

  DmaRangesInfos = NULL;
  Status = FdtGetPciBusBridgeRangesInfo (Fdt, NodeOffset, "dma-ranges", &DmaRangesInfos, &NumDmaRangesInfos);
  if (Status == EFI_SUCCESS) {
    Info->DmaRangesInfos = DmaRangesInfos;
    Info->NumDmaRangesInfos = NumDmaRangesInfos;
  }

  IrqMapInfo = NULL;
  Status = FdtGetPciInterruptMapInfo (Fdt, NodeOffset, &IrqMapInfo);
  if (Status == EFI_SUCCESS) {
    Info->IrqMapInfo = IrqMapInfo;
  }

  Info->IsCacheCoherent = FdtDmaIsCoherent (Fdt, NodeOffset);

  Info->IsEnabled = FdtNodeIsEnabled (Fdt, NodeOffset);

  *PcieInfo = Info;

  return EFI_SUCCESS;

FreePcieInfo:
  FreePool (Info);
ErrOut:
  return Status;
}

// This function needs to ensure that it can be executed multiple times safely.
VOID
EFIAPI
FdtReleasePcieInfos (
  IN OUT    ACPI_DSDT_PCIE_WORKER_PRIVATE   *Private
  )
{
  LIST_ENTRY                *Entry;
  LIST_ENTRY                *NextEntry;
  PCIE_HOST_BRIDGE_INFO     *PcieInfo;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &Private->PcieHostBridgeInfoList) {
    PcieInfo = LIST_ENTRY_TO_PCIE_HOST_BRIDGE_INFO (Entry);
    RemoveEntryList (Entry);
    if (PcieInfo->IrqMapInfo != NULL) {
      FdtReleasePciInterruptMapInfo (PcieInfo->IrqMapInfo);
      PcieInfo->IrqMapInfo = NULL;
    }
    if (PcieInfo->DmaRangesInfos != NULL) {
      FdtReleasePciBusBridgeRangesInfo (PcieInfo->DmaRangesInfos);
      PcieInfo->DmaRangesInfos = NULL;
    }
    FdtReleasePciBusBridgeRangesInfo (PcieInfo->RangesInfos);
    FreePool (PcieInfo);
  }
  Private->NumPcieHostBridgeInfos = 0;
}

EFI_STATUS
EFIAPI
FdtGetPcieInfos (
  IN CONST  VOID                            *Fdt,
  IN OUT    ACPI_DSDT_PCIE_WORKER_PRIVATE   *Private
  )
{
  EFI_STATUS                Status;
  INT32                     Offset;
  INT32                     Len;
  CONST CHAR8               *DeviceType;
  PCIE_HOST_BRIDGE_INFO     *PcieInfo;

  //
  // Iterate through all PCIe host bridge device nodes in FDT and get their information.
  //
  for (Offset = FdtNextNode (Fdt, 0, NULL);
       Offset >= 0;
       Offset = FdtNextNode (Fdt, Offset, NULL)) {

    DeviceType = (CONST CHAR8 *) FdtGetProp (Fdt, Offset, "device_type", &Len);
    if (DeviceType == NULL || Len <= 0) {
      continue;
    }
    if (0 != AsciiStrCmp (DeviceType, "pci")) {
      continue;
    }

    Status = FdtGetPcieHostBridgeInfo (Fdt, Offset, &PcieInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to get PCIe host bridge info in FDT %a\n",
              __func__, FdtGetName ((VOID *) Fdt, Offset, NULL)));
      goto ReleaseInfos;
    }
    InsertTailList (&Private->PcieHostBridgeInfoList, &PcieInfo->Link);
    Private->NumPcieHostBridgeInfos++;
  }

  return EFI_SUCCESS;

ReleaseInfos:
  FdtReleasePcieInfos (Private);
  return Status;
}
