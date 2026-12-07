/** @file
  ACPI worker: generate RIMT and fix up RISC-V IOMMU objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <BitOps.h>
#include <IndustryStandard/Acpi.h>
#include <IndustryStandard/RiscVIoMappingTable.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>

#include "AcpiRimtDsdtIoMmuLib.h"

#define RIMT_FLAGS_SET(Name, Value)   \
  (((Value) << (RIMT_ ## Name ## _OFFSET)) & (RIMT_ ## Name ## _MASK))

#define RIMT_IOMMU_FLAGS_TYPE_BIT_MASK                BIT (RIMT_IOMMU_FLAGS_TYPE_BIT_OFFSET)
#define RIMT_IOMMU_FLAGS_PROXIMITY_DOMAIN_BIT_MASK    BIT (RIMT_IOMMU_FLAGS_PROXIMITY_DOMAIN_BIT_OFFSET)

#define RIMT_IOMMU_FLAGS(Type, Proximity)                       \
  RIMT_FLAGS_SET (IOMMU_FLAGS_TYPE_BIT, Type) |                 \
  RIMT_FLAGS_SET (IOMMU_FLAGS_PROXIMITY_DOMAIN_BIT, Proximity)

#define RIMT_IRQ_WIRE_FLAGS(TriggerMode, Polarity)  \
  ((((TriggerMode) << 0) & BIT (0)) | (((Polarity) << 1) & BIT (1)))

#define RIMT_PCIERC_FLAGS_ATS_BIT_MASK        BIT (RIMT_PCIERC_FLAGS_ATS_BIT_OFFSET)
#define RIMT_PCIERC_FLAGS_PRI_BIT_MASK        BIT (RIMT_PCIERC_FLAGS_PRI_BIT_OFFSET)

#define RIMT_PCIERC_FLAGS(AtsSupported, PriSupported)       \
  RIMT_FLAGS_SET (PCIERC_FLAGS_ATS_BIT, AtsSupported) |     \
  RIMT_FLAGS_SET (PCIERC_FLAGS_PRI_BIT, PriSupported)

#define RIMT_ID_MAPPING_FLAGS_ATS_BIT_MASK    BIT (RIMT_ID_MAPPING_FLAGS_ATS_BIT_OFFSET)
#define RIMT_ID_MAPPING_FLAGS_PRI_BIT_MASK    BIT (RIMT_ID_MAPPING_FLAGS_PRI_BIT_OFFSET)

#define RIMT_ID_MAPPING_FLAGS(AtsRequired, PriRequired)     \
  RIMT_FLAGS_SET (ID_MAPPING_FLAGS_ATS_BIT, AtsRequired) |  \
  RIMT_FLAGS_SET (ID_MAPPING_FLAGS_PRI_BIT, PriRequired)

STATIC
VOID
FillIoMmuNodeHelpersWithInfos (
  IN OUT    RIMT_NODE_HELPER    *IoMmuNodeHelpers,
  IN CONST  LIST_ENTRY          *IoMmuInfoList,
  IN        UINTN               NumIoMmuInfos
  )
{
  LIST_ENTRY          *Entry;
  RISCV_IOMMU_INFO    *IoMmuInfo;
  UINTN               Index;

  Index = 0;
  BASE_LIST_FOR_EACH (Entry, IoMmuInfoList) {
    if (Index > NumIoMmuInfos) {
      break;
    }

    IoMmuInfo = LIST_ENTRY_TO_RISCV_IOMMU_INFO (Entry);

    IoMmuNodeHelpers[Index].Size =
      sizeof (EFI_ACPI_6_6_RIMT_IOMMU_NODE_STRUCTURE) +
      sizeof (EFI_ACPI_6_6_RIMT_INTERRUPT_WIRE_STRUCTURE) * IoMmuInfo->NumIrqWireInfos;
    IoMmuNodeHelpers[Index].Info = IoMmuInfo;

    Index++;
  }
}

STATIC
VOID
FillPcieRcNodeHelpersWithInfos (
  IN OUT    RIMT_NODE_HELPER    *PcieRcNodeHelpers,
  IN CONST  LIST_ENTRY          *PcieRcInfoList,
  IN        UINTN               NumPcieRcInfos
  )
{
  LIST_ENTRY            *Entry;
  PCIE_RC_IOMMU_INFO    *PcieRcInfo;
  UINTN                 Index;

  Index = 0;
  BASE_LIST_FOR_EACH (Entry, PcieRcInfoList) {
    if (Index > NumPcieRcInfos) {
      break;
    }

    PcieRcInfo = LIST_ENTRY_TO_PCIE_RC_IOMMU_INFO (Entry);

    PcieRcNodeHelpers[Index].Size =
      sizeof (EFI_ACPI_6_6_RIMT_PCIE_ROOT_COMPLEX_NODE_STRUCTURE) +
      sizeof (EFI_ACPI_6_6_RIMT_ID_MAPPING_STRUCTURE) * PcieRcInfo->NumIdMappingInfos;
    PcieRcNodeHelpers[Index].Info = PcieRcInfo;

    Index++;
  }
}

STATIC
VOID
FillPlatDevNodeHelpersWithInfos (
  IN OUT    RIMT_NODE_HELPER    *PlatDevNodeHelpers,
  IN CONST  LIST_ENTRY          *PlatDevInfoList,
  IN        UINTN               NumPlatDevInfos
  )
{
  LIST_ENTRY            *Entry;
  PLAT_DEV_IOMMU_INFO   *PlatDevInfo;
  UINTN                 Index;
  UINTN                 StrSize;
  UINTN                 NodeSize;

  Index = 0;
  BASE_LIST_FOR_EACH (Entry, PlatDevInfoList) {
    if (Index > NumPlatDevInfos) {
      break;
    }

    PlatDevInfo = LIST_ENTRY_TO_PLAT_DEV_IOMMU_INFO (Entry);

    StrSize = AsciiStrLen (PlatDevInfo->AslPath) + 1;
    NodeSize = sizeof (EFI_ACPI_6_6_RIMT_NODE_HEADER_STRUCTURE)   // Node header
                  + sizeof (UINT16)                               // ID mapping array offset
                  + sizeof (UINT16)                               // Number of ID mappings
                  + StrSize;                                      // Device Object Name
    // Add padding to make the ID mapping array aligned at 4-byte offset.
    NodeSize = ((NodeSize + 3) >> 2) << 2;
    // ID Mapping Array
    NodeSize += sizeof (EFI_ACPI_6_6_RIMT_ID_MAPPING_STRUCTURE) * PlatDevInfo->NumIdMappingInfos;

    PlatDevNodeHelpers[Index].Size = NodeSize;
    PlatDevNodeHelpers[Index].Info = PlatDevInfo;

    Index++;
  }
}

STATIC
VOID
PrintNodeHelpers (
  IN CONST  RIMT_NODE_HELPER  *NodeHelpers,
  IN        UINTN             NumNodeHelpers
  )
{
  DEBUG_CODE_BEGIN ();
    UINTN                   Index;
    CONST RIMT_NODE_HELPER  *Helper;

    DEBUG ((DEBUG_INFO, "ACPI worker [AcpiRimtDsdtIoMmu] RIMT node helpers:\n"));

    for (Index = 0; Index < NumNodeHelpers; Index++) {
      Helper = &NodeHelpers[Index];
      DEBUG ((DEBUG_INFO, "  [%u] Size: %u, Offset: %u, Info: 0x%p\n",
              Index, Helper->Size, Helper->Offset, Helper->Info));
    }
  DEBUG_CODE_END ();
}

VOID
EFIAPI
RimtFillNodeHelpersWithInfos (
  IN OUT    RIMT_NODE_HELPER                      *NodeHelpers,
  IN        UINTN                                 NumNodeHelpers,
  IN CONST  ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private
  )
{
  RIMT_NODE_HELPER      *IoMmuNodeHelpers;
  RIMT_NODE_HELPER      *PcieRcNodeHelpers;
  RIMT_NODE_HELPER      *PlatDevNodeHelpers;
  UINTN                 Index;

  //
  // We will place RIMT nodes in this order:
  //    IOMMU nodes
  //    PCIe RC nodes
  //    Platform Device nodes
  //
  // Here place the helper structures in the same order too.
  //
  IoMmuNodeHelpers = NodeHelpers;
  PcieRcNodeHelpers = IoMmuNodeHelpers + Private->NumRiscVIoMmuInfos;
  PlatDevNodeHelpers = PcieRcNodeHelpers + Private->NumPcieRcIoMmuInfos;

  FillIoMmuNodeHelpersWithInfos (IoMmuNodeHelpers,
                                 &Private->RiscVIoMmuInfoList,
                                 Private->NumRiscVIoMmuInfos);
  FillPcieRcNodeHelpersWithInfos (PcieRcNodeHelpers,
                                  &Private->PcieRcIoMmuInfoList,
                                  Private->NumPcieRcIoMmuInfos);
  FillPlatDevNodeHelpersWithInfos (PlatDevNodeHelpers,
                                   &Private->PlatDevIoMmuInfoList,
                                   Private->NumPlatDevIoMmuInfos);
  NodeHelpers[0].Offset = sizeof (EFI_ACPI_6_6_RIMT_STRUCTURE);
  for (Index = 1; Index < NumNodeHelpers; Index++) {
    NodeHelpers[Index].Offset = NodeHelpers[Index - 1].Offset + NodeHelpers[Index - 1].Size;
  }

  PrintNodeHelpers (NodeHelpers, NumNodeHelpers);
}

STATIC
CONST
RIMT_NODE_HELPER *
FindNodeHelperWithMatchingInfo (
  IN CONST  RIMT_NODE_HELPER  *NodeHelpers,
  IN        UINTN             NumNodeHelpers,
  IN CONST  VOID              *Info
  )
{
  UINTN   Index;

  for (Index = 0; Index < NumNodeHelpers; Index++) {
    if (NodeHelpers[Index].Info == Info) {
      return &NodeHelpers[Index];
    }
  }

  return NULL;
}

EFI_STATUS
EFIAPI
RimtConstruct (
  IN OUT    VOID                                  *Rimt,
  IN        UINTN                                 RimtSize,
  IN CONST  ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private,
  IN CONST  RIMT_NODE_HELPER                      *NodeHelpers
  )
{
  EFI_ACPI_6_6_RIMT_STRUCTURE                           *RimtHeader;
  EFI_ACPI_DESCRIPTION_HEADER                           *AcpiHeader;
  CONST RIMT_NODE_HELPER                                *IoMmuNodeHelpers;
  CONST RIMT_NODE_HELPER                                *PcieRcNodeHelpers;
  CONST RIMT_NODE_HELPER                                *PlatDevNodeHelpers;
  CONST RIMT_NODE_HELPER                                *NodeHelper;
  VOID                                                  *RimtNode;
  UINTN                                                 RimtNodeId;
  UINTN                                                 Index;
  UINTN                                                 J;
  EFI_ACPI_6_6_RIMT_IOMMU_NODE_STRUCTURE                *RimtIoMmuNode;
  EFI_ACPI_6_6_RIMT_INTERRUPT_WIRE_STRUCTURE            *RimtIrqWireStruct;
  RISCV_IOMMU_INFO                                      *IoMmuInfo;
  EFI_ACPI_6_6_RIMT_PCIE_ROOT_COMPLEX_NODE_STRUCTURE    *RimtPcieRcNode;
  PCIE_RC_IOMMU_INFO                                    *PcieRcInfo;
  EFI_ACPI_6_6_RIMT_PLATFORM_DEVICE_NODE_STRUCTURE      *RimtPlatDevNode;
  PLAT_DEV_IOMMU_INFO                                   *PlatDevInfo;
  EFI_ACPI_6_6_RIMT_ID_MAPPING_STRUCTURE                *RimtIdMappingStruct;
  CONST RIMT_NODE_HELPER                                *DestIoMmuNodeHelper;

  RimtHeader = (EFI_ACPI_6_6_RIMT_STRUCTURE *) Rimt;
  AcpiHeader = &RimtHeader->Header;

  IoMmuNodeHelpers = NodeHelpers;
  PcieRcNodeHelpers = IoMmuNodeHelpers + Private->NumRiscVIoMmuInfos;
  PlatDevNodeHelpers = PcieRcNodeHelpers + Private->NumPcieRcIoMmuInfos;

  //
  // ACPI header
  //
  AcpiHeader->Signature = EFI_ACPI_6_6_RIMT_TABLE_SIGNATURE;
  AcpiHeader->Length = RimtSize;
  AcpiHeader->Revision = EFI_ACPI_6_6_RIMT_STRUCTURE_VERSION;
  // The actual checksum will be calculated before the ACPI table is installed in AcpiFactoryDxe.
  AcpiHeader->Checksum = 0;
  CopyMem ((VOID *) AcpiHeader->OemId,
           PcdGetPtr (PcdAcpiDefaultOemId),
           MIN (PcdGetSize (PcdAcpiDefaultOemId), sizeof (AcpiHeader->OemId)));
  AcpiHeader->OemTableId = PcdGet64 (PcdAcpiDefaultOemTableId);
  AcpiHeader->OemRevision = PcdGet32 (PcdAcpiDefaultOemRevision);
  AcpiHeader->CreatorId = PcdGet32 (PcdAcpiDefaultCreatorId);
  AcpiHeader->CreatorRevision = PcdGet32 (PcdAcpiDefaultCreatorRevision);

  //
  // RIMT fields before nodes
  //
  RimtHeader->NumberOfRimtNodes = Private->NumRiscVIoMmuInfos +
                                  Private->NumPcieRcIoMmuInfos +
                                  Private->NumPlatDevIoMmuInfos;
  RimtHeader->OffsetToRimtNodeArray = sizeof (EFI_ACPI_6_6_RIMT_STRUCTURE);

  //
  // RIMT IOMMU nodes
  //
  RimtNode = Rimt + sizeof (EFI_ACPI_6_6_RIMT_STRUCTURE);
  RimtNodeId = 0;
  for (Index = 0; Index < Private->NumRiscVIoMmuInfos; Index++) {
    RimtIoMmuNode = (EFI_ACPI_6_6_RIMT_IOMMU_NODE_STRUCTURE *) RimtNode;
    NodeHelper = &IoMmuNodeHelpers[Index];
    IoMmuInfo = (RISCV_IOMMU_INFO *) NodeHelper->Info;

    RimtIoMmuNode->Header.Type = 0;
    RimtIoMmuNode->Header.Revision = EFI_ACPI_6_6_RIMT_IOMMU_NODE_STRUCTURE_VERSION;
    RimtIoMmuNode->Header.Length = NodeHelper->Size;
    RimtIoMmuNode->Header.Reserved = 0;
    RimtIoMmuNode->Header.Id = RimtNodeId;

    RimtIoMmuNode->HardwareId = 0;
    RimtIoMmuNode->BaseAddress = IoMmuInfo->Addr;
    RimtIoMmuNode->Flags = RIMT_IOMMU_FLAGS (IoMmuInfo->DevType,
                                             IoMmuInfo->NumaInfo == NULL ? 0 : 1);
    if (IoMmuInfo->NumaInfo != NULL) {
      RimtIoMmuNode->ProximityDomain = IoMmuInfo->NumaInfo->NumaNodeId;
    }
    RimtIoMmuNode->PcieSegmentNumber = IoMmuInfo->PcieSegment;
    RimtIoMmuNode->PcieBdf = IoMmuInfo->PcieBdf;
    RimtIoMmuNode->NumberOfInterruptWires = IoMmuInfo->NumIrqWireInfos;
    RimtIoMmuNode->InterruptWireArrayOffset = sizeof (EFI_ACPI_6_6_RIMT_IOMMU_NODE_STRUCTURE);

    RimtIrqWireStruct = (EFI_ACPI_6_6_RIMT_INTERRUPT_WIRE_STRUCTURE *) (
                            RimtNode + sizeof (EFI_ACPI_6_6_RIMT_IOMMU_NODE_STRUCTURE));
    for (J = 0; J < IoMmuInfo->NumIrqWireInfos; J++) {
      RimtIrqWireStruct->InterruptNumber = IoMmuInfo->WiredIntc->GsiBase + IoMmuInfo->IrqWireInfos[J].IrqNum;
      RimtIrqWireStruct->Flags = RIMT_IRQ_WIRE_FLAGS (IoMmuInfo->IrqWireInfos[J].TriggerMode,
                                                      IoMmuInfo->IrqWireInfos[J].Polarity);
      RimtIrqWireStruct++;
    }

    RimtNode += NodeHelper->Size;
    RimtNodeId++;
  }

  //
  // RIMT PCIe RC nodes
  //
  for (Index = 0; Index < Private->NumPcieRcIoMmuInfos; Index++) {
    RimtPcieRcNode = (EFI_ACPI_6_6_RIMT_PCIE_ROOT_COMPLEX_NODE_STRUCTURE *) RimtNode;
    NodeHelper = &PcieRcNodeHelpers[Index];
    PcieRcInfo = (PCIE_RC_IOMMU_INFO *) NodeHelper->Info;

    RimtPcieRcNode->Header.Type = 1;
    RimtPcieRcNode->Header.Revision = EFI_ACPI_6_6_RIMT_PCIE_ROOT_COMPLEX_NODE_STRUCTURE_VERSION;
    RimtPcieRcNode->Header.Length = NodeHelper->Size;
    RimtPcieRcNode->Header.Reserved = 0;
    RimtPcieRcNode->Header.Id = RimtNodeId;

    RimtPcieRcNode->Flags = RIMT_PCIERC_FLAGS (PcieRcInfo->AtsSupported ? 1 : 0,
                                               PcieRcInfo->PriSupported ? 1 : 0);
    RimtPcieRcNode->Reserved = 0;
    RimtPcieRcNode->PcieSegmentNumber = PcieRcInfo->Segment;
    RimtPcieRcNode->IdMappingArrayOffset = sizeof (EFI_ACPI_6_6_RIMT_PCIE_ROOT_COMPLEX_NODE_STRUCTURE);
    RimtPcieRcNode->NumberOfIdMappings = PcieRcInfo->NumIdMappingInfos;

    RimtIdMappingStruct = (EFI_ACPI_6_6_RIMT_ID_MAPPING_STRUCTURE *) (
                              RimtNode + sizeof (EFI_ACPI_6_6_RIMT_PCIE_ROOT_COMPLEX_NODE_STRUCTURE));
    for (J = 0; J < PcieRcInfo->NumIdMappingInfos; J++) {
      RimtIdMappingStruct->SourceIdBase = PcieRcInfo->IdMappingInfos[J].SrcIdBase;
      RimtIdMappingStruct->NumberOfIDs = PcieRcInfo->IdMappingInfos[J].NumIds;
      RimtIdMappingStruct->DestinationDeviceIdBase = PcieRcInfo->IdMappingInfos[J].DestDevIdBase;

      DestIoMmuNodeHelper = FindNodeHelperWithMatchingInfo (
                              IoMmuNodeHelpers,
                              Private->NumRiscVIoMmuInfos,
                              PcieRcInfo->IdMappingInfos[J].DestIoMmu
                              );
      if (DestIoMmuNodeHelper == NULL) {
        DEBUG ((
          DEBUG_ERROR,
          "%a: PCIe RC node (ID: %u): Cannot find matching destination IOMMU node helper\n",
          __func__,
          RimtNodeId
          ));
        return EFI_NOT_FOUND;
      }
      RimtIdMappingStruct->DestinationIommuOffset = DestIoMmuNodeHelper->Offset;

      RimtIdMappingStruct->Flags = RIMT_ID_MAPPING_FLAGS (
                                      PcieRcInfo->IdMappingInfos[J].AtsRequired ? 1 : 0,
                                      PcieRcInfo->IdMappingInfos[J].PriRequired ? 1 : 0
                                      );

      RimtIdMappingStruct++;
    }

    RimtNode += NodeHelper->Size;
    RimtNodeId++;
  }

  //
  // RIMT Platform Device nodes
  //
  for (Index = 0; Index < Private->NumPlatDevIoMmuInfos; Index++) {
    RimtPlatDevNode = (EFI_ACPI_6_6_RIMT_PLATFORM_DEVICE_NODE_STRUCTURE *) RimtNode;
    NodeHelper = &PlatDevNodeHelpers[Index];
    PlatDevInfo = (PLAT_DEV_IOMMU_INFO *) NodeHelper->Info;

    RimtPlatDevNode->Header.Type = 2;
    RimtPlatDevNode->Header.Revision = EFI_ACPI_6_6_RIMT_PLATFORM_DEVICE_NODE_STRUCTURE_VERSION;
    RimtPlatDevNode->Header.Length = NodeHelper->Size;
    RimtPlatDevNode->Header.Reserved = 0;
    RimtPlatDevNode->Header.Id = RimtNodeId;

    RimtPlatDevNode->IdMappingArrayOffset =
      NodeHelper->Size - sizeof (EFI_ACPI_6_6_RIMT_ID_MAPPING_STRUCTURE) * PlatDevInfo->NumIdMappingInfos;
    RimtPlatDevNode->NumberOfIdMappings = PlatDevInfo->NumIdMappingInfos;
    CopyMem (RimtPlatDevNode->DeviceObjectName,
             PlatDevInfo->AslPath,
             AsciiStrLen (PlatDevInfo->AslPath) + 1);

    RimtIdMappingStruct = (EFI_ACPI_6_6_RIMT_ID_MAPPING_STRUCTURE *) (
                              RimtNode + RimtPlatDevNode->IdMappingArrayOffset);
    for (J = 0; J < PlatDevInfo->NumIdMappingInfos; J++) {
      RimtIdMappingStruct->SourceIdBase = PlatDevInfo->IdMappingInfos[J].SrcIdBase;
      RimtIdMappingStruct->NumberOfIDs = PlatDevInfo->IdMappingInfos[J].NumIds;
      RimtIdMappingStruct->DestinationDeviceIdBase = PlatDevInfo->IdMappingInfos[J].DestDevIdBase;

      DestIoMmuNodeHelper = FindNodeHelperWithMatchingInfo (
                              IoMmuNodeHelpers,
                              Private->NumRiscVIoMmuInfos,
                              PlatDevInfo->IdMappingInfos[J].DestIoMmu
                              );
      if (DestIoMmuNodeHelper == NULL) {
        DEBUG ((
          DEBUG_ERROR,
          "%a: Platform Device node (ID: %u): Cannot find matching destination IOMMU node helper\n",
          __func__,
          RimtNodeId
          ));
        return EFI_NOT_FOUND;
      }
      RimtIdMappingStruct->DestinationIommuOffset = DestIoMmuNodeHelper->Offset;

      RimtIdMappingStruct->Flags = RIMT_ID_MAPPING_FLAGS (
                                      PlatDevInfo->IdMappingInfos[J].AtsRequired ? 1 : 0,
                                      PlatDevInfo->IdMappingInfos[J].PriRequired ? 1 : 0
                                      );

      RimtIdMappingStruct++;
    }

    RimtNode += NodeHelper->Size;
    RimtNodeId++;
  }

  return EFI_SUCCESS;
}
