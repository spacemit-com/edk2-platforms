/** @file
  ACPI worker: generate RISC-V MADT and fix up interrupt controller objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/AmlLib/AmlLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>

#include "AcpiRiscVMadtDsdtIntcLib.h"

STATIC
EFI_STATUS
AmlWiredIntcDeviceFixup (
  IN        AML_ROOT_NODE_HANDLE      RootNode,
  IN        RISCV_CPU_EXT_INTC_TYPE   IntcType,
  IN CONST  VOID                      *IntcInfo
  )
{
  EFI_STATUS                Status;
  CONST RISCV_APLIC_INFO    *AplicInfo;
  CONST RISCV_PLIC_INFO     *PlicInfo;
  CONST CHAR8               *IntcStr;
  CONST CHAR8               *HidStr;
  CONST CHAR8               *AslPath;
  UINTN                     Id;
  UINTN                     GsiBase;
  UINT64                    Addr;
  UINT64                    Size;
  AML_OBJECT_NODE_HANDLE    ScopeNode;
  AML_OBJECT_NODE_HANDLE    DevNode;
  AML_OBJECT_NODE_HANDLE    ObjNode;
  AML_OBJECT_NODE_HANDLE    CrsNode;

  switch (IntcType) {
    case RiscVCpuExtIntcTypeAplic:
      AplicInfo = (CONST RISCV_APLIC_INFO *) IntcInfo;
      IntcStr = "APLIC";
      HidStr = "RSCV0002";
      AslPath = AplicInfo->AslPath;
      Id = AplicInfo->Id;
      GsiBase = AplicInfo->GsiBase;
      Addr = AplicInfo->Addr;
      Size = AplicInfo->Size;
      break;
    case RiscVCpuExtIntcTypePlic:
      PlicInfo = (CONST RISCV_PLIC_INFO *) IntcInfo;
      IntcStr = "PLIC";
      HidStr = "RSCV0001";
      AslPath = PlicInfo->AslPath;
      Id = PlicInfo->Id;
      GsiBase = PlicInfo->GsiBase;
      Addr = PlicInfo->Addr;
      Size = PlicInfo->Size;
      break;
    default:
      DEBUG ((DEBUG_ERROR, "%a: Invalid wired interrupt controller type (%d)\n", __func__, IntcType));
      return EFI_INVALID_PARAMETER;
  }

  // Find AML Device node of the interrupt controller
  Status = AmlFindNode (RootNode, AslPath, &DevNode);
  // If not found, generate it
  if (Status != EFI_SUCCESS) {
    // ASL: Scope (\_SB) {}
    Status = AmlCodeGenScope ("\\_SB", RootNode, &ScopeNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to generate \"Scope (\\_SB)\" in DSDT\n", __func__));
      return Status;
    }
    // ASL: Device (xxxx) {}
    Status = AmlCodeGenDevice (AslPath + 5, ScopeNode, &DevNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate Device\n", __func__, AslPath));
      return Status;
    }
  }

  // Find ASL: Name (_HID, x)
  Status = AmlFindNode (DevNode, "_HID", &ObjNode);
  if (Status == EFI_SUCCESS) {
    // If found, update it
    Status = AmlNameOpUpdateString (ObjNode, HidStr);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to update _HID\n", __func__, AslPath));
      return Status;
    }
  } else {
    // If not found, generate it
    Status = AmlCodeGenNameString ("_HID", HidStr, DevNode, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _HID\n", __func__, AslPath));
      return Status;
    }
  }

  // Find ASL: Name (_UID, x)
  Status = AmlFindNode (DevNode, "_UID", &ObjNode);
  if (Status == EFI_SUCCESS) {
    // If found, update it
    Status = AmlNameOpUpdateInteger (ObjNode, Id);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to update _UID\n", __func__, AslPath));
      return Status;
    }
  } else {
    // If not found, generate it
    Status = AmlCodeGenNameInteger ("_UID", Id, DevNode, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _UID\n", __func__, AslPath));
      return Status;
    }
  }

  // Find ASL: Name (_GSB, x)
  Status = AmlFindNode (DevNode, "_GSB", &ObjNode);
  if (Status == EFI_SUCCESS) {
    // If found, update it
    Status = AmlNameOpUpdateInteger (ObjNode, GsiBase);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to update _GSB\n", __func__, AslPath));
      return Status;
    }
  } else {
    // If not found, generate it
    Status = AmlCodeGenNameInteger ("_GSB", GsiBase, DevNode, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _GSB\n", __func__, AslPath));
      return Status;
    }
  }

  // ASL: Name (_CRS, ResourceTemplate () {})
  Status = AmlCodeGenNameResourceTemplate ("_CRS", DevNode, &CrsNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _CRS\n", __func__, AslPath));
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
              Addr,                                     // AddressMinimum
              Addr + Size - 1,                          // AddressMaximum
              0x0,                                      // AddressTranslation
              Size,                                     // RangeLength
              0,                                        // ResourceSourceIndex
              NULL,                                     // ResourceSource
              AmlAddressRangeMemory,                    // MemoryRangeType
              TRUE,                                     // IsTypeStatic
              CrsNode,
              NULL
              );
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML %a: Failed to append QWordMemory to _CRS\n", __func__, AslPath));
    return Status;
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
AmlDsdtIntcFixup (
  IN CONST  ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE    *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER                 **DsdtFixup
  )
{
  EFI_STATUS                  Status;
  AML_ROOT_NODE_HANDLE        RootNode;
  LIST_ENTRY                  *Entry;
  RISCV_APLIC_INFO            *AplicInfo;
  RISCV_PLIC_INFO             *PlicInfo;

  RootNode = (AML_ROOT_NODE_HANDLE) Private->AcpiDsdtRootNode;
  if (RootNode == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  //
  // Fix up APLIC AML Devices
  //
  BASE_LIST_FOR_EACH (Entry, &Private->AplicInfoList) {
    AplicInfo = LIST_ENTRY_TO_RISCV_APLIC_INFO (Entry);

    Status = AmlWiredIntcDeviceFixup (RootNode, RiscVCpuExtIntcTypeAplic, AplicInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: APLIC %u: Failed to fixup AML Device\n", __func__, AplicInfo->Id));
      goto Out;
    }
  }

  //
  // Fix up PLIC AML Devices
  //
  BASE_LIST_FOR_EACH (Entry, &Private->PlicInfoList) {
    PlicInfo = LIST_ENTRY_TO_RISCV_PLIC_INFO (Entry);

    Status = AmlWiredIntcDeviceFixup (RootNode, RiscVCpuExtIntcTypePlic, PlicInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: PLIC %u: Failed to fixup AML Device\n", __func__, PlicInfo->Id));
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
