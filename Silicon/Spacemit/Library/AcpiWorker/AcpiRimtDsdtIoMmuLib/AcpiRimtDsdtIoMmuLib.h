/** @file
  ACPI worker: generate RIMT and fix up RISC-V IOMMU objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __ACPI_RIMT_DSDT_IOMMU_LIB_H__
#define __ACPI_RIMT_DSDT_IOMMU_LIB_H__

#include <Base.h>
#include <Library/AcpiWorkerLib.h>

//
// The values have the same meaning as that of Bit 0 in Flags of IOMMU Node
// in RIMT spec.
//
typedef enum {
  RiscVIoMmuDevTypePlatform   = 0,
  RiscVIoMmuDevTypePcie       = 1,
} RISCV_IOMMU_DEV_TYPE;

typedef struct {
  UINT32    NumaNodeId;
} RISCV_IOMMU_NUMA_INFO;

//
// The values have the same meaning as that of Bit 0 in Flags of Interrupt Wire
// Structure in RIMT spec.
//
typedef enum {
  RiscVIoMmuIrqWireTriggerEdge    = 0,
  RiscVIoMmuIrqWireTriggerLevel   = 1,
} RISCV_IOMMU_IRQ_WIRE_TRIGGER_MODE;

//
// The values have the same meaning as that of Bit 1 in Flags of Interrupt Wire
// Structure in RIMT spec.
//
typedef enum {
  RiscVIoMmuIrqWirePolarityLow    = 0,
  RiscVIoMmuIrqWirePolarityHigh   = 1,
} RISCV_IOMMU_IRQ_WIRE_POLARITY;

typedef struct {
  UINT32                                IrqNum;
  RISCV_IOMMU_IRQ_WIRE_TRIGGER_MODE     TriggerMode;
  RISCV_IOMMU_IRQ_WIRE_POLARITY         Polarity;
} RISCV_IOMMU_IRQ_WIRE_INFO;

typedef struct {
  LIST_ENTRY                    Link;

  UINTN                         Id;

  INTN                          FdtNodeOffset;

  RISCV_IOMMU_DEV_TYPE          DevType;

  UINT64                        Addr;
  UINT64                        Size;

  UINT16                        PcieSegment;
  UINT16                        PcieBdf;

  RISCV_IOMMU_NUMA_INFO         *NumaInfo;

  ACPI_WORKER_INTC_INFO         *WiredIntc;
  RISCV_IOMMU_IRQ_WIRE_INFO     *IrqWireInfos;
  UINT16                        NumIrqWireInfos;
} RISCV_IOMMU_INFO;

#define LIST_ENTRY_TO_RISCV_IOMMU_INFO(Entry)   \
  BASE_CR (Entry, RISCV_IOMMU_INFO, Link)

typedef struct {
  UINT32              SrcIdBase;
  UINT32              NumIds;
  UINT32              DestDevIdBase;

  RISCV_IOMMU_INFO    *DestIoMmu;

  BOOLEAN             AtsRequired;
  BOOLEAN             PriRequired;
} IOMMU_ID_MAPPING_INFO;

typedef struct {
  LIST_ENTRY              Link;

  UINTN                   Id;

  UINT16                  Segment;

  BOOLEAN                 AtsSupported;
  BOOLEAN                 PriSupported;

  IOMMU_ID_MAPPING_INFO   *IdMappingInfos;
  UINTN                   NumIdMappingInfos;
} PCIE_RC_IOMMU_INFO;

#define LIST_ENTRY_TO_PCIE_RC_IOMMU_INFO(Entry)   \
  BASE_CR (Entry, PCIE_RC_IOMMU_INFO, Link)

typedef struct {
  LIST_ENTRY              Link;

  UINTN                   Id;

  CONST CHAR8             *AslPath;

  IOMMU_ID_MAPPING_INFO   *IdMappingInfos;
  UINTN                   NumIdMappingInfos;
} PLAT_DEV_IOMMU_INFO;

#define LIST_ENTRY_TO_PLAT_DEV_IOMMU_INFO(Entry)   \
  BASE_CR (Entry, PLAT_DEV_IOMMU_INFO, Link)

typedef struct {
  LIST_ENTRY    RiscVIoMmuInfoList;
  UINTN         NumRiscVIoMmuInfos;

  LIST_ENTRY    PcieRcIoMmuInfoList;
  UINTN         NumPcieRcIoMmuInfos;

  LIST_ENTRY    PlatDevIoMmuInfoList;
  UINTN         NumPlatDevIoMmuInfos;

  VOID          **AcpiRimt;             // A pointer to the pointer to RIMT.

  VOID          *AcpiDsdtRootNode;
  VOID          *AcpiDsdtFixup;         // A pointer to the DSDT after fixup.
} ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE;

//
// A helper structure to construct RIMT nodes.
//
typedef struct {
  UINTN     Size;       // Size of the node.
  UINTN     Offset;     // Offset of the node relative to the start of RIMT.
  VOID      *Info;      // Pointer to the info structure for this node.
} RIMT_NODE_HELPER;

EFI_STATUS
EFIAPI
FdtGetRiscVIoMmuInfos (
  IN CONST  VOID                                  *Fdt,
  IN OUT    ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private
  );

VOID
EFIAPI
FdtReleaseRiscVIoMmuInfos (
  IN OUT    ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private
  );

VOID
EFIAPI
RimtFillNodeHelpersWithInfos (
  IN OUT    RIMT_NODE_HELPER                      *NodeHelpers,
  IN        UINTN                                 NumNodeHelpers,
  IN CONST  ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private
  );

EFI_STATUS
EFIAPI
RimtConstruct (
  IN OUT    VOID                                  *Rimt,
  IN        UINTN                                 RimtSize,
  IN CONST  ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private,
  IN CONST  RIMT_NODE_HELPER                      *NodeHelpers
  );

EFI_STATUS
EFIAPI
AmlDsdtIoMmuFixup (
  IN CONST  ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER           **DsdtFixup
  );

#endif /* ifndef __ACPI_RIMT_DSDT_IOMMU_LIB_H__ */
