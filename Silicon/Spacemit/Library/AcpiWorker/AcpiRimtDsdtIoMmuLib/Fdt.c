/** @file
  ACPI worker: generate RIMT and fix up RISC-V IOMMU objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtHelperLib.h>
#include <Library/FdtLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiRimtDsdtIoMmuLib.h"

#define FDT_PATH_BUF_SIZE     128

STATIC
EFI_STATUS
FdtGetRiscVIoMmuDevPlatformInfo (
  IN CONST  VOID                *Fdt,
  IN        INT32               NodeOffset,
  IN OUT    RISCV_IOMMU_INFO    *IoMmuInfo
  )
{
  EFI_STATUS    Status;
  UINT64        Addr;

  Status = FdtGetNodeAddrSize (Fdt, NodeOffset, 0, &Addr, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get address of IOMMU in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    return Status;
  }

  IoMmuInfo->Addr = Addr;
  IoMmuInfo->Size = SIZE_4KB;   // IOMMU registers are always located within a 4KB region.

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
FdtGetRiscVIoMmuDevPcieInfo (
  IN CONST  VOID                *Fdt,
  IN        INT32               NodeOffset,
  IN OUT    RISCV_IOMMU_INFO    *IoMmuInfo
  )
{
  CONST UINT32      *Prop;
  INT32             Len;
  UINT32            Flags;
  INT32             ParentOffset;

  Prop = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "reg", &Len);
  if (Prop == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: \"reg\" not found in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    return EFI_NOT_FOUND;
  }
  Flags = Fdt32ToCpu (*Prop);

  IoMmuInfo->PcieBdf = FDT_PCI_ADDR_FLAGS_GET (BDF, Flags);

  ParentOffset = FdtParentOffset (Fdt, NodeOffset);
  if (ParentOffset < 0) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get parent node of FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    return EFI_UNSUPPORTED;
  }

  Prop = (CONST UINT32 *) FdtGetProp (Fdt, ParentOffset, "linux,pci-domain", &Len);
  if (Prop == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: \"linux,pci-domain\" not found in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, ParentOffset, NULL)));
    return EFI_NOT_FOUND;
  }

  IoMmuInfo->PcieSegment = Fdt32ToCpu (*Prop);

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
FdtGetRiscVIoMmuIrqWireInfos (
  IN CONST  VOID                          *Fdt,
  IN        INT32                         NodeOffset,
  OUT       ACPI_WORKER_INTC_INFO         **WiredIntc,
  OUT       RISCV_IOMMU_IRQ_WIRE_INFO     **IrqWireInfos,
  OUT       UINTN                         *NumIrqWireInfos
  )
{
  EFI_STATUS                    Status;
  CONST UINT32                  *IrqProp;
  INT32                         IrqPropLen;
  CONST UINT32                  *Val;
  INT32                         Len;
  UINT32                        Phandle;
  INT32                         IntcOffset;
  ACPI_WORKER_INTC_INFO         *IntcInfo;
  INTN                          IrqCells;
  UINTN                         NumIrqInfos;
  RISCV_IOMMU_IRQ_WIRE_INFO     *IrqInfos;
  UINTN                         Index;
  UINT32                        IrqNum;
  UINT32                        IrqLevelSenseInfo;

  IrqProp = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "interrupts", &IrqPropLen);
  if (IrqProp == NULL || IrqPropLen <= 0) {
    *IrqWireInfos = NULL;
    *NumIrqWireInfos = 0;
    return EFI_SUCCESS;
  }

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "interrupt-parent", &Len);
  if (Val == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: \"interrupt-parent\" not found in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_NOT_FOUND;
    goto ErrOut;
  }
  Phandle = Fdt32ToCpu (*Val);

  IntcOffset = FdtNodeOffsetByPhandle (Fdt, Phandle);
  if (IntcOffset < 0) {
    DEBUG ((DEBUG_ERROR, "%a: Invalid phandle in \"interrupt-parent\" of FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  IntcInfo = AcpiWorkerFindIntcInfoByFdtNodeOffset (IntcOffset);
  if (IntcInfo == NULL) {
    DEBUG ((DEBUG_ERROR,
            "%a: Failed to find information of the destination interrupt controller\n",
            __func__));
    goto ErrOut;
  }

  IrqCells = FdtInterruptCells (Fdt, IntcOffset);
  if (IrqCells != 2) {
    DEBUG ((DEBUG_ERROR, "%a: Not support interrupt controller that #interrupt-cells != 2\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  NumIrqInfos = IrqPropLen / (sizeof (UINT32) * IrqCells);
  if (NumIrqInfos <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: Invalid length of \"interrupts\" in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  IrqInfos = AllocateZeroPool (sizeof (RISCV_IOMMU_IRQ_WIRE_INFO) * NumIrqInfos);
  if (IrqInfos == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_IOMMU_IRQ_WIRE_INFOs\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  for (Index = 0; Index < NumIrqInfos; Index++) {
    IrqNum = Fdt32ToCpu (*IrqProp);
    IrqLevelSenseInfo = Fdt32ToCpu (*(IrqProp + 1));

    IrqInfos[Index].IrqNum = IrqNum;

    switch (IrqLevelSenseInfo) {
      case FDT_IRQ_TYPE_EDGE_RISING:
        IrqInfos[Index].TriggerMode = RiscVIoMmuIrqWireTriggerEdge;
        IrqInfos[Index].Polarity = RiscVIoMmuIrqWirePolarityHigh;
        break;
      case FDT_IRQ_TYPE_EDGE_FALLING:
        IrqInfos[Index].TriggerMode = RiscVIoMmuIrqWireTriggerEdge;
        IrqInfos[Index].Polarity = RiscVIoMmuIrqWirePolarityLow;
        break;
      case FDT_IRQ_TYPE_LEVEL_HIGH:
        IrqInfos[Index].TriggerMode = RiscVIoMmuIrqWireTriggerLevel;
        IrqInfos[Index].Polarity = RiscVIoMmuIrqWirePolarityHigh;
        break;
      case FDT_IRQ_TYPE_LEVEL_LOW:
        IrqInfos[Index].TriggerMode = RiscVIoMmuIrqWireTriggerLevel;
        IrqInfos[Index].Polarity = RiscVIoMmuIrqWirePolarityLow;
        break;
      default:
        DEBUG ((DEBUG_ERROR, "%a: Unsupported level/sense (%u) of interrupt %u\n",
                __func__, IrqLevelSenseInfo, IrqNum));
        Status = EFI_UNSUPPORTED;
        goto FreeIrqInfos;
    }

    IrqProp += IrqCells;
  }

  *WiredIntc = IntcInfo;
  *IrqWireInfos = IrqInfos;
  *NumIrqWireInfos = NumIrqInfos;

  return EFI_SUCCESS;

FreeIrqInfos:
  FreePool (IrqInfos);
ErrOut:
  return Status;
}

STATIC
EFI_STATUS
FdtGetRiscVIoMmuDevInfo (
  IN CONST  VOID                    *Fdt,
  IN        INT32                   NodeOffset,
  IN        UINTN                   IoMmuId,
  IN        RISCV_IOMMU_DEV_TYPE    DevType,
  OUT       RISCV_IOMMU_INFO        **IoMmuInfo
  )
{
  EFI_STATUS                    Status;
  RISCV_IOMMU_INFO              *Info;
  CONST UINT32                  *Val;
  INT32                         Len;
  ACPI_WORKER_INTC_INFO         *WiredIntc;
  RISCV_IOMMU_IRQ_WIRE_INFO     *IrqWireInfos;
  UINTN                         NumIrqWireInfos;

  Info = AllocateZeroPool (sizeof (RISCV_IOMMU_INFO));
  if (Info == NULL) {
    DEBUG ((DEBUG_ERROR,
            "%a: IOMMU %u: Failed to allocate memory for RISCV_IOMMU_INFO\n",
            __func__,
            IoMmuId));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  Info->Id = IoMmuId;
  Info->FdtNodeOffset = NodeOffset;
  Info->DevType = DevType;

  switch (DevType) {
    case RiscVIoMmuDevTypePlatform:
      Status = FdtGetRiscVIoMmuDevPlatformInfo (Fdt, NodeOffset, Info);
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR,
                "%a: IOMMU %u: Failed to get platform dev type info\n",
                __func__,
                IoMmuId));
        goto FreeIoMmuInfo;
      }
      break;
    case RiscVIoMmuDevTypePcie:
      Status = FdtGetRiscVIoMmuDevPcieInfo (Fdt, NodeOffset, Info);
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR,
                "%a: IOMMU %u: Failed to get PCIe dev type info\n",
                __func__,
                IoMmuId));
        goto FreeIoMmuInfo;
      }
      break;
    default:
      DEBUG ((DEBUG_ERROR, "%a: IOMMU %u: Invalid device type\n", __func__, IoMmuId));
      Status = EFI_INVALID_PARAMETER;
      goto FreeIoMmuInfo;
  }

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "numa-node-id", &Len);
  if (Val != NULL && Len > 0) {
    Info->NumaInfo = AllocateZeroPool (sizeof (RISCV_IOMMU_NUMA_INFO));
    if (Info->NumaInfo == NULL) {
      DEBUG ((DEBUG_ERROR,
              "%a: IOMMU %u: Failed to allocate memory for RISCV_IOMMU_NUMA_INFO\n",
              __func__,
              IoMmuId));
      Status = EFI_OUT_OF_RESOURCES;
      goto FreeIoMmuInfo;
    }
    Info->NumaInfo->NumaNodeId = Fdt32ToCpu (*Val);
  }

  Status = FdtGetRiscVIoMmuIrqWireInfos (Fdt, NodeOffset, &WiredIntc, &IrqWireInfos, &NumIrqWireInfos);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR,
            "%a: IOMMU %u: Failed to get interrupt wire info\n",
            __func__,
            IoMmuId));
    goto FreeNumaInfo;
  }
  Info->WiredIntc = WiredIntc;
  Info->IrqWireInfos = IrqWireInfos;
  Info->NumIrqWireInfos = NumIrqWireInfos;

  *IoMmuInfo = Info;

  return EFI_SUCCESS;

FreeNumaInfo:
  if (Info->NumaInfo != NULL) {
    FreePool (Info->NumaInfo);
    Info->NumaInfo = NULL;
  }
FreeIoMmuInfo:
  FreePool (Info);
ErrOut:
  return Status;
}

STATIC
RISCV_IOMMU_INFO *
FindIoMmuInfoByFdtNodeOffset (
  IN CONST  LIST_ENTRY    *IoMmuInfoList,
  IN        INTN          FdtNodeOffset
  )
{
  LIST_ENTRY            *Entry;
  RISCV_IOMMU_INFO      *IoMmuInfo;

  BASE_LIST_FOR_EACH (Entry, IoMmuInfoList) {
    IoMmuInfo = LIST_ENTRY_TO_RISCV_IOMMU_INFO (Entry);
    if (IoMmuInfo->FdtNodeOffset == FdtNodeOffset) {
      return IoMmuInfo;
    }
  }
  return NULL;
}

/**
  Get IOMMU info of a PCIe RC device from FDT.

  @param  Fdt             The poiner to FDT blob.
  @param  NodeOffset      The offset to the given node.
  @param  PcieRcId        ID of the PCIe RC device.
  @param  IoMmuInfoList   List of RISCV_IOMMU_INFO.
  @param  PcieRcInfo      The PCIe RC IOMMU info got.

  @retval EFI_SUCCESS     No error occurs. User needs to further check whether
                          the returned *PcieRcInfo is NULL. It it is not NULL,
                          it means the PCIe RC IOMMU info is got successfully,
                          otherwise it means the destination IOMMUs are disabled
                          and the PCIe RC IOMMU info is meaningless.
  @retval Other           Return error status.

**/
STATIC
EFI_STATUS
FdtGetPcieRcIoMmuInfo (
  IN CONST  VOID                    *Fdt,
  IN        INT32                   NodeOffset,
  IN        UINTN                   PcieRcId,
  IN CONST  LIST_ENTRY              *IoMmuInfoList,
  OUT       PCIE_RC_IOMMU_INFO      **PcieRcInfo
  )
{
  EFI_STATUS                Status;
  PCIE_RC_IOMMU_INFO        *Info;
  CONST UINT32              *Prop;
  INT32                     Len;
  UINTN                     NumMaps;
  IOMMU_ID_MAPPING_INFO     *IdMappingInfos;
  UINTN                     MapIndex;
  UINTN                     InfoIndex;
  UINT32                    Phandle;
  INT32                     IoMmuOffset;
  RISCV_IOMMU_INFO          *IoMmuInfo;

  Info = AllocateZeroPool (sizeof (PCIE_RC_IOMMU_INFO));
  if (Info == NULL) {
    DEBUG ((DEBUG_ERROR,
            "%a: PCIe RC %u: Failed to allocate memory for PCIE_RC_IOMMU_INFO\n",
            __func__,
            PcieRcId));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  Info->Id = PcieRcId;

  Prop = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "linux,pci-domain", &Len);
  if (Prop == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR,
            "%a: PCIe RC %u: \"linux,pci-domain\" not found in FDT %a\n",
            __func__,
            PcieRcId,
            FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_NOT_FOUND;
    goto FreePcieRcInfo;
  }
  Info->Segment = Fdt32ToCpu (*Prop);

  if (NULL != FdtGetProp (Fdt, NodeOffset, "ats-supported", NULL)) {
    Info->AtsSupported = TRUE;
  } else {
    Info->AtsSupported = FALSE;
  }
  if (NULL != FdtGetProp (Fdt, NodeOffset, "pri-supported", NULL)) {
    Info->PriSupported = TRUE;
  } else {
    Info->PriSupported = FALSE;
  }

  Prop = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "iommu-map", &Len);
  if (Prop == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR,
            "%a: PCIe RC %u (Segment %u): \"iommu-map\" not found in FDT %a\n",
            __func__,
            PcieRcId,
            Info->Segment,
            FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_NOT_FOUND;
    goto FreePcieRcInfo;
  }

  //
  // "iommu-map" property is an arbitrary number of tuples of
  //      <requester_id_base, iommu_phandle, iommu_device_id_base, length>.
  //
  // Each tuple has 4 cells.
  //
  NumMaps = Len / (sizeof (UINT32) * 4);
  if (NumMaps <= 0) {
    DEBUG ((DEBUG_ERROR,
            "%a: PCIe RC %u (Segment %u): Invalid length of \"iommu-map\" in FDT %a\n",
            __func__,
            PcieRcId,
            Info->Segment,
            FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_UNSUPPORTED;
    goto FreePcieRcInfo;
  }

  IdMappingInfos = AllocateZeroPool (sizeof (IOMMU_ID_MAPPING_INFO) * NumMaps);
  if (IdMappingInfos == NULL) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: PCIe RC %u (Segment %u): Failed to allocate memory for IOMMU_ID_MAPPING_INFOs\n",
      __func__,
      PcieRcId,
      Info->Segment
      ));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreePcieRcInfo;
  }

  MapIndex = 0;
  InfoIndex = 0;
  while (MapIndex < NumMaps) {
    Phandle = Fdt32ToCpu (*(Prop + 1));
    IoMmuOffset = FdtNodeOffsetByPhandle (Fdt, Phandle);
    if (IoMmuOffset < 0) {
      DEBUG ((
        DEBUG_ERROR,
        "%a: PCIe RC %u (Segment %u): Invalid IOMMU phandle in \"iommu-map\" of FDT %a\n",
        __func__,
        PcieRcId,
        Info->Segment,
        FdtGetName ((VOID *) Fdt, NodeOffset, NULL)
        ));
      Status = EFI_UNSUPPORTED;
      goto FreeIdMappingInfos;
    }

    // If the destination IOMMU is disabled, skip it.
    if (!FdtNodeIsEnabled (Fdt, IoMmuOffset)) {
      MapIndex++;
      Prop += 4;
      continue;
    }

    IoMmuInfo = FindIoMmuInfoByFdtNodeOffset (IoMmuInfoList, IoMmuOffset);
    if (IoMmuInfo == NULL) {
      DEBUG ((
        DEBUG_ERROR,
        "%a: PCIe RC %u (Segment %u): Destination IOMMU info of \"iommu-map\" not found\n",
        __func__,
        PcieRcId,
        Info->Segment
        ));
      Status = EFI_UNSUPPORTED;
      goto FreeIdMappingInfos;
    }
    IdMappingInfos[InfoIndex].DestIoMmu = IoMmuInfo;

    IdMappingInfos[InfoIndex].SrcIdBase = Fdt32ToCpu (*Prop);

    IdMappingInfos[InfoIndex].DestDevIdBase = Fdt32ToCpu (*(Prop + 2));

    IdMappingInfos[InfoIndex].NumIds = Fdt32ToCpu (*(Prop + 3));

    // TODO: How can we know whether ATS/PRI is required?
    IdMappingInfos[InfoIndex].AtsRequired = FALSE;
    IdMappingInfos[InfoIndex].PriRequired = FALSE;

    InfoIndex++;
    MapIndex++;
    Prop += 4;
  }

  //
  // All destination IOMMUs are disabled, the PCIe RC IOMMU info is meaningless.
  // We return EFI_SUCCESS but set the *PcieRcInfo to NULL.
  //
  if (InfoIndex == 0) {
    *PcieRcInfo = NULL;
    Status = EFI_SUCCESS;
    goto FreeIdMappingInfos;
  }

  Info->IdMappingInfos = IdMappingInfos;
  Info->NumIdMappingInfos = InfoIndex;

  *PcieRcInfo = Info;

  return EFI_SUCCESS;

