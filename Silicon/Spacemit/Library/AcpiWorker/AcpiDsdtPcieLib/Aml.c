/** @file
  ACPI worker: Fix up PCIe objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/AmlLib/AmlLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/PcdLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiDsdtPcieLib.h"

//
// The numbers of the PCI interrupt pin INTA~INTD in ACPI are 0~3,
// while those in FDT are 1~4.
//
#define PCI_IRQ_PIN_ACPI_TO_FDT(Num)    ((Num) + 1)

typedef struct {
  LIST_ENTRY              Link;

  UINTN                   Id;
  CHAR8                   AmlName[AML_NAME_SEG_SIZE + 1];

  ACPI_WORKER_INTC_INFO   *IrqController;
  UINTN                   IrqNum;
  UINT32                  IrqType;    // FDT_IRQ_TYPE_xxx
} PCI_IRQ_LINK_DEV_HELPER;

#define LIST_ENTRY_TO_PCI_IRQ_LINK_DEV_HELPER(Entry)  \
  BASE_CR (Entry, PCI_IRQ_LINK_DEV_HELPER, Link)

STATIC
PCI_IRQ_LINK_DEV_HELPER *
FindPciIrqLinkDevHelperFromList (
  IN CONST  LIST_ENTRY    *PciIrqLinkDevHelperList,
  IN        INTN          IrqControllerFdtNodeOffset,
  IN        UINTN         IrqNum,
  IN        UINT32        IrqType
  )
{
  LIST_ENTRY                  *Entry;
  PCI_IRQ_LINK_DEV_HELPER     *Helper;

  BASE_LIST_FOR_EACH (Entry, PciIrqLinkDevHelperList) {
    Helper = LIST_ENTRY_TO_PCI_IRQ_LINK_DEV_HELPER (Entry);

    if (Helper->IrqController->FdtNodeOffset == IrqControllerFdtNodeOffset &&
        Helper->IrqNum == IrqNum &&
        Helper->IrqType == IrqType) {
      return Helper;
    }
  }

  return NULL;
}

STATIC
VOID
ReleasePciIrqLinkDevHelpers (
  IN OUT    LIST_ENTRY    *PciIrqLinkDevHelperList
  )
{
  LIST_ENTRY                *Entry;
  LIST_ENTRY                *NextEntry;
  PCI_IRQ_LINK_DEV_HELPER   *Helper;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, PciIrqLinkDevHelperList) {
    Helper = LIST_ENTRY_TO_PCI_IRQ_LINK_DEV_HELPER (Entry);
    RemoveEntryList (Entry);
    FreePool (Helper);
  }
  FreePool (PciIrqLinkDevHelperList);
}

STATIC
EFI_STATUS
GeneratePciIrqLinkDevHelpers (
  IN CONST  LIST_ENTRY    *PcieHostBridgeInfoList,
  OUT       LIST_ENTRY    **PciIrqLinkDevHelperList
  )
{
  EFI_STATUS                    Status;
  LIST_ENTRY                    *HelperList;
  LIST_ENTRY                    *PcieInfoEntry;
  PCIE_HOST_BRIDGE_INFO         *PcieInfo;
  FDT_PCI_INTERRUPT_MAP_INFO    *IrqMapInfo;
  LIST_ENTRY                    *Entry;
  FDT_PCI_INTERRUPT_MAP_ENTRY   *IrqMapEntry;
  PCI_IRQ_LINK_DEV_HELPER       *Helper;
  UINTN                         HelperId;

  HelperList = AllocateZeroPool (sizeof (LIST_ENTRY));
  if (HelperList == NULL) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Failed to allocate memory for PCI interrupt link device helper list\n",
      __func__
      ));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }
  InitializeListHead (HelperList);

  HelperId = 0;
  BASE_LIST_FOR_EACH (PcieInfoEntry, PcieHostBridgeInfoList) {
    PcieInfo = LIST_ENTRY_TO_PCIE_HOST_BRIDGE_INFO (PcieInfoEntry);

    if (PcieInfo->IrqMapInfo == NULL) {
      continue;
    }

    IrqMapInfo = PcieInfo->IrqMapInfo;
    BASE_LIST_FOR_EACH (Entry, &IrqMapInfo->MapEntryList) {
      IrqMapEntry = LIST_ENTRY_TO_FDT_PCI_INTERRUPT_MAP_ENTRY (Entry);

      Helper = FindPciIrqLinkDevHelperFromList (HelperList,
                                                IrqMapEntry->IrqController->NodeOffset,
                                                IrqMapEntry->IrqNum,
                                                IrqMapEntry->IrqType);
      if (Helper != NULL) {
        continue;
      }

      Helper = AllocateZeroPool (sizeof (PCI_IRQ_LINK_DEV_HELPER));
      if (Helper == NULL) {
        DEBUG ((
          DEBUG_ERROR,
          "%a: PciIrqLinkDevHelper %u: Failed to allocate memory for PCI_IRQ_LINK_DEV_HELPER\n",
          HelperId,
          __func__
          ));
        Status = EFI_OUT_OF_RESOURCES;
        goto ReleaseHelperList;
      }
      InsertTailList (HelperList, &Helper->Link);

      Helper->Id = HelperId;

      Status = AcpiWorkerConstructAmlName (
                  ACPI_WORKER_AML_PCI_IRQ_LINK_DEV_NAME_BASE,
                  AsciiStrLen (ACPI_WORKER_AML_PCI_IRQ_LINK_DEV_NAME_BASE),
                  HelperId,
                  Helper->AmlName
                  );
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR,
                "%a: PciIrqLinkDevHelper %u: Failed to construct AML name\n",
                __func__,
                HelperId));
        goto ReleaseHelperList;
      }

      Helper->IrqController = AcpiWorkerFindIntcInfoByFdtNodeOffset (
                                IrqMapEntry->IrqController->NodeOffset
                                );
      if (Helper->IrqController == NULL) {
        DEBUG ((
          DEBUG_ERROR,
          "%a: The interrupt controller in FDT PCI interrupt-map is not registered to ACPI worker\n",
          __func__
          ));
        Status = EFI_UNSUPPORTED;
        goto ReleaseHelperList;
      }
      Helper->IrqNum = IrqMapEntry->IrqNum;
      Helper->IrqType = IrqMapEntry->IrqType;

      HelperId++;
    }
  }

  if (IsListEmpty (HelperList)) {
    *PciIrqLinkDevHelperList = NULL;
    FreePool (HelperList);
    return EFI_SUCCESS;
  }

  *PciIrqLinkDevHelperList = HelperList;

  return EFI_SUCCESS;

ReleaseHelperList:
  ReleasePciIrqLinkDevHelpers (HelperList);
ErrOut:
  return Status;
}

STATIC
VOID
PrintPciIrqLinkDevHelpers (
  IN CONST  LIST_ENTRY    *HelperList
  )
{
  DEBUG_CODE_BEGIN ();
    LIST_ENTRY                *Entry;
    PCI_IRQ_LINK_DEV_HELPER   *Helper;

    DEBUG ((DEBUG_INFO, "ACPI worker [AcpiDsdtPcie] PCI Interrupt Link Device helpers:\n"));

    BASE_LIST_FOR_EACH (Entry, HelperList) {
      Helper = LIST_ENTRY_TO_PCI_IRQ_LINK_DEV_HELPER (Entry);

      DEBUG ((DEBUG_INFO,
              "  [%u] %a: IrqController: %a, IrqNum: %u, IrqType: 0x%x\n",
              Helper->Id,
              Helper->AmlName,
              Helper->IrqController->AslPath,
              Helper->IrqNum,
              Helper->IrqType));
    }
  DEBUG_CODE_END();
}

STATIC
EFI_STATUS
AmlPciIrqLinkDevicesCreate (
  IN        AML_ROOT_NODE_HANDLE    RootNode,
  IN CONST  LIST_ENTRY              *PciIrqLinkDevHelperList
  )
{
  EFI_STATUS                  Status;
  LIST_ENTRY                  *Entry;
  PCI_IRQ_LINK_DEV_HELPER     *Helper;
  AML_OBJECT_NODE_HANDLE      ScopeNode;
  AML_OBJECT_NODE_HANDLE      DevNode;
  AML_OBJECT_NODE_HANDLE      DepNode;
  AML_OBJECT_NODE_HANDLE      PrsNode;
  UINT32                      Gsi;
  BOOLEAN                     IsEdgeTriggered;
  BOOLEAN                     IsActiveLow;

  // ASL: Scope (\_SB) {}
  Status = AmlCodeGenScope ("\\_SB", RootNode, &ScopeNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to generate \"Scope (\\_SB)\" in DSDT\n", __func__));
    return Status;
  }

  BASE_LIST_FOR_EACH (Entry, PciIrqLinkDevHelperList) {
    Helper = LIST_ENTRY_TO_PCI_IRQ_LINK_DEV_HELPER (Entry);

    // ASL: Device (xxxx) {}
    Status = AmlCodeGenDevice (Helper->AmlName, ScopeNode, &DevNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate Device\n", __func__, Helper->AmlName));
      return Status;
    }

    // ASL: Name (_HID, x)
    Status = AmlCodeGenNameString ("_HID", "PNP0C0F", DevNode, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _HID\n", __func__, Helper->AmlName));
      return Status;
    }

    // ASL: Name (_UID, x)
    Status = AmlCodeGenNameInteger ("_UID", Helper->Id, DevNode, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _UID\n", __func__, Helper->AmlName));
      return Status;
    }

    // ASL: Name (_DEP, Package () {})
    Status = AmlCodeGenNamePackage ("_DEP", DevNode, &DepNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _DEP\n", __func__, Helper->AmlName));
      return Status;
    }
    // Add the object reference to interrupt controller to _DEP.
    Status = AmlAddNameStringToNamedPackage (Helper->IrqController->AslPath, DepNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to add element to _DEP\n",
              __func__, Helper->AmlName));
      return Status;
    }

    // ASL: Name (_PRS, ResourceTemplate () {})
    Status = AmlCodeGenNameResourceTemplate ("_PRS", DevNode, &PrsNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _PRS\n", __func__, Helper->AmlName));
      return Status;
    }

    Gsi = Helper->IrqController->GsiBase + Helper->IrqNum;
    switch (Helper->IrqType) {
      case FDT_IRQ_TYPE_EDGE_RISING:
        IsEdgeTriggered = TRUE;
        IsActiveLow = FALSE;
        break;
      case FDT_IRQ_TYPE_EDGE_FALLING:
        IsEdgeTriggered = TRUE;
        IsActiveLow = TRUE;
        break;
      case FDT_IRQ_TYPE_LEVEL_HIGH:
        IsEdgeTriggered = FALSE;
        IsActiveLow = FALSE;
        break;
      case FDT_IRQ_TYPE_LEVEL_LOW:
        IsEdgeTriggered = FALSE;
        IsActiveLow = TRUE;
        break;
      default:
        DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Not supported interrupt type (%d)\n",
                __func__, Helper->AmlName, Helper->IrqType));
        return EFI_UNSUPPORTED;
    }

    // ASL in _PRS: Interrupt (...)
    Status = AmlCodeGenRdInterrupt (
                TRUE,               // ResourceConsumer
                IsEdgeTriggered,    // EdgeTriggered
                IsActiveLow,        // ActiveLow
                FALSE,              // Shared
                &Gsi,               // IrqList
                1,                  // IrqCount
                PrsNode,
                NULL
                );
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to append Interrupt to _PRS\n",
              __func__, Helper->AmlName));
      return Status;
    }

    // ASL: Method (_CRS, 0) { Return (_PRS) }
    Status = AmlCodeGenMethodRetNameString ("_CRS", "_PRS", 0, FALSE, 0, DevNode, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _CRS\n", __func__, Helper->AmlName));
      return Status;
    }

    // ASL: Method (_SRS, 1) {}
    Status = AmlCodeGenMethodRetNameString ("_SRS", NULL, 1, FALSE, 0, DevNode, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _SRS\n", __func__, Helper->AmlName));
      return Status;
    }
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
AmlPcieHostBridgeDeviceCrsAppendRangesInfos (
  IN CONST  CHAR8                             *AslPath,
  IN        AML_OBJECT_NODE_HANDLE            CrsNode,
  IN CONST  FDT_PCI_BUS_BRIDGE_RANGES_INFO    *RangesInfos,
  IN        UINTN                             NumRangesInfos
  )
{
  EFI_STATUS                              Status;
  UINTN                                   Index;
  CONST FDT_PCI_BUS_BRIDGE_RANGES_INFO    *Info;

  for (Index = 0; Index < NumRangesInfos; Index++) {
    Info = &RangesInfos[Index];

    if (FDT_PCI_ADDR_FLAGS_SPACE_TYPE_IS_IO (Info->Flags)) {
      Status = AmlCodeGenRdQWordIo (
                  FALSE,                                // IsResourceConsumer
                  TRUE,                                 // IsMinFixed
                  TRUE,                                 // IsMaxFixed
                  TRUE,                                 // IsPosDecode
                  3,                                    // IsaRanges
                  0,                                    // AddressGranularity
                  Info->ChildAddr,                      // AddressMinimum
                  Info->ChildAddr + Info->Size - 1,     // AddressMaximum
                  Info->ParentAddr - Info->ChildAddr,   // AddressTranslation
                  Info->Size,                           // RangeLength
                  0,                                    // ResourceSourceIndex
                  NULL,                                 // ResourceSource
                  TRUE,                                 // IsDenseTranslation
                  TRUE,                                 // IsTypeStatic
                  CrsNode,
                  NULL
                  );
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR, "%a: AML %a: Failed to append QWordIO to _CRS\n", __func__, AslPath));
        return Status;
      }
    } else if (FDT_PCI_ADDR_FLAGS_SPACE_TYPE_IS_MEM32 (Info->Flags) ||
               FDT_PCI_ADDR_FLAGS_SPACE_TYPE_IS_MEM64 (Info->Flags)) {
      Status = AmlCodeGenRdQWordMemory (
                  FALSE,                                                  // IsResourceConsumer
                  TRUE,                                                   // IsPosDecode
                  TRUE,                                                   // IsMinFixed
                  TRUE,                                                   // IsMaxFixed
                  FDT_PCI_ADDR_FLAGS_IS_PREFETCHABLE (Info->Flags) ?
                    AmlMemoryCacheablePrefetch : AmlMemoryNonCacheable,   // Cacheable
                  TRUE,                                                   // IsReadWrite
                  0,                                                      // AddressGranularity
                  Info->ChildAddr,                                        // AddressMinimum
                  Info->ChildAddr + Info->Size - 1,                       // AddressMaximum
                  Info->ParentAddr - Info->ChildAddr,                     // AddressTranslation
                  Info->Size,                                             // RangeLength
                  0,                                                      // ResourceSourceIndex
                  NULL,                                                   // ResourceSource
                  AmlAddressRangeMemory,                                  // MemoryRangeType
                  TRUE,                                                   // IsTypeStatic
                  CrsNode,
                  NULL
                  );
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR, "%a: AML %a: Failed to append QWordMemory to _CRS\n", __func__, AslPath));
        return Status;
      }
    }
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
AmlPcieHostBridgeDevicePrtAppendEntries (
  IN CONST  CHAR8                         *AslPath,
  IN        AML_OBJECT_NODE_HANDLE        PrtNode,
  IN CONST  FDT_PCI_INTERRUPT_MAP_INFO    *IrqMapInfo,
  IN CONST  LIST_ENTRY                    *LinkDevHelperList
  )
{
  EFI_STATUS                    Status;
  UINT32                        DevNum;
  UINT32                        IrqPin;
  LIST_ENTRY                    *Entry;
  FDT_PCI_INTERRUPT_MAP_ENTRY   *IrqMapEntry;
  PCI_IRQ_LINK_DEV_HELPER       *LinkDevHelper;
  UINT32                        PrtAddr;

  for (DevNum = 0; DevNum <= 31; DevNum++) {
    for (IrqPin = 0; IrqPin <= 3; IrqPin++) {
      BASE_LIST_FOR_EACH (Entry, &IrqMapInfo->MapEntryList) {
        IrqMapEntry = LIST_ENTRY_TO_FDT_PCI_INTERRUPT_MAP_ENTRY (Entry);

        if (((DevNum & IrqMapInfo->Mask.DevMask) == IrqMapEntry->DevNum) &&
            ((PCI_IRQ_PIN_ACPI_TO_FDT (IrqPin) & IrqMapInfo->Mask.IrqMask) == IrqMapEntry->PciIrqPin)) {
          LinkDevHelper = FindPciIrqLinkDevHelperFromList (LinkDevHelperList,
                                                           IrqMapEntry->IrqController->NodeOffset,
                                                           IrqMapEntry->IrqNum,
                                                           IrqMapEntry->IrqType);
          if (LinkDevHelper == NULL) {
            DEBUG ((
              DEBUG_ERROR,
              "%a: AML: %a: Failed to find Link Device for PCI interrupt pin %u of Dev %u\n",
              __func__,
              AslPath,
              IrqPin,
              DevNum
              ));
            return EFI_NOT_FOUND;
          }

          PrtAddr = ((DevNum & 0x1f) << 16) | 0xffff;

          Status = AmlAddPrtEntry (PrtAddr, IrqPin, LinkDevHelper->AmlName, 0, PrtNode);
          if (Status != EFI_SUCCESS) {
            DEBUG ((
              DEBUG_ERROR,
              "%a: AML: %a: Failed to add _PRT entry for PCI interrupt pin %u of Dev %u\n",
              __func__,
              AslPath,
              IrqPin,
              DevNum
              ));
            return Status;
          }
        }
      } // BASE_LIST_FOR_EACH (MapEntryList)
    } // for (IrqPin)
  } // for (DevNum)

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
AmlPcieHostBridgeDeviceAddEcamDevice (
  IN CONST  CHAR8                     *AslPath,
  IN        AML_OBJECT_NODE_HANDLE    PcieDevNode,
  IN        UINT64                    EcamBase,
  IN        UINT64                    EcamSize
  )
{
  EFI_STATUS                Status;
  AML_OBJECT_NODE_HANDLE    EcamDevNode;
  AML_OBJECT_NODE_HANDLE    CrsNode;

  // ASL: Device (ECAM) {}
  Status = AmlCodeGenDevice ("ECAM", PcieDevNode, &EcamDevNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate ECAM Device\n", __func__, AslPath));
    return Status;
  }

  // ASL in ECAM Device:
  //  Name (_HID, "PNP0C02")
  Status = AmlCodeGenNameString ("_HID", "PNP0C02", EcamDevNode, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a.ECAM: Failed to generate _HID\n", __func__, AslPath));
    return Status;
  }

  // ASL in ECAM Device:
  //  Name (_CRS, ResourceTemplate () {})
  Status = AmlCodeGenNameResourceTemplate ("_CRS", EcamDevNode, &CrsNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a.ECAM: Failed to generate _CRS\n", __func__, AslPath));
    return Status;
  }

  // ASL in _CRS: QwordMemory (...)
  Status = AmlCodeGenRdQWordMemory (
              FALSE,                      // IsResourceConsumer
              TRUE,                       // IsPosDecode
              TRUE,                       // IsMinFixed
              TRUE,                       // IsMaxFixed
              AmlMemoryNonCacheable,      // Cacheable
              TRUE,                       // IsReadWrite
              0,                          // AddressGranularity
              EcamBase,                   // AddressMinimum
              EcamBase + EcamSize - 1,    // AddressMaximum
              0x0,                        // AddressTranslation
              EcamSize,                   // RangeLength
              0,                          // ResourceSourceIndex
              NULL,                       // ResourceSource
              AmlAddressRangeMemory,      // MemoryRangeType
              TRUE,                       // IsTypeStatic
              CrsNode,
              NULL
              );
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML %a.ECAM: Failed to append QWordMemory to _CRS\n",
            __func__, AslPath));
    return Status;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
AmlPcieHostBridgeDeviceFixup (
  IN        AML_ROOT_NODE_HANDLE      RootNode,
  IN CONST  PCIE_HOST_BRIDGE_INFO     *PcieInfo,
  IN CONST  LIST_ENTRY                *LinkDevHelperList,
  IN CONST  AML_OBJECT_NODE_HANDLE    *PciTplNodes,
  IN        UINTN                     NumPciTplNodes
  )
{
  EFI_STATUS                Status;
  CHAR8                     DevName[AML_NAME_SEG_SIZE + 1];
  CHAR8                     AslPath[5 + AML_NAME_SEG_SIZE + 1] = "\\_SB.";
  AML_OBJECT_NODE_HANDLE    ScopeNode;
  AML_OBJECT_NODE_HANDLE    DevNode;
  AML_OBJECT_NODE_HANDLE    ObjNode;
  AML_OBJECT_NODE_HANDLE    CrsNode;
  AML_OBJECT_NODE_HANDLE    DmarNode;
  AML_OBJECT_NODE_HANDLE    PrtNode;

  // Use segment number as the suffix number in the Device object name.
  Status = AcpiWorkerConstructAmlName (
              ACPI_WORKER_AML_PCI_HOST_BRIDGE_DEV_NAME_BASE,
              AsciiStrLen (ACPI_WORKER_AML_PCI_HOST_BRIDGE_DEV_NAME_BASE),
              PcieInfo->Segment,
              DevName
              );
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: PCIe Segment %u: Failed to construct AML name\n",
            __func__, PcieInfo->Segment));
    return Status;
  }
  CopyMem (&AslPath[5], DevName, AML_NAME_SEG_SIZE);
  AslPath[5 + AML_NAME_SEG_SIZE] = '\0';

  ScopeNode = NULL;
  // Check whether the PCIe Host Bridge Device object already exists.
  Status = AmlFindNode (RootNode, AslPath, &DevNode);
  // If it doesn't exist, genenrate a new one
  if (Status != EFI_SUCCESS) {
    // ASL: Scope (\_SB) {}
    Status = AmlCodeGenScope ("\\_SB", RootNode, &ScopeNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to generate \"Scope (\\_SB)\" in DSDT\n", __func__));
      return Status;
    }
    // ASL: Device (xxxx) {}
    Status = AmlCodeGenDevice (DevName, ScopeNode, &DevNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate Device\n", __func__, AslPath));
      return Status;
    }
  }

  //
  // For convenience, if the PCIe Host Bridge Device object already exists
  // before fixup, we assume that it has only _HID and _UID among the essential
  // objects.
  // For _HID and _UID, we will try to find them first, and then if found,
  // update their values, or if not found, generate them.
  // For other essential objects such as _CID, _SEG, _CRS and so on, we will
  // generate them directly.
  //

  // Find ASL: Name (_HID, x)
  Status = AmlFindNode (DevNode, "_HID", &ObjNode);
  if (Status == EFI_SUCCESS) {
    // If found, update it
    Status = AmlNameOpUpdateString (ObjNode, "PNP0A08");
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to update _HID\n", __func__, AslPath));
      return Status;
    }
  } else {
    // If not found, generate it
    Status = AmlCodeGenNameString ("_HID", "PNP0A08", DevNode, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _HID\n", __func__, AslPath));
      return Status;
    }
  }

  // Find ASL: Name (_UID, x)
  Status = AmlFindNode (DevNode, "_UID", &ObjNode);
  if (Status == EFI_SUCCESS) {
    // If found, update it
    Status = AmlNameOpUpdateInteger (ObjNode, PcieInfo->Segment);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to update _UID\n", __func__, AslPath));
      return Status;
    }
  } else {
    // If not found, generate it
    Status = AmlCodeGenNameInteger ("_UID", PcieInfo->Segment, DevNode, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _UID\n", __func__, AslPath));
      return Status;
    }
  }

  // ASL: Name (_CID, x)
  Status = AmlCodeGenNameString ("_CID", "PNP0A03", DevNode, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _CID\n", __func__, AslPath));
    return Status;
  }

  // ASL: Name (_SEG, x)
  Status = AmlCodeGenNameInteger ("_SEG", PcieInfo->Segment, DevNode, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _SEG\n", __func__, AslPath));
    return Status;
  }

  // ASL: Name (_PXM, x)
  if (PcieInfo->HasNumaNodeId) {
    Status = AmlCodeGenNameInteger ("_PXM", PcieInfo->NumaNodeId, DevNode, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _PXM\n", __func__, AslPath));
      return Status;
    }
  }

  // ASL: Name (_BBN, x)
  Status = AmlCodeGenNameInteger ("_BBN", PcieInfo->BusBase, DevNode, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _BBN\n", __func__, AslPath));
    return Status;
  }

  // ASL: Name (_CCA, x)
  Status = AmlCodeGenNameInteger ("_CCA", PcieInfo->IsCacheCoherent ? 1 : 0, DevNode, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _CCA\n", __func__, AslPath));
    return Status;
  }

  //
  // If this PCIe host bridge should be disabled, we should add _STA method with
  // the value 0x0 returned, which means that the device is absent.
  //
  if (!PcieInfo->IsEnabled) {
    // ASL:
    //  Method (_STA, 0, Serialized) {
    //    Return (0x0)
    //  }
    Status = AmlCodeGenMethodRetInteger ("_STA", 0x0, 0, TRUE, 0, DevNode, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _STA\n", __func__, AslPath));
      return Status;
    }

    DEBUG ((
      DEBUG_INFO,
      "%a: AML: %a: disabled bridge, generated namespace only with _STA=0\n",
      __func__,
      AslPath
      ));
  }

  // ASL: Name (_CRS, ResourceTemplate () {})
  Status = AmlCodeGenNameResourceTemplate ("_CRS", DevNode, &CrsNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _CRS\n", __func__, AslPath));
    return Status;
  }

  // ASL in _CRS: WordBusNumber (...)
  Status = AmlCodeGenRdWordBusNumber (
              FALSE,                                        // IsResourceConsumer
              TRUE,                                         // IsMinFixed
              TRUE,                                         // IsMaxFixed
              TRUE,                                         // IsPosDecode
              0,                                            // AddressGranularity
              PcieInfo->BusBase,                            // AddressMinimum
              PcieInfo->BusLimit,                           // AddressMaximum
              0x0,                                          // AddressTranslation
              PcieInfo->BusLimit - PcieInfo->BusBase + 1,   // RangeLength
              0,                                            // ResourceSourceIndex
              NULL,                                         // ResourceSource
              CrsNode,
              NULL
              );
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML %a: Failed to append WordBusNumber to _CRS\n", __func__, AslPath));
    return Status;
  }

  // Append IO and memory resource in RangesInfos to _CRS.
  Status = AmlPcieHostBridgeDeviceCrsAppendRangesInfos (AslPath,
                                                        CrsNode,
                                                        PcieInfo->RangesInfos,
                                                        PcieInfo->NumRangesInfos);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML %a: Failed to append RangesInfos to _CRS\n", __func__, AslPath));
    return Status;
  }

  if (PcieInfo->DmaRangesInfos != NULL) {
    // ASL: Name (DMAR, ResourceTemplate () {})
    Status = AmlCodeGenNameResourceTemplate ("DMAR", DevNode, &DmarNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _CRS\n", __func__, AslPath));
      return Status;
    }

    // Append resource in DmaRangesInfos to DMAR.
    Status = AmlPcieHostBridgeDeviceCrsAppendRangesInfos (AslPath,
                                                          DmarNode,
                                                          PcieInfo->DmaRangesInfos,
                                                          PcieInfo->NumDmaRangesInfos);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML %a: Failed to append DmaRangesInfos to DMAR\n",
              __func__, AslPath));
      return Status;
    }

    // ASL:
    //  Method (_DMA, 0, Serialized, 0) {
    //    Return (DMAR)
    //  }
    Status = AmlCodeGenMethodRetNameString ("_DMA", "DMAR", 0, TRUE, 0, DevNode, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML %a: Failed to generate _DMA\n", __func__, AslPath));
      return Status;
    }
  }

  if (PcieInfo->IrqMapInfo != NULL && LinkDevHelperList != NULL) {
    // ASL: Name (_PRT, Package () {})
    Status = AmlCodeGenNamePackage ("_PRT", DevNode, &PrtNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML %a: Failed to generate _PRT\n", __func__, AslPath));
      return Status;
    }
    Status = AmlPcieHostBridgeDevicePrtAppendEntries (AslPath,
                                                      PrtNode,
                                                      PcieInfo->IrqMapInfo,
                                                      LinkDevHelperList);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML %a: Failed to append _PRT entries\n", __func__, AslPath));
      return Status;
    }
  }

  // Add ECAM Device object to reserve the ECAM region.
  Status = AmlPcieHostBridgeDeviceAddEcamDevice (AslPath,
                                                 DevNode,
                                                 PcieInfo->ConfigBase,
                                                 PcieInfo->ConfigSize);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML %a: Failed to add ECAM Device object\n", __func__, AslPath));
    return Status;
  }

  // Add the template objects to the PCIe Host Bridge Device.
  Status = AcpiWorkerAmlAddTemplateObjectsToNode (DevNode,
                                                  PciTplNodes,
                                                  NumPciTplNodes);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML %a: Failed to add template objects\n", __func__, AslPath));
    return Status;
  }

  //
  // Update value of DSM5 according to PcdAcpiPciPreserveBootConfig, to tell OS
  // whether it needs to preserve PCI boot configurations.
  //
  // This mechanism makes sense only if the _DSM function 5 in the PCIe Host
  // Bridge Device object is written similarly as follows:
  //
  //    Name (DSM5, 0)
  //    Method (_DSM, 4, Serialized) {
  //      If ((Arg0 == ToUUID ("E5C937D0-3553-4D7A-9117-EA4D19C3434D"))) {
  //        Switch (ToInteger (Arg2)) {
  //            Case (5) {
  //              Return (DSM5)
  //            }
  //        }
  //      }
  //    }
  //
  Status = AmlFindNode (DevNode, "DSM5", &ObjNode);
  if (Status == EFI_SUCCESS) {
    Status = AmlNameOpUpdateInteger (ObjNode, PcdGetBool (PcdAcpiPciPreserveBootConfig) ? 0 : 1);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML %a: Failed to update DSM5\n", __func__, AslPath));
      return Status;
    }
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
AmlDsdtPcieFixup (
  IN CONST  ACPI_DSDT_PCIE_WORKER_PRIVATE   *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER     **DsdtFixup
  )
{
  EFI_STATUS                          Status;
  AML_ROOT_NODE_HANDLE                RootNode;
  ACPI_WORKER_PCD_TEMPLATE_OBJECTS    *PcdTplObjs;
  AML_OBJECT_NODE_HANDLE              *PciTplNodes;
  UINTN                               NumPciTplNodes;
  LIST_ENTRY                          *LinkDevHelperList;
  LIST_ENTRY                          *Entry;
  PCIE_HOST_BRIDGE_INFO               *PcieInfo;

  RootNode = (AML_ROOT_NODE_HANDLE) Private->AcpiDsdtRootNode;
  if (RootNode == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Find AML template objects for PCI.
  PciTplNodes = NULL;
  PcdTplObjs = (ACPI_WORKER_PCD_TEMPLATE_OBJECTS *) PcdGetPtr (PcdAcpiWorkerTemplateObjectsPci);
  if (PcdTplObjs == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get PcdAcpiWorkerTemplateObjectsPci\n", __func__));
    Status = EFI_NOT_FOUND;
    goto Out;
  }
  Status = AcpiWorkerAmlGetTemplateObjectNodes (RootNode,
                                                ACPI_WORKER_AML_PCI_TPL_NAMESPACE_PATH,
                                                PcdTplObjs,
                                                &PciTplNodes,
                                                &NumPciTplNodes);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to find AML template objects for PCI\n", __func__));
    goto Out;
  }

  // Generate helpers for further generation of AML PCI Interrupt Link Device objects.
  Status = GeneratePciIrqLinkDevHelpers (&Private->PcieHostBridgeInfoList, &LinkDevHelperList);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to generate PCI Interrupt Link Device helpers\n", __func__));
    goto FreePciTplNodes;
  }

  if (LinkDevHelperList != NULL) {
    PrintPciIrqLinkDevHelpers (LinkDevHelperList);

    // Create AML PCI Interrupt Link Device objects.
    Status = AmlPciIrqLinkDevicesCreate (RootNode, LinkDevHelperList);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to create PCI Interrupt Link AML Devices\n", __func__));
      goto ReleaseLinkDevHelpers;
    }
  }

  BASE_LIST_FOR_EACH (Entry, &Private->PcieHostBridgeInfoList) {
    PcieInfo = LIST_ENTRY_TO_PCIE_HOST_BRIDGE_INFO (Entry);

    // Create AML PCIe Host Bridge Device object.
    Status = AmlPcieHostBridgeDeviceFixup (RootNode,
                                           PcieInfo,
                                           LinkDevHelperList,
                                           PciTplNodes,
                                           NumPciTplNodes);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: PCIe Segment %u: Failed to fixup AML Device\n",
              __func__, PcieInfo->Segment));
      goto ReleaseLinkDevHelpers;
    }
  }

  // Now the AML PCI template namespace in DSDT is useless, we can remove it.
  Status = AcpiWorkerAmlRemoveTemplateNamespaceNode (RootNode, ACPI_WORKER_AML_PCI_TPL_NAMESPACE_PATH);
  if (Status != EFI_SUCCESS) {
    // Just print an error message without returning errors.
    DEBUG ((DEBUG_ERROR, "%a: Failed to remove AML CPU template namespace in DSDT\n", __func__));
  }

  Status = AmlSerializeDefinitionBlock (RootNode, DsdtFixup);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to serialize DSDT\n", __func__));
    goto FreePciTplNodes;
  }

  Status = EFI_SUCCESS;

ReleaseLinkDevHelpers:
  if (LinkDevHelperList != NULL) {
    ReleasePciIrqLinkDevHelpers (LinkDevHelperList);
  }
FreePciTplNodes:
  if (PciTplNodes != NULL) {
    FreePool (PciTplNodes);
  }
Out:
  return Status;
}
