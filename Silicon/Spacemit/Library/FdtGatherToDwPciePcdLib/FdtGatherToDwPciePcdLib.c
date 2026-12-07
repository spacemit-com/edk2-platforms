/** @file
  Convert FDT information to PCDs for DesignWare PCIe controller

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <Library/DebugLib.h>
#include <Library/DesignWarePcieEcamModeLib.h>
#include <Library/FdtGatherLib.h>
#include <Library/FdtHelperLib.h>
#include <Library/FdtLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>

#include <Library/DesignWarePcieControllerConfig.h>

#define FDT_GATHER_ENTITY_NAME  L"DwPciePcd"

typedef struct {
  DW_PCIE_CONTROLLER_CONFIGS    *ControllerConfigs;
  UINTN                         ControllerConfigsSize;
} DW_PCIE_PCD_CONFIG;

STATIC DW_PCIE_PCD_CONFIG   *mDwPciePcdConfig = NULL;

STATIC
EFI_STATUS
FdtInfoToRegSpace (
  IN CONST  VOID                                  *Fdt,
  IN        INT32                                 NodeOffset,
  IN OUT    DW_PCIE_CONTROLLER_CONFIG_DATA        *ControllerConfig
  )
{
  EFI_STATUS    Status;
  UINT64        Addr;
  UINT64        Size;

  //
  // "reg" named "dbi" is mandatory.
  //
  Status = FdtGetNodeAddrSizeByName (Fdt, NodeOffset, "dbi", &Addr, &Size);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: no \"reg\" named \"dbi\" in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    return EFI_NOT_FOUND;
  }
  ControllerConfig->Reg.DbiBase = Addr;
  ControllerConfig->Reg.DbiSize = Size;

  //
  // "reg" named "dbi2" can be optional.
  //
  Status = FdtGetNodeAddrSizeByName (Fdt, NodeOffset, "dbi2", &Addr, &Size);
  if (Status == EFI_SUCCESS) {
    ControllerConfig->Reg.Dbi2Base = Addr;
    ControllerConfig->Reg.Dbi2Size = Size;
  }

  //
  // "reg" named "atu" can be optional.
  //
  Status = FdtGetNodeAddrSizeByName (Fdt, NodeOffset, "atu", &Addr, &Size);
  if (Status == EFI_SUCCESS) {
    ControllerConfig->Reg.AtuBase = Addr;
    ControllerConfig->Reg.AtuSize = Size;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
FdtInfoToNumLanes (
  IN CONST  VOID                                  *Fdt,
  IN        INT32                                 NodeOffset,
  IN OUT    DW_PCIE_CONTROLLER_CONFIG_DATA        *ControllerConfig
  )
{
  CONST UINT32    *Val;
  INT32           Len;

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "num-lanes", &Len);
  if ((Val == NULL) || (Len != sizeof (UINT32))) {
    DEBUG ((DEBUG_ERROR, "%a: No valid \"num-lanes\" in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    return EFI_NOT_FOUND;
  }

  ControllerConfig->NumLanes = Fdt32ToCpu (*Val);

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
GetEcamMode (
  IN OUT    DW_PCIE_CONTROLLER_CONFIG_DATA    *ControllerConfig
  )
{
  DW_PCIE_ECAM_MODE   EcamMode;

  EcamMode = DwPcieEcamModeGet ();

  switch (EcamMode) {
    case DwPcieEcamModeDisabled:
      ControllerConfig->CfgShiftModeEnabled = FALSE;
      ControllerConfig->EcamEnabled = FALSE;
      break;
    case DwPcieEcamModeEmulated:
      ControllerConfig->CfgShiftModeEnabled = TRUE;
      ControllerConfig->EcamEnabled = FALSE;
      break;
    case DwPcieEcamModeHw:
      ControllerConfig->CfgShiftModeEnabled = FALSE;
      ControllerConfig->EcamEnabled = TRUE;
      break;
    default:
      DEBUG ((DEBUG_ERROR, "%a: Invalid ECAM mode: %d\n", __func__, EcamMode));
      return EFI_UNSUPPORTED;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
FdtGatherToDwPciePcdOpGetInfo (
  IN          FDT_GATHER_ENTITY         *This,
  IN  CONST   VOID                      *FdtBase
  )
{
  EFI_STATUS                          Status;
  DW_PCIE_PCD_CONFIG                  *PcdConfig;
  UINTN                               Index;
  INT32                               Offset;
  INT32                               Len;
  UINT32                              ControllerMode;
  CONST CHAR8                         *CompStrList;
  DW_PCIE_CONTROLLER_CONFIG_DATA      *ControllerConfig;

  PcdConfig = (DW_PCIE_PCD_CONFIG *) This->Private;

  //
  // Iterate all DW PCIe host bridge device nodes in FDT and get their information.
  //
  Index = 0;
  for (Offset = FdtNextNode (FdtBase, 0, NULL);
       Offset >= 0;
       Offset = FdtNextNode (FdtBase, Offset, NULL)) {

    CompStrList = (CONST CHAR8 *) FdtGetProp (FdtBase, Offset, "compatible", &Len);
    if (CompStrList == NULL || Len <= 0) {
      continue;
    }
    if (1 == FdtStringListContains (CompStrList, Len, "snps,dw-pcie")) {
      ControllerMode = DW_PCIE_CONTROLLER_MODE_RC;
    } else if (1 == FdtStringListContains (CompStrList, Len, "snps,dw-pcie-ep")) {
      ControllerMode = DW_PCIE_CONTROLLER_MODE_EP;
    } else {
      ControllerMode = DW_PCIE_CONTROLLER_MODE_INVALID;
    }
    if (ControllerMode == DW_PCIE_CONTROLLER_MODE_INVALID) {
      continue;
    }

    ControllerConfig = &PcdConfig->ControllerConfigs->Data[Index];

    ControllerConfig->ControllerMode = ControllerMode;

    Status = FdtInfoToRegSpace (FdtBase, Offset, ControllerConfig);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: DwPcie[%u]: Failed to get register space\n", __func__, Index));
      return Status;
    }

    Status = FdtInfoToNumLanes (FdtBase, Offset, ControllerConfig);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: DwPcie[%u]: Failed to get the number of lanes\n", __func__, Index));
      return Status;
    }

    Status = GetEcamMode (ControllerConfig);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: DwPcie[%u]: Failed to get ECAM mode\n", __func__, Index));
      return Status;
    }

    Index++;
    if (Index > PcdConfig->ControllerConfigs->Num) {
      DEBUG ((DEBUG_ERROR,
              "%a: Number of DW PCIe hosts in FDT exceeds the number of data elements in PCD configs (%u)\n",
              __func__,
              PcdConfig->ControllerConfigs->Num));
      return EFI_UNSUPPORTED;
    }
  }
  PcdConfig->ControllerConfigs->Num = Index;

  //
  // Update the value of PcdDwPcieControllerConfigTable
  //
  DEBUG ((DEBUG_INFO,
          "%a: Update PcdDwPcieControllerConfigTable (Num: %u)\n",
          __func__,
          PcdConfig->ControllerConfigs->Num));
  Status = PcdSetPtrS (PcdDwPcieControllerConfigTable,
                       &PcdConfig->ControllerConfigsSize,
                       PcdConfig->ControllerConfigs);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to update PcdDwPcieControllerConfigTable\n", __func__));
    return Status;
  }

  return EFI_SUCCESS;
}

STATIC FDT_GATHER_OPS FdtGatherToDwPciePcdOps = {
  .GetInfo = FdtGatherToDwPciePcdOpGetInfo,
};

/**
  Constructor to do initializations.

  @param  ImageHandle   The image handle.
  @param  SystemTable   The system table.

  @retval EFI_SUCCESS   Succeed.
  @retval Other         Return error status.

**/
EFI_STATUS
EFIAPI
FdtGatherToDwPciePcdLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                        Status;
  DW_PCIE_CONTROLLER_CONFIGS        *ControllerConfigsOrigin = NULL;
  UINTN                             ControllerConfigsSize;
  DW_PCIE_PCD_CONFIG                *PcdConfig = NULL;

  ControllerConfigsOrigin = (DW_PCIE_CONTROLLER_CONFIGS *) PcdGetPtr (PcdDwPcieControllerConfigTable);
  if (ControllerConfigsOrigin == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: DW PCIe controller configs not found\n", __func__));
    Status = EFI_NOT_FOUND;
    goto ErrOut;
  }
  if (ControllerConfigsOrigin->Num == 0) {
    DEBUG ((DEBUG_ERROR, "%a: Invalid number of data elements in DW PCIe controller configs\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  PcdConfig = AllocateZeroPool (sizeof (DW_PCIE_PCD_CONFIG));
  if (PcdConfig == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for DW_PCIE_PCD_CONFIG\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }
  mDwPciePcdConfig = PcdConfig;

  ControllerConfigsSize = sizeof (DW_PCIE_CONTROLLER_CONFIGS) +
                          sizeof (DW_PCIE_CONTROLLER_CONFIG_DATA) * ControllerConfigsOrigin->Num;
  PcdConfig->ControllerConfigs = AllocateCopyPool (ControllerConfigsSize, ControllerConfigsOrigin);
  if (PcdConfig->ControllerConfigs == NULL) {
    DEBUG ((DEBUG_ERROR, "%s: Failed to allocate memory for new DW PCIe controller configs\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreePcdConfig;
  }
  PcdConfig->ControllerConfigsSize = ControllerConfigsSize;

  Status = FdtGatherRegisterEntity (FDT_GATHER_ENTITY_NAME,
                                    &FdtGatherToDwPciePcdOps,
                                    PcdConfig);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to register FDT_GATHER entity \"%s\"",
            __func__, FDT_GATHER_ENTITY_NAME));
    goto FreeControllerConfigs;
  }

  return EFI_SUCCESS;

FreeControllerConfigs:
  FreePool (PcdConfig->ControllerConfigs);
FreePcdConfig:
  FreePool (PcdConfig);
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
FdtGatherToDwPciePcdLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  FdtGatherDeregisterEntity (FDT_GATHER_ENTITY_NAME);

  if (mDwPciePcdConfig != NULL) {
    if (mDwPciePcdConfig->ControllerConfigs != NULL) {
      FreePool (mDwPciePcdConfig->ControllerConfigs);
      mDwPciePcdConfig->ControllerConfigs = NULL;
    }
    FreePool (mDwPciePcdConfig);
    mDwPciePcdConfig = NULL;
  }

  return EFI_SUCCESS;
}