FreeIdMappingInfos:
  FreePool (IdMappingInfos);
FreePcieRcInfo:
  FreePool (Info);
ErrOut:
  return Status;
}

/**
  Get IOMMU info of a platform device from FDT.

  @param  Fdt               The poiner to FDT blob.
  @param  NodeOffset        The offset to the given node.
  @param  PlatDevId         ID of the platform device.
  @param  IoMmuInfoList     List of RISCV_IOMMU_INFO.
  @param  PlatDevInfo       The platform device IOMMU info got.

  @retval EFI_SUCCESS       No error occurs. User needs to further check whether
                            the returned *PlatDevInfo is NULL. It it is not
                            NULL, it means the platform device IOMMU info is got
                            successfully, otherwise it means the destination
                            IOMMUs are disabled and the platform device IOMMU
                            info is meaningless.
  @retval Other             Return error status.

**/
STATIC
EFI_STATUS
FdtGetPlatDevIoMmuInfo (
  IN CONST  VOID                    *Fdt,
  IN        INT32                   NodeOffset,
  IN        UINTN                   PlatDevId,
  IN CONST  LIST_ENTRY              *IoMmuInfoList,
  OUT       PLAT_DEV_IOMMU_INFO     **PlatDevInfo
  )
{
  EFI_STATUS                  Status;
  PLAT_DEV_IOMMU_INFO         *Info;
  CHAR8                       FdtPath[FDT_PATH_BUF_SIZE];
  INT32                       FdtErr;
  CONST UINT32                *IoMmusProp;
  INT32                       IoMmusLen;
  UINT32                      Phandle;
  INT32                       IoMmuOffset;
  UINT32                      IoMmuCells;
  CONST UINT32                *Val;
  INT32                       Len;
  UINTN                       NumIds;
  IOMMU_ID_MAPPING_INFO       *IdMappingInfos;
  UINTN                       IdIndex;
  UINTN                       InfoIndex;
  RISCV_IOMMU_INFO            *IoMmuInfo;

  Info = AllocateZeroPool (sizeof (PLAT_DEV_IOMMU_INFO));
  if (Info == NULL) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Platform Dev %u: Failed to allocate memory for PLAT_DEV_IOMMU_INFO\n",
      __func__,
      PlatDevId
      ));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  Info->Id = PlatDevId;

  FdtErr = FdtGetPath ((VOID *) Fdt, NodeOffset, FdtPath, FDT_PATH_BUF_SIZE);
  if (FdtErr == -FDT_ERR_NOSPACE) {
    DEBUG ((DEBUG_ERROR,
            "%a: Platform Dev %u: Buffer too small to save the FDT path\n",
            __func__,
            PlatDevId));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreePlatDevInfo;
  } else if (FdtErr < 0) {
    DEBUG ((DEBUG_ERROR, "%a: Platform Dev %u: Failed to get FDT path\n",
            __func__, PlatDevId));
    Status = EFI_UNSUPPORTED;
    goto FreePlatDevInfo;
  }

  Info->AslPath = AcpiWorkerPcdFindAslPathByFdtPath (FdtPath);
  if (Info->AslPath == NULL) {
    DEBUG ((DEBUG_ERROR,
            "%a: Platform Dev %u: Cannot find matching ASL path of FDT path %a\n",
            __func__,
            PlatDevId,
            FdtPath));
    Status = EFI_NOT_FOUND;
    goto FreePlatDevInfo;
  }

  IoMmusProp = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "iommus", &IoMmusLen);
  if (IoMmusProp == NULL || IoMmusLen <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: Platform Dev %u: \"iommus\" not found in FDT %a\n",
            __func__, PlatDevId, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_NOT_FOUND;
    goto FreePlatDevInfo;
  }

  //
  // Get the "#iommu-cells" of the IOMMU device node that the first phandle
  // points to. Here we assume that all IOMMU devices in "iommus" have the same
  // #iommu-cells.
  //
  Phandle = Fdt32ToCpu (*IoMmusProp);
  IoMmuOffset = FdtNodeOffsetByPhandle (Fdt, Phandle);
  if (IoMmuOffset < 0) {
    DEBUG ((DEBUG_ERROR,
            "%a: Platform Dev %u: Invalid IOMMU phandle in \"iommus\" of FDT %a\n",
            __func__,
            PlatDevId,
            FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_UNSUPPORTED;
    goto FreePlatDevInfo;
  }
  Val = (CONST UINT32 *) FdtGetProp (Fdt, IoMmuOffset, "#iommu-cells", &Len);
  if (Val == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR,
            "%a: Platform Dev %u: \"#iommu-cells\" not found in FDT %a\n",
            __func__,
            PlatDevId,
            FdtGetName ((VOID *) Fdt, IoMmuOffset, NULL)));
    Status = EFI_NOT_FOUND;
    goto FreePlatDevInfo;
  }
  IoMmuCells = Fdt32ToCpu (*Val);

  NumIds = IoMmusLen / (sizeof (UINT32) * (IoMmuCells + 1));
  if (NumIds <= 0) {
    DEBUG ((DEBUG_ERROR,
            "%a: Platform Dev %u: Invalid length of \"iommus\" in FDT %a\n",
            __func__,
            PlatDevId,
            FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_UNSUPPORTED;
    goto FreePlatDevInfo;
  }

  IdMappingInfos = AllocateZeroPool (sizeof (IOMMU_ID_MAPPING_INFO) * NumIds);
  if (IdMappingInfos == NULL) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Platform Dev %u: Failed to allocate memory for IOMMU_ID_MAPPING_INFOs\n",
      __func__,
      PlatDevId
      ));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreePlatDevInfo;
  }

  IdIndex = 0;
  InfoIndex = 0;
  while (IdIndex < NumIds) {
    Phandle = Fdt32ToCpu (*IoMmusProp);
    IoMmuOffset = FdtNodeOffsetByPhandle (Fdt, Phandle);
    if (IoMmuOffset < 0) {
      DEBUG ((DEBUG_ERROR,
              "%a: Platform Dev %u: Invalid IOMMU phandle in \"iommus\" of FDT %a\n",
              __func__,
              PlatDevId,
              FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
      Status = EFI_UNSUPPORTED;
      goto FreeIdMappingInfos;
    }

    // If the destination IOMMU is disabled, skip it.
    if (!FdtNodeIsEnabled (Fdt, IoMmuOffset)) {
      IdIndex++;
      IoMmusProp += (IoMmuCells + 1);
      continue;
    }

    IoMmuInfo = FindIoMmuInfoByFdtNodeOffset (IoMmuInfoList, IoMmuOffset);
    if (IoMmuInfo == NULL) {
      DEBUG ((DEBUG_ERROR,
              "%a: Platform Dev %u: Destination IOMMU info of \"iommus\" not found\n",
              __func__,
              PlatDevId));
      Status = EFI_UNSUPPORTED;
      goto FreeIdMappingInfos;
    }
    IdMappingInfos[InfoIndex].DestIoMmu = IoMmuInfo;

    IdMappingInfos[InfoIndex].SrcIdBase = IdIndex;

    IdMappingInfos[InfoIndex].DestDevIdBase = Fdt32ToCpu (*(IoMmusProp + 1));

    IdMappingInfos[InfoIndex].NumIds = 1;

    // TODO: How can we know whether ATS/PRI is required?
    IdMappingInfos[InfoIndex].AtsRequired = FALSE;
    IdMappingInfos[InfoIndex].PriRequired = FALSE;

    InfoIndex++;
    IdIndex++;
    IoMmusProp += (IoMmuCells + 1);
  }

  //
  // All destination IOMMUs are disabled, the platform device IOMMU info is
  // meaningless. We return EFI_SUCCESS but set the *PlatDevInfo to NULL.
  //
  if (InfoIndex == 0) {
    *PlatDevInfo = NULL;
    Status = EFI_SUCCESS;
    goto FreeIdMappingInfos;
  }

  Info->IdMappingInfos = IdMappingInfos;
  Info->NumIdMappingInfos = InfoIndex;

  *PlatDevInfo = Info;

  return EFI_SUCCESS;

FreeIdMappingInfos:
  FreePool (IdMappingInfos);
FreePlatDevInfo:
  FreePool (Info);
ErrOut:
  return Status;
}

// This function needs to ensure that it can be executed multiple times safely.
VOID
EFIAPI
FdtReleaseRiscVIoMmuInfos (
  IN OUT    ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private
  )
{
  LIST_ENTRY                *Entry;
  LIST_ENTRY                *NextEntry;
  RISCV_IOMMU_INFO          *IoMmuInfo;
  PCIE_RC_IOMMU_INFO        *PcieRcInfo;
  PLAT_DEV_IOMMU_INFO       *PlatDevInfo;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &Private->RiscVIoMmuInfoList) {
    IoMmuInfo = LIST_ENTRY_TO_RISCV_IOMMU_INFO (Entry);
    RemoveEntryList (Entry);
    if (IoMmuInfo->NumaInfo != NULL) {
      FreePool (IoMmuInfo->NumaInfo);
      IoMmuInfo->NumaInfo = NULL;
    }
    if (IoMmuInfo->IrqWireInfos != NULL) {
      FreePool (IoMmuInfo->IrqWireInfos);
      IoMmuInfo->IrqWireInfos = NULL;
    }
    FreePool (IoMmuInfo);
  }
  Private->NumRiscVIoMmuInfos = 0;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &Private->PcieRcIoMmuInfoList) {
    PcieRcInfo = LIST_ENTRY_TO_PCIE_RC_IOMMU_INFO (Entry);
    RemoveEntryList (Entry);
    if (PcieRcInfo->IdMappingInfos != NULL) {
      FreePool (PcieRcInfo->IdMappingInfos);
      PcieRcInfo->IdMappingInfos = NULL;
    }
    FreePool (PcieRcInfo);
  }
  Private->NumPcieRcIoMmuInfos = 0;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &Private->PlatDevIoMmuInfoList) {
    PlatDevInfo = LIST_ENTRY_TO_PLAT_DEV_IOMMU_INFO (Entry);
    RemoveEntryList (Entry);
    if (PlatDevInfo->IdMappingInfos != NULL) {
      FreePool (PlatDevInfo->IdMappingInfos);
      PlatDevInfo->IdMappingInfos = NULL;
    }
    FreePool (PlatDevInfo);
  }
  Private->NumPlatDevIoMmuInfos = 0;
}

