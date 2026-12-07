/** @file
  ACPI worker: generate RHCT and fix up CPU objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/AmlLib/AmlLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtHelperLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>

#include <Library/AcpiWorkerPcdConfig.h>
#include "AcpiRhctDsdtCpuLib.h"

STATIC
RISCV_HART_INFO *
FindRiscVHartInfoFromListById (
  IN CONST  LIST_ENTRY    *HartInfoList,
  IN        UINTN         Id
  )
{
  LIST_ENTRY          *Entry;
  RISCV_HART_INFO     *HartInfo;

  BASE_LIST_FOR_EACH (Entry, HartInfoList) {
    HartInfo = LIST_ENTRY_TO_RISCV_HART_INFO (Entry);
    if (HartInfo->Id == Id) {
      return HartInfo;
    }
  }
  return NULL;
}

STATIC
EFI_STATUS
AmlCreateProcessorDevice (
  IN        AML_OBJECT_NODE_HANDLE    ParentNode,
  IN CONST  CHAR8                     *Name,
  IN        UINTN                     Id,
  IN        BOOLEAN                   IsEnabled,
  OUT       AML_OBJECT_NODE_HANDLE    *ProcNode     OPTIONAL
  )
{
  EFI_STATUS                Status;
  AML_OBJECT_NODE_HANDLE    Node;
  UINT32                    StaVal;

  // ASL: Device (xxxx) {}
  Status = AmlCodeGenDevice (Name, ParentNode, &Node);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate Device\n", __func__, Name));
    return Status;
  }

  // ASL: Name (_HID, "ACPI0007")
  Status = AmlCodeGenNameString ("_HID", "ACPI0007", Node, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _HID\n", __func__, Name));
    return Status;
  }

  // ASL: Name (_UID, x)
  Status = AmlCodeGenNameInteger ("_UID", Id, Node, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _UID\n", __func__, Name));
    return Status;
  }

  // ASL:
  //  Method (_STA, 0, Serialized) {
  //    Return (...)
  //  }
  StaVal = IsEnabled ? 0xf : 0x0;
  Status = AmlCodeGenMethodRetInteger ("_STA", StaVal, 0, TRUE, 0, Node, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _STA\n", __func__, Name));
    return Status;
  }

  if (ProcNode != NULL) {
    *ProcNode = Node;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
AmlCreateProcessorContainerDevice (
  IN        AML_NODE_HANDLE           ParentNode,
  IN CONST  CHAR8                     *Name,
  IN        UINTN                     Id,
  OUT       AML_OBJECT_NODE_HANDLE    *ProcContainerNode
  )
{
  EFI_STATUS                Status;
  AML_OBJECT_NODE_HANDLE    Node;

  // ASL: Device (xxxx) {}
  Status = AmlCodeGenDevice (Name, ParentNode, &Node);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate Device\n", __func__, Name));
    return Status;
  }

  // ASL: Name (_HID, "ACPI0010")
  Status = AmlCodeGenNameString ("_HID", "ACPI0010", Node, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _HID\n", __func__, Name));
    return Status;
  }

  // ASL: Name (_UID, x)
  Status = AmlCodeGenNameInteger ("_UID", Id, Node, NULL);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: AML: %a: Failed to generate _UID\n", __func__, Name));
    return Status;
  }

  *ProcContainerNode = Node;

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
AmlCreateCpuTopologyByCpuMapInfoList (
  IN        AML_OBJECT_NODE_HANDLE    ParentNode,
  IN CONST  LIST_ENTRY                *HartInfoList,
  IN CONST  LIST_ENTRY                *CpuMapInfoList,
  IN CONST  AML_OBJECT_NODE_HANDLE    *CpuTplNodes,
  IN        UINTN                     NumCpuTplNodes,
  IN        CHAR8                     *CpuAslPathBuf,
  IN        UINTN                     HierarchyLevel
  )
{
  EFI_STATUS                Status;
  LIST_ENTRY                *Entry;
  FDT_CPU_MAP_INFO          *CpuMapInfo;
  AML_OBJECT_NODE_HANDLE    ProcNode;
  AML_OBJECT_NODE_HANDLE    ProcContainerNode;
  CHAR8                     AmlName[AML_NAME_SEG_SIZE + 1];
  RISCV_HART_INFO           *HartInfo;

  if (5 * (HierarchyLevel + 1) > CPU_ASL_PATH_BUF_SIZE) {
    DEBUG ((DEBUG_ERROR, "%a: CPU_ASL_PATH_BUF_SIZE (%d) too small\n",
            __func__, CPU_ASL_PATH_BUF_SIZE));
    return EFI_OUT_OF_RESOURCES;
  }

  BASE_LIST_FOR_EACH (Entry, CpuMapInfoList) {
    CpuMapInfo = LIST_ENTRY_TO_FDT_CPU_MAP_INFO (Entry);

    if (IsListEmpty (&CpuMapInfo->ChildList)) {
      //
      // This is a leaf, create a Processor Device.
      //
      Status = AcpiWorkerConstructAmlName (
                  ACPI_WORKER_AML_PROCESSOR_DEV_NAME_BASE,
                  AsciiStrLen (ACPI_WORKER_AML_PROCESSOR_DEV_NAME_BASE),
                  CpuMapInfo->Id,
                  AmlName
                  );
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR, "%a: Processor %u: Failed to construct AML name\n",
                __func__, CpuMapInfo->Id));
        return Status;
      }
      Status = AmlCreateProcessorDevice (ParentNode,
                                         AmlName,
                                         CpuMapInfo->Id,
                                         CpuMapInfo->IsEnabled,
                                         &ProcNode);
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR, "%a: Processor %u: Failed to create AML Device\n",
                __func__, CpuMapInfo->Id));
        return Status;
      }

      //
      // Add the CPU template objects into the Processor Device.
      //
      Status = AcpiWorkerAmlAddTemplateObjectsToNode (ProcNode,
                                                      CpuTplNodes,
                                                      NumCpuTplNodes);
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR, "%a: Processor %u: Failed to add template objects\n",
                __func__, CpuMapInfo->Id));
        return Status;
      }

      //
      // Register the CPU information to ACPI worker.
      //
      CopyMem (&CpuAslPathBuf[5 * HierarchyLevel], AmlName, AML_NAME_SEG_SIZE + 1);
      HartInfo = FindRiscVHartInfoFromListById (HartInfoList, CpuMapInfo->Id);
      if (HartInfo == NULL) {
        DEBUG ((DEBUG_ERROR, "%a: Processor %u: Failed to find RISCV_HART_INFO\n",
                __func__, CpuMapInfo->Id));
        return EFI_UNSUPPORTED;
      }
      CopyMem (HartInfo->AslPath, CpuAslPathBuf, CPU_ASL_PATH_BUF_SIZE);
      if (NULL == AcpiWorkerRegisterCpuInfo (CpuMapInfo->Id, HartInfo->AslPath, HartInfo->IsEnabled)) {
        DEBUG ((DEBUG_ERROR,
                "%a: Processor %u: Failed to register CPU information to ACPI worker\n",
                __func__,
                CpuMapInfo->Id));
        return EFI_UNSUPPORTED;
      }

    } else {
      //
      // This is not a leaf, create a Processor Container Device.
      //
      Status = AcpiWorkerConstructAmlName (
                  ACPI_WORKER_AML_PROCESSOR_CONTAINER_DEV_NAME_BASE,
                  AsciiStrLen (ACPI_WORKER_AML_PROCESSOR_CONTAINER_DEV_NAME_BASE),
                  CpuMapInfo->Id,
                  AmlName
                  );
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR,
                "%a: Processor Container %u: Failed to construct AML name\n",
                __func__,
                CpuMapInfo->Id));
        return Status;
      }
      Status = AmlCreateProcessorContainerDevice (
                  ParentNode,
                  AmlName,
                  ACPI_WORKER_AML_PROCESSOR_CONTAINER_UID (CpuMapInfo->HierarchyLevel, CpuMapInfo->Id),
                  &ProcContainerNode
                  );
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR,
                "%a: Processor container %u: Failed to create AML Device\n",
                __func__,
                CpuMapInfo->Id));
        return Status;
      }

      //
      // Recursively continue creating the AML tree.
      //
      CopyMem (&CpuAslPathBuf[5 * HierarchyLevel], AmlName, AML_NAME_SEG_SIZE);
      CpuAslPathBuf[5 * HierarchyLevel + AML_NAME_SEG_SIZE] = '.';
      Status = AmlCreateCpuTopologyByCpuMapInfoList (ProcContainerNode,
                                                     HartInfoList,
                                                     &CpuMapInfo->ChildList,
                                                     CpuTplNodes,
                                                     NumCpuTplNodes,
                                                     CpuAslPathBuf,
                                                     HierarchyLevel + 1);
      if (Status != EFI_SUCCESS) {
        return Status;
      }
    }
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
AmlCreateCpuTopologyByHartInfoList (
  IN        AML_OBJECT_NODE_HANDLE    ParentNode,
  IN CONST  LIST_ENTRY                *HartInfoList,
  IN CONST  AML_OBJECT_NODE_HANDLE    *CpuTplNodes,
  IN        UINTN                     NumCpuTplNodes
  )
{
  EFI_STATUS                Status;
  LIST_ENTRY                *Entry;
  RISCV_HART_INFO           *HartInfo;
  AML_OBJECT_NODE_HANDLE    ProcNode;

  BASE_LIST_FOR_EACH (Entry, HartInfoList) {
    HartInfo = LIST_ENTRY_TO_RISCV_HART_INFO (Entry);

    CopyMem (HartInfo->AslPath, "\\_SB.", 5);
    Status = AcpiWorkerConstructAmlName (
                ACPI_WORKER_AML_PROCESSOR_DEV_NAME_BASE,
                AsciiStrLen (ACPI_WORKER_AML_PROCESSOR_DEV_NAME_BASE),
                HartInfo->Id,
                &HartInfo->AslPath[5]
                );
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Processor %u: Failed to construct AML name\n",
              __func__, HartInfo->Id));
      return Status;
    }

    Status = AmlCreateProcessorDevice (ParentNode,
                                       &HartInfo->AslPath[5],
                                       HartInfo->Id,
                                       HartInfo->IsEnabled,
                                       &ProcNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Processor %u: Failed to create AML Device\n",
              __func__, HartInfo->Id));
      return Status;
    }

    Status = AcpiWorkerAmlAddTemplateObjectsToNode (ProcNode,
                                                    CpuTplNodes,
                                                    NumCpuTplNodes);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Processor %u: Failed to add template objects\n",
              __func__, HartInfo->Id));
      return Status;
    }

    if (NULL == AcpiWorkerRegisterCpuInfo (HartInfo->Id, HartInfo->AslPath, HartInfo->IsEnabled)) {
      DEBUG ((DEBUG_ERROR,
              "%a: Processor %u: Failed to register CPU information to ACPI worker\n",
              __func__,
              HartInfo->Id));
      return EFI_UNSUPPORTED;
    }
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
AmlDsdtCpuFixup (
  IN CONST  ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE     *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER           **DsdtFixup
  )
{
  EFI_STATUS                          Status;
  AML_ROOT_NODE_HANDLE                RootNode;
  AML_OBJECT_NODE_HANDLE              ScopeNode;
  ACPI_WORKER_PCD_TEMPLATE_OBJECTS    *PcdTplObjs;
  AML_OBJECT_NODE_HANDLE              *CpuTplNodes;
  UINTN                               NumCpuTplNodes;
  CHAR8                               CpuAslPathBuf[CPU_ASL_PATH_BUF_SIZE];

  RootNode = (AML_ROOT_NODE_HANDLE) Private->AcpiDsdtRootNode;
  if (RootNode == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // ASL: Scope (\_SB) {}
  Status = AmlCodeGenScope ("\\_SB", RootNode, &ScopeNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to generate \"Scope (\\_SB)\" in DSDT\n", __func__));
    goto Out;
  }

  // Find AML template objects for CPU.
  CpuTplNodes = NULL;
  PcdTplObjs = (ACPI_WORKER_PCD_TEMPLATE_OBJECTS *) PcdGetPtr (PcdAcpiWorkerTemplateObjectsCpu);
  if (PcdTplObjs == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get PcdAcpiWorkerTemplateObjectsCpu\n", __func__));
    Status = EFI_NOT_FOUND;
    goto Out;
  }
  Status = AcpiWorkerAmlGetTemplateObjectNodes (RootNode,
                                                ACPI_WORKER_AML_CPU_TPL_NAMESPACE_PATH,
                                                PcdTplObjs,
                                                &CpuTplNodes,
                                                &NumCpuTplNodes);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to find AML template objects for CPU\n", __func__));
    goto Out;
  }

  // Create AML CPU topology.
  if (Private->CpuMapInfoList != NULL) {
    CopyMem (CpuAslPathBuf, "\\_SB.", 5);

    Status = AmlCreateCpuTopologyByCpuMapInfoList (ScopeNode,
                                                   &Private->RiscVHartInfoList,
                                                   Private->CpuMapInfoList,
                                                   CpuTplNodes,
                                                   NumCpuTplNodes,
                                                   CpuAslPathBuf,
                                                   1);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to generate AML CPU topology by CpuMapInfoList\n", __func__));
      goto FreeCpuTplNodes;
    }
  } else {
    Status = AmlCreateCpuTopologyByHartInfoList (ScopeNode,
                                                 &Private->RiscVHartInfoList,
                                                 CpuTplNodes,
                                                 NumCpuTplNodes);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to generate AML CPU topology by RiscVHartInfoList\n", __func__));
      goto FreeCpuTplNodes;
    }
  }

  // Now the AML CPU template namespace in DSDT is useless, we can remove it.
  Status = AcpiWorkerAmlRemoveTemplateNamespaceNode (RootNode, ACPI_WORKER_AML_CPU_TPL_NAMESPACE_PATH);
  if (Status != EFI_SUCCESS) {
    // Just print an error message without returning errors.
    DEBUG ((DEBUG_ERROR, "%a: Failed to remove AML CPU template namespace in DSDT\n", __func__));
  }

  Status = AmlSerializeDefinitionBlock (RootNode, DsdtFixup);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to serialize DSDT\n", __func__));
    goto FreeCpuTplNodes;
  }

  Status = EFI_SUCCESS;

FreeCpuTplNodes:
  if (CpuTplNodes != NULL) {
    FreePool (CpuTplNodes);
  }
Out:
  return Status;
}
