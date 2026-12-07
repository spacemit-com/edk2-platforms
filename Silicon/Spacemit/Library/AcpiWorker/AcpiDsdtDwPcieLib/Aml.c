/** @file
  ACPI worker: Fix up DesignWare PCIe related objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/AmlLib/AmlLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiDsdtDwPcieLib.h"

#define DW_PCIE_DBI_DEV_NAME_BASE   "DB"

STATIC
EFI_STATUS
AmlCreateDwPcieDbiDevice (
  IN        AML_ROOT_NODE_HANDLE              RootNode,
  IN        UINTN                             Segment,
  IN CONST  DW_PCIE_CONTROLLER_CONFIG_DATA    *DwCfgData
  )
{
  EFI_STATUS                Status;
  CHAR8                     DevName[AML_NAME_SEG_SIZE + 1];
  AML_OBJECT_NODE_HANDLE    ScopeNode;
  AML_OBJECT_NODE_HANDLE    DevNode;
  AML_OBJECT_NODE_HANDLE    CrsNode;

  Status = AcpiWorkerConstructAmlName (
              DW_PCIE_DBI_DEV_NAME_BASE,
              AsciiStrLen (DW_PCIE_DBI_DEV_NAME_BASE),
              Segment,
              DevName
              );
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: PCIe Segment %u: Failed to construct AML name\n", __func__, Segment));
    return Status;
  }

  // ASL: Scope (\_SB) {}
  Status = AmlCodeGenScope ("\\_SB", RootNode, &ScopeNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to generate \"Scope (\\_SB)\" in DSDT\n", __func__));
    return Status;
  }

  // ASL: Device (xxxx) {}
  Status = AmlCodeGenDevice (DevName, ScopeNode, &DevNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate Device\n", __func__, DevName));
    return Status;
  }

  // ASL: Name (_HID, x)
  Status = AmlCodeGenNameString ("_HID", "AMZN0001", DevNode, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _HID\n", __func__, DevName));
    return Status;
  }

  // ASL: Name (_CID, x)
  Status = AmlCodeGenNameString ("_CID", "PNP0C02", DevNode, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _CID\n", __func__, DevName));
    return Status;
  }

  // ASL: Name (_UID, x)
  Status = AmlCodeGenNameInteger ("_UID", Segment, DevNode, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _UID\n", __func__, DevName));
    return Status;
  }

  // ASL: Name (_CRS, ResourceTemplate () {})
  Status = AmlCodeGenNameResourceTemplate ("_CRS", DevNode, &CrsNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _CRS\n", __func__, DevName));
    return Status;
  }

  // ASL in _CRS: QWordMemory (...)
  Status = AmlCodeGenRdQWordMemory (
              FALSE,                                                // IsResourceConsumer
              TRUE,                                                 // IsPosDecode
              TRUE,                                                 // IsMinFixed
              TRUE,                                                 // IsMaxFixed
              AmlMemoryNonCacheable,                                // Cacheable
              TRUE,                                                 // IsReadWrite
              0,                                                    // AddressGranularity
              DwCfgData->Reg.DbiBase,                               // AddressMinimum
              DwCfgData->Reg.DbiBase + DwCfgData->Reg.DbiSize - 1,  // AddressMaximum
              0x0,                                                  // AddressTranslation
              DwCfgData->Reg.DbiSize,                               // RangeLength
              0,                                                    // ResourceSourceIndex
              NULL,                                                 // ResourceSource
              AmlAddressRangeMemory,                                // MemoryRangeType
              TRUE,                                                 // IsTypeStatic
              CrsNode,
              NULL
              );
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to append QWordMemory to _CRS\n",
            __func__, DevName));
    return Status;
  }

  return Status;
}

EFI_STATUS
EFIAPI
AmlDsdtDwPcieFixup (
  IN CONST  ACPI_DSDT_DW_PCIE_WORKER_PRIVATE  *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER       **DsdtFixup
  )
{
  EFI_STATUS                              Status;
  AML_ROOT_NODE_HANDLE                    RootNode;
  UINTN                                   Index;
  PCI_ROOT_BRIDGE_RESOURCE_CONFIG_DATA    *RbCfgData;
  DW_PCIE_CONTROLLER_CONFIG_DATA          *DwCfgData;

  RootNode = (AML_ROOT_NODE_HANDLE) Private->AcpiDsdtRootNode;
  if (RootNode == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  for (Index = 0; Index < Private->PciRbResConfig->ArrayNum; Index++) {
    RbCfgData = &Private->PciRbResConfig->ArrayData[Index];
    DwCfgData = &Private->DwPcieConfig->Data[Index];

    if (!RbCfgData->IsEnabled) {
      continue;
    }

    Status = AmlCreateDwPcieDbiDevice (RootNode, RbCfgData->Segment, DwCfgData);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: PCIe Segment %u: Failed to create DW DBI AML Device\n",
              __func__, RbCfgData->Segment));
      goto Out;
    }
  }

  Status = AmlSerializeDefinitionBlock (RootNode, DsdtFixup);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to serialize DSDT\n", __func__));
    goto Out;
  }

  Status = EFI_SUCCESS;

Out:
  return Status;
}
