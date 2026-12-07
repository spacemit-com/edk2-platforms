/** @file
  ACPI worker: generate RIMT and fix up RISC-V IOMMU objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/AmlLib/AmlLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>

#include "AcpiRimtDsdtIoMmuLib.h"

STATIC
EFI_STATUS
AmlCreateIoMmuDevice (
  IN        AML_ROOT_NODE_HANDLE      RootNode,
  IN CONST  RISCV_IOMMU_INFO          *IoMmuInfo
  )
{
  EFI_STATUS                    Status;
  AML_OBJECT_NODE_HANDLE        ScopeNode;
  CHAR8                         Name[AML_NAME_SEG_SIZE + 1];
  AML_OBJECT_NODE_HANDLE        DevNode;
  AML_OBJECT_NODE_HANDLE        CrsNode;
  AML_OBJECT_NODE_HANDLE        DepNode;
  UINTN                         Index;
  RISCV_IOMMU_IRQ_WIRE_INFO     *IrqWireInfo;
  UINT32                        Gsi;

  // ASL: Scope (\_SB) {}
  Status = AmlCodeGenScope ("\\_SB", RootNode, &ScopeNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to generate \"Scope (\\_SB)\" in DSDT\n", __func__));
    return Status;
  }

  Status = AcpiWorkerConstructAmlName (
              ACPI_WORKER_AML_IOMMU_DEV_NAME_BASE,
              AsciiStrLen (ACPI_WORKER_AML_IOMMU_DEV_NAME_BASE),
              IoMmuInfo->Id,
              Name
              );
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: IOMMU %u: Failed to construct AML name\n", __func__, IoMmuInfo->Id));
    return Status;
  }

  // ASL: Device (xxxx) {}
  Status = AmlCodeGenDevice (Name, ScopeNode, &DevNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate Device\n", __func__, Name));
    return Status;
  }

  // ASL: Name (_HID, "RSCV0004")
  Status = AmlCodeGenNameString ("_HID", "RSCV0004", DevNode, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _HID\n", __func__, Name));
    return Status;
  }

  // ASL: Name (_UID, x)
  Status = AmlCodeGenNameInteger ("_UID", IoMmuInfo->Id, DevNode, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _UID\n", __func__, Name));
    return Status;
  }

  // ASL: Name (_CRS, ResourceTemplate () {})
  Status = AmlCodeGenNameResourceTemplate ("_CRS", DevNode, &CrsNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _CRS\n", __func__, Name));
    return Status;
  }

  // ASL in _CRS: QWordMemory (...)
  Status = AmlCodeGenRdQWordMemory (
              FALSE,                                    // IsResourceConsumer
              TRUE,                                     // IsPosDecode
              TRUE,                                     // IsMinFixed
              TRUE,                                     // IsMaxFixed
              AmlMemoryNonCacheable,                    // Cacheable
              TRUE,                                     // IsReadWrite
              0,                                        // AddressGranularity
              IoMmuInfo->Addr,                          // AddressMinimum
              IoMmuInfo->Addr + IoMmuInfo->Size - 1,    // AddressMaximum
              0x0,                                      // AddressTranslation
              IoMmuInfo->Size,                          // RangeLength
              0,                                        // ResourceSourceIndex
              NULL,                                     // ResourceSource
              AmlAddressRangeMemory,                    // MemoryRangeType
              TRUE,                                     // IsTypeStatic
              CrsNode,
              NULL
              );
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to append QWordMemory to _CRS\n", __func__, Name));
    return Status;
  }

  if (IoMmuInfo->NumIrqWireInfos > 0) {
    // ASL: Name (_DEP, Package () {})
    Status = AmlCodeGenNamePackage ("_DEP", DevNode, &DepNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to generate _DEP\n", __func__, Name));
      return Status;
    }

    // Add the object reference to wired interrupt controller to _DEP.
    Status = AmlAddNameStringToNamedPackage (IoMmuInfo->WiredIntc->AslPath, DepNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to add element to _DEP\n", __func__, Name));
      return Status;
    }

    for (Index = 0; Index < IoMmuInfo->NumIrqWireInfos; Index++) {
      IrqWireInfo = &IoMmuInfo->IrqWireInfos[Index];
      Gsi = IoMmuInfo->WiredIntc->GsiBase + IrqWireInfo->IrqNum;

      // ASL in _CRS: Interrupt (...)
      Status = AmlCodeGenRdInterrupt (
                  TRUE,                                                         // ResourceConsumer
                  IrqWireInfo->TriggerMode == RiscVIoMmuIrqWireTriggerEdge,     // EdgeTriggered
                  IrqWireInfo->Polarity == RiscVIoMmuIrqWirePolarityLow,        // ActiveLow
                  FALSE,                                                        // Shared
                  &Gsi,                                                         // IrqList
                  1,                                                            // IrqCount
                  CrsNode,
                  NULL
                  );
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR, "%a: AML: \\_SB.%a: Failed to append Interrupt to _CRS\n", __func__, Name));
        return Status;
      }
    }
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
AmlDsdtIoMmuFixup (
  IN CONST  ACPI_RIMT_DSDT_IOMMU_WORKER_PRIVATE   *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER           **DsdtFixup
  )
{
  EFI_STATUS                  Status;
  AML_ROOT_NODE_HANDLE        RootNode;
  LIST_ENTRY                  *Entry;
  RISCV_IOMMU_INFO            *IoMmuInfo;

  RootNode = (AML_ROOT_NODE_HANDLE) Private->AcpiDsdtRootNode;
  if (RootNode == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  //
  // Create RISC-V IOMMU AML Devices
  //
  BASE_LIST_FOR_EACH (Entry, &Private->RiscVIoMmuInfoList) {
    IoMmuInfo = LIST_ENTRY_TO_RISCV_IOMMU_INFO (Entry);

    //
    // Only RISC-V IOMMU implemented as a platform device needs Device objects
    // in ACPI namespace.
    //
    if (IoMmuInfo->DevType != RiscVIoMmuDevTypePlatform) {
      continue;
    }

    Status = AmlCreateIoMmuDevice (RootNode, IoMmuInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: IOMMU %u: Failed to create AML Device\n", __func__, IoMmuInfo->Id));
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
