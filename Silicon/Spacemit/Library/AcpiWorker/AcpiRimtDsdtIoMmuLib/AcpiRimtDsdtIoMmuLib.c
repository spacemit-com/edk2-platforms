/** @file
  ACPI worker: generate RIMT and fix up RISC-V IOMMU objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <IndustryStandard/RiscVIoMappingTable.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtHelperLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiRimtDsdtIoMmuLib.h"

STATIC
EFI_STATUS
EFIAPI
AcpiRimtDsdtIoMmuOpGenerateTables (
  IN    ACPI_WORKER     *This,
  OUT   VOID            ***Tables,
  OUT   UINTN           *NumTables
  )
{
  EFI_STATUS                              Status;
  ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE     *Private;
  UINTN                                   NumNodes;
  RIMT_NODE_HELPER                        *NodeHelpers;
  UINTN                                   RimtSize;
  UINTN                                   Index;
  VOID                                    *Rimt;
  VOID                                    **TableArray;

  if (This == NULL || Tables == NULL || NumTables == NULL) {
    Status = EFI_INVALID_PARAMETER;
    goto ErrOut;
  }

  Private = (ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE *) This->Private;

  NumNodes = Private->NumRiscVIoMmuInfos +
             Private->NumPcieRcIoMmuInfos +
             Private->NumPlatDevIoMmuInfos;

  if (NumNodes == 0) {
    // No node exist, we don't need to generate RIMT.
    DEBUG ((DEBUG_INFO, "%a: No IOMMU nodes, not need to generate RIMT\n", __func__));
    *Tables = NULL;
    *NumTables = 0;
    return EFI_SUCCESS;
  }
#if 0
  //
  // TODO: Whether need this check?
  // It seems that it still works if there is only one IOMMU node in RIMT.
  //
  else if (NumNodes < RIMT_MINIMAL_NUMBER_OF_NODES_ALLOWED) {
    // Number of RIMT nodes is too few.
    DEBUG ((
      DEBUG_ERROR,
      "%a: Too few number of RIMT nodes (current: %u, minimal allowed: %d)\n",
      __func__,
      NumNodes,
      RIMT_MINIMAL_NUMBER_OF_NODES_ALLOWED
      ));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }
#endif

  NodeHelpers = AllocateZeroPool (sizeof (RIMT_NODE_HELPER) * NumNodes);
  if (NodeHelpers == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RIMT_NODE_HELPER\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  RimtFillNodeHelpersWithInfos (NodeHelpers, NumNodes, Private);

  RimtSize = 0;
  RimtSize += sizeof (EFI_ACPI_6_6_RIMT_STRUCTURE);
  for (Index = 0; Index < NumNodes; Index++) {
    RimtSize += NodeHelpers[Index].Size;
  }
  Rimt = AllocateZeroPool (RimtSize);
  if (Rimt == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for ACPI RIMT\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeNodeHelpers;
  }

  Status = RimtConstruct (Rimt, RimtSize, Private, NodeHelpers);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to construct ACPI RIMT\n", __func__));
    goto FreeRimt;
  }

  // An array with only one element, which is used to store the pointer to RIMT.
  TableArray = AllocateZeroPool (sizeof (VOID *));
  if (TableArray == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for a ACPI table array\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeRimt;
  }
  TableArray[0] = Rimt;

  Private->AcpiRimt = TableArray;

  *Tables = TableArray;
  *NumTables = 1;

  // Not need the NodeHelpers buffer anymore, free it.
  FreePool (NodeHelpers);

  return EFI_SUCCESS;

FreeRimt:
  FreePool (Rimt);
FreeNodeHelpers:
  FreePool (NodeHelpers);
ErrOut:
  return Status;
}

STATIC
EFI_STATUS
EFIAPI
AcpiRimtDsdtIoMmuOpFixupTables (
  IN      ACPI_WORKER     *This,
  IN OUT  LIST_ENTRY      *TableList
  )
{
  EFI_STATUS                              Status;
  ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE     *Private;
  ACPI_TABLE_LIST_ENTRY                   *DsdtEntry;
  EFI_ACPI_DESCRIPTION_HEADER             *DsdtFixup;
  VOID                                    *RootNode;

  if (This == NULL || TableList == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE *) This->Private;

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

  Status = AmlDsdtIoMmuFixup (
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
AcpiRimtDsdtIoMmuOpReleaseResources (
  IN    ACPI_WORKER     *This
  )
{
  ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private;
  VOID                                  *Rimt;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE *) This->Private;

  AcpiWorkerAmlReleaseRootNode (&Private->AcpiDsdtRootNode);

  if (Private->AcpiDsdtFixup != NULL) {
    FreePool (Private->AcpiDsdtFixup);
    Private->AcpiDsdtFixup = NULL;
  }

  if (Private->AcpiRimt != NULL) {
    Rimt = *(Private->AcpiRimt);
    if (Rimt != NULL) {
      // Free memory of RIMT.
      FreePool (Rimt);
      Rimt = NULL;
    }
    // Free memory of the pointer to RIMT.
    FreePool (Private->AcpiRimt);
    Private->AcpiRimt = NULL;
  }

  FdtReleaseRiscVIoMmuInfos (Private);

  return EFI_SUCCESS;
}

STATIC ACPI_WORKER_OPS mAcpiRimtDsdtIoMmuWorkerOps = {
  .GenerateTables       = AcpiRimtDsdtIoMmuOpGenerateTables,
  .FixupTables          = AcpiRimtDsdtIoMmuOpFixupTables,
  .ReleaseResources     = AcpiRimtDsdtIoMmuOpReleaseResources,
};

STATIC ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE mAcpiRimtDsdtIoMmuWorkerPrivate;

STATIC ACPI_WORKER mAcpiRimtDsdtIoMmuWorker = {
  .Name     = "AcpiRimtDsdtIoMmu",
  .Ops      = &mAcpiRimtDsdtIoMmuWorkerOps,
  .Private  = &mAcpiRimtDsdtIoMmuWorkerPrivate,
};

STATIC
VOID
PrintInfos (
  IN CONST  ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private
  )
{
  DEBUG_CODE_BEGIN ();
    LIST_ENTRY                  *Entry;
    UINTN                       Index;
    RISCV_IOMMU_INFO            *IoMmuInfo;
    PCIE_RC_IOMMU_INFO          *PcieRcInfo;
    PLAT_DEV_IOMMU_INFO         *PlatDevInfo;
    RISCV_IOMMU_IRQ_WIRE_INFO   *IrqWireInfo;
    CONST CHAR8                 *Str;
    IOMMU_ID_MAPPING_INFO       *IdMappingInfo;

    DEBUG ((DEBUG_INFO, "ACPI worker [AcpiRimtDsdtIoMmu] Infos:\n"));

    DEBUG ((DEBUG_INFO, "  Num of RiscVIoMmuInfos: %u\n", Private->NumRiscVIoMmuInfos));
    BASE_LIST_FOR_EACH (Entry, &Private->RiscVIoMmuInfoList) {
      IoMmuInfo = LIST_ENTRY_TO_RISCV_IOMMU_INFO (Entry);

      DEBUG ((DEBUG_INFO, "    RiscVIoMmuInfo[%u] (0x%p):\n", IoMmuInfo->Id, IoMmuInfo));
      DEBUG ((DEBUG_INFO, "      FdtNodeOffset: 0x%x\n", IoMmuInfo->FdtNodeOffset));
      switch (IoMmuInfo->DevType) {
        case RiscVIoMmuDevTypePlatform:
          DEBUG ((DEBUG_INFO, "      DevType: platform device\n"));
          DEBUG ((DEBUG_INFO, "      Addr: 0x%lx\n", IoMmuInfo->Addr));
          DEBUG ((DEBUG_INFO, "      Size: 0x%lx\n", IoMmuInfo->Size));
          break;
        case RiscVIoMmuDevTypePcie:
          DEBUG ((DEBUG_INFO, "      DevType: PCIe device\n"));
          DEBUG ((DEBUG_INFO, "      PcieSegment: 0x%lx\n", IoMmuInfo->PcieSegment));
          DEBUG ((DEBUG_INFO, "      PcieBdf: 0x%lx\n", IoMmuInfo->PcieBdf));
          break;
        default:
          DEBUG ((DEBUG_INFO, "      DevType: (invalid)\n"));
          break;
      }
      if (IoMmuInfo->NumaInfo != NULL) {
        DEBUG ((DEBUG_INFO, "      NumaInfo: NumaNodeId: %u\n", IoMmuInfo->NumaInfo->NumaNodeId));
      } else {
        DEBUG ((DEBUG_INFO, "      NumaInfo: (NULL)\n"));
      }
      DEBUG ((DEBUG_INFO,
              "      WiredIntc: %a (GSI base: %u)\n",
              IoMmuInfo->WiredIntc->AslPath,
              IoMmuInfo->WiredIntc->GsiBase));
      DEBUG ((DEBUG_INFO, "      NumIrqWireInfos: %u\n", IoMmuInfo->NumIrqWireInfos));
      for (Index = 0; Index < IoMmuInfo->NumIrqWireInfos; Index++) {
        IrqWireInfo = &IoMmuInfo->IrqWireInfos[Index];
        DEBUG ((DEBUG_INFO, "        IrqWireInfo[%u]: IrqNum: %u, ", Index, IrqWireInfo->IrqNum));
        switch (IrqWireInfo->TriggerMode) {
          case RiscVIoMmuIrqWireTriggerEdge:
            Str = "Edge Triggered";
            break;
          case RiscVIoMmuIrqWireTriggerLevel:
            Str = "Level Triggered";
            break;
          default:
            Str = "(invalid)";
            break;
        }
        DEBUG ((DEBUG_INFO, "TriggerMode: %a, ", Str));
        switch (IrqWireInfo->Polarity) {
          case RiscVIoMmuIrqWirePolarityLow:
            Str = "Active Low";
            break;
          case RiscVIoMmuIrqWirePolarityHigh:
            Str = "Active High";
            break;
          default:
            Str = "(invalid)";
            break;
        }
        DEBUG ((DEBUG_INFO, "Polarity: %a\n", Str));
      }
    }

    DEBUG ((DEBUG_INFO, "  Num of PcieRcIoMmuInfos: %u\n", Private->NumPcieRcIoMmuInfos));
    BASE_LIST_FOR_EACH (Entry, &Private->PcieRcIoMmuInfoList) {
      PcieRcInfo = LIST_ENTRY_TO_PCIE_RC_IOMMU_INFO (Entry);

      DEBUG ((DEBUG_INFO, "    PcieRcIoMmuInfo[%u]:\n", PcieRcInfo->Id));
      DEBUG ((DEBUG_INFO, "      Segment: %u\n", PcieRcInfo->Segment));
      DEBUG ((DEBUG_INFO, "      AtsSupported: %d\n", PcieRcInfo->AtsSupported));
      DEBUG ((DEBUG_INFO, "      PriSupported: %d\n", PcieRcInfo->PriSupported));

      DEBUG ((DEBUG_INFO, "      NumIdMappingInfos: %u\n", PcieRcInfo->NumIdMappingInfos));
      for (Index = 0; Index < PcieRcInfo->NumIdMappingInfos; Index++) {
        IdMappingInfo = &PcieRcInfo->IdMappingInfos[Index];
        DEBUG ((DEBUG_INFO, "        IdMappingInfo[%u]:\n", Index));
        DEBUG ((DEBUG_INFO, "          DestIoMmu: 0x%p\n", IdMappingInfo->DestIoMmu));
        DEBUG ((DEBUG_INFO, "          SrcIdBase: 0x%x\n", IdMappingInfo->SrcIdBase));
        DEBUG ((DEBUG_INFO, "          NumIds: 0x%x\n", IdMappingInfo->NumIds));
        DEBUG ((DEBUG_INFO, "          DestDevIdBase: 0x%x\n", IdMappingInfo->DestDevIdBase));
        DEBUG ((DEBUG_INFO, "          AtsRequired: %d\n", IdMappingInfo->AtsRequired));
        DEBUG ((DEBUG_INFO, "          PriRequired: %d\n", IdMappingInfo->PriRequired));
      }
    }

    DEBUG ((DEBUG_INFO, "  Num of PlatDevIoMmuInfo: %u\n", Private->NumPlatDevIoMmuInfos));
    BASE_LIST_FOR_EACH (Entry, &Private->PlatDevIoMmuInfoList) {
      PlatDevInfo = LIST_ENTRY_TO_PLAT_DEV_IOMMU_INFO (Entry);

      DEBUG ((DEBUG_INFO, "    PlatDevIoMmuInfo[%u]:\n", PlatDevInfo->Id));
      DEBUG ((DEBUG_INFO, "      AslPath: %a\n", PlatDevInfo->AslPath));
      DEBUG ((DEBUG_INFO, "      NumIdMappingInfos: %u\n", PlatDevInfo->NumIdMappingInfos));
      for (Index = 0; Index < PlatDevInfo->NumIdMappingInfos; Index++) {
        IdMappingInfo = &PlatDevInfo->IdMappingInfos[Index];
        DEBUG ((DEBUG_INFO, "        IdMappingInfo[%u]:\n", Index));
        DEBUG ((DEBUG_INFO, "          DestIoMmu: 0x%p\n", IdMappingInfo->DestIoMmu));
        DEBUG ((DEBUG_INFO, "          SrcIdBase: 0x%x\n", IdMappingInfo->SrcIdBase));
        DEBUG ((DEBUG_INFO, "          NumIds: 0x%x\n", IdMappingInfo->NumIds));
        DEBUG ((DEBUG_INFO, "          DestDevIdBase: 0x%x\n", IdMappingInfo->DestDevIdBase));
        DEBUG ((DEBUG_INFO, "          AtsRequired: %d\n", IdMappingInfo->AtsRequired));
        DEBUG ((DEBUG_INFO, "          PriRequired: %d\n", IdMappingInfo->PriRequired));
      }
    }

  DEBUG_CODE_END ();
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
AcpiRimtDsdtIoMmuLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                            Status;
  ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private;
  CONST VOID                            *Fdt;

  Private = mAcpiRimtDsdtIoMmuWorker.Private;

  InitializeListHead (&Private->RiscVIoMmuInfoList);
  Private->NumRiscVIoMmuInfos = 0;
  InitializeListHead (&Private->PcieRcIoMmuInfoList);
  Private->NumPcieRcIoMmuInfos = 0;
  InitializeListHead (&Private->PlatDevIoMmuInfoList);
  Private->NumPlatDevIoMmuInfos = 0;
  Private->AcpiRimt = NULL;
  Private->AcpiDsdtRootNode = NULL;
  Private->AcpiDsdtFixup    = NULL;

  Status = AcpiWorkerRegisterInstance (&mAcpiRimtDsdtIoMmuWorker);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to register ACPI worker \"%a\"\n",
            __func__, mAcpiRimtDsdtIoMmuWorker.Name));
    goto ErrOut;
  }

  Fdt = AcpiWorkerGetFdtBase ();
  if (Fdt == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get FDT base address\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  Status = FdtGetRiscVIoMmuInfos (Fdt, Private);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get IOMMU information from FDT\n", __func__));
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
AcpiRimtDsdtIoMmuLibDestructor (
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
  FdtReleaseRiscVIoMmuInfos (mAcpiRimtDsdtIoMmuWorker.Private);

  Status = AcpiWorkerDeregisterInstance (mAcpiRimtDsdtIoMmuWorker.Name);
  if (Status != EFI_SUCCESS){
    DEBUG ((DEBUG_ERROR, "%a: Failed to deregister ACPI worker \"%a\"\n",
            __func__, mAcpiRimtDsdtIoMmuWorker.Name));
  }

  return EFI_SUCCESS;
}