EFI_STATUS
EFIAPI
FdtGetRiscVIoMmuInfos (
  IN CONST  VOID                                  *Fdt,
  IN OUT    ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private
  )
{
  EFI_STATUS                Status;
  INT32                     Offset;
  INT32                     Len;
  CONST CHAR8               *CompStrList;
  RISCV_IOMMU_DEV_TYPE      IoMmuDevType;
  RISCV_IOMMU_INFO          *IoMmuInfo;
  PCIE_RC_IOMMU_INFO        *PcieRcInfo;
  PLAT_DEV_IOMMU_INFO       *PlatDevInfo;

  //
  // First, iterate through all RISC-V IOMMU device nodes and get their information.
  //
  for (Offset = FdtNextNode (Fdt, 0, NULL);
       Offset >= 0;
       Offset = FdtNextNode (Fdt, Offset, NULL)) {

    CompStrList = (CONST CHAR8 *) FdtGetProp (Fdt, Offset, "compatible", &Len);
    if (CompStrList == NULL || Len <= 0) {
      continue;
    }

    if (1 == FdtStringListContains (CompStrList, Len, "riscv,iommu")) {
      // IOMMU implemented as a platform device.
      IoMmuDevType = RiscVIoMmuDevTypePlatform;
    } else if (1 == FdtStringListContains (CompStrList, Len, "riscv,pci-iommu")) {
      // IOMMU implemented as a PCIe device.
      IoMmuDevType = RiscVIoMmuDevTypePcie;
    } else {
      continue;
    }

    //
    // Skip disabled node.
    //
    if (!FdtNodeIsEnabled (Fdt, Offset)) {
      continue;
    }

    //
    // Get RISC-V IOMMU device info.
    //
    Status = FdtGetRiscVIoMmuDevInfo (Fdt,
                                      Offset,
                                      Private->NumRiscVIoMmuInfos,
                                      IoMmuDevType,
                                      &IoMmuInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to get RISC-V IOMMU info in FDT %a\n",
              __func__, FdtGetName ((VOID *) Fdt, Offset, NULL)));
      goto ReleaseInfos;
    }
    InsertTailList (&Private->RiscVIoMmuInfoList, &IoMmuInfo->Link);
    Private->NumRiscVIoMmuInfos++;
  }

  //
  // Then, iterate through all device nodes with property "iommu-map" or "iommus"
  // and get their information.
  //
  for (Offset = FdtNextNode (Fdt, 0, NULL);
       Offset >= 0;
       Offset = FdtNextNode (Fdt, Offset, NULL)) {

    if (NULL != FdtGetProp (Fdt, Offset, "iommu-map", NULL)) {
      // This is a PCIe RC device behind IOMMU.

      //
      // Skip disabled node.
      //
      if (!FdtNodeIsEnabled (Fdt, Offset)) {
        continue;
      }

      //
      // Get IOMMU info of the PCIe RC device.
      //
      Status = FdtGetPcieRcIoMmuInfo (Fdt,
                                      Offset,
                                      Private->NumPcieRcIoMmuInfos,
                                      &Private->RiscVIoMmuInfoList,
                                      &PcieRcInfo);
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR, "%a: Failed to get PCIe RC IOMMU info in FDT %a\n",
                __func__, FdtGetName ((VOID *) Fdt, Offset, NULL)));
        goto ReleaseInfos;
      }
      if (PcieRcInfo != NULL) {
        InsertTailList (&Private->PcieRcIoMmuInfoList, &PcieRcInfo->Link);
        Private->NumPcieRcIoMmuInfos++;
      }

    } else if (NULL != FdtGetProp (Fdt, Offset, "iommus", NULL)) {
      // This is a platform device behind IOMMU.

      //
      // Skip disabled node.
      //
      if (!FdtNodeIsEnabled (Fdt, Offset)) {
        continue;
      }

      //
      // Get IOMMU info of the platform device.
      //
      Status = FdtGetPlatDevIoMmuInfo (Fdt,
                                       Offset,
                                       Private->NumPlatDevIoMmuInfos,
                                       &Private->RiscVIoMmuInfoList,
                                       &PlatDevInfo);
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR, "%a: Failed to get Platform Dev IOMMU info in FDT %a\n",
                __func__, FdtGetName ((VOID *) Fdt, Offset, NULL)));
        goto ReleaseInfos;
      }
      if (PlatDevInfo != NULL) {
        InsertTailList (&Private->PlatDevIoMmuInfoList, &PlatDevInfo->Link);
        Private->NumPlatDevIoMmuInfos++;
      }
    }
  }

  return EFI_SUCCESS;

ReleaseInfos:
  FdtReleaseRiscVIoMmuInfos (Private);
  return Status;
}
