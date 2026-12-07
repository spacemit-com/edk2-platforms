/** @file
  ACPI worker: Fix up PCIe objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __ACPI_DSDT_PCIE_LIB_H__
#define __ACPI_DSDT_PCIE_LIB_H__

#include <Base.h>
#include <Library/FdtHelperLib.h>

typedef struct {
  LIST_ENTRY                        Link;

  UINT32                            Segment;

  UINT64                            ConfigBase;
  UINT64                            ConfigSize;

  UINT32                            BusBase;
  UINT32                            BusLimit;

  FDT_PCI_BUS_BRIDGE_RANGES_INFO    *RangesInfos;
  UINTN                             NumRangesInfos;

  FDT_PCI_BUS_BRIDGE_RANGES_INFO    *DmaRangesInfos;
  UINTN                             NumDmaRangesInfos;

  FDT_PCI_INTERRUPT_MAP_INFO        *IrqMapInfo;

  UINT32                            NumaNodeId;
  BOOLEAN                           HasNumaNodeId;

  BOOLEAN                           IsCacheCoherent;

  BOOLEAN                           IsEnabled;
} PCIE_HOST_BRIDGE_INFO;

#define LIST_ENTRY_TO_PCIE_HOST_BRIDGE_INFO(Entry)  \
  BASE_CR (Entry, PCIE_HOST_BRIDGE_INFO, Link)

typedef struct {
  LIST_ENTRY    PcieHostBridgeInfoList;
  UINTN         NumPcieHostBridgeInfos;

  VOID          *AcpiDsdtRootNode;
  VOID          *AcpiDsdtFixup;   // A pointer to the DSDT after fixup.
} ACPI_DSDT_PCIE_WORKER_PRIVATE;

EFI_STATUS
EFIAPI
FdtGetPcieInfos (
  IN CONST  VOID                            *Fdt,
  IN OUT    ACPI_DSDT_PCIE_WORKER_PRIVATE   *Private
  );

VOID
EFIAPI
FdtReleasePcieInfos (
  IN OUT    ACPI_DSDT_PCIE_WORKER_PRIVATE   *Private
  );

EFI_STATUS
EFIAPI
AmlDsdtPcieFixup (
  IN CONST  ACPI_DSDT_PCIE_WORKER_PRIVATE   *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER     **DsdtFixup
  );

#endif /* ifndef __ACPI_DSDT_PCIE_LIB_H__ */
