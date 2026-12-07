/** @file
  ACPI worker: generate RHCT and fix up CPU objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtHelperLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiRhctDsdtCpuLib.h"

STATIC
VOID
PrintCpuMapInfos (
  IN CONST  LIST_ENTRY    *CpuMapInfoList,
  IN        UINTN         HierarchyLevel
  )
{
  DEBUG_CODE_BEGIN ();
    LIST_ENTRY          *Entry;
    FDT_CPU_MAP_INFO    *CpuMapInfo;
    UINTN               Index;
    CONST CHAR8         *TypeStr;

    BASE_LIST_FOR_EACH (Entry, CpuMapInfoList) {
      CpuMapInfo = LIST_ENTRY_TO_FDT_CPU_MAP_INFO (Entry);

      switch (CpuMapInfo->HierarchyType) {
        case FdtCpuMapHierarchyTypeSocket:
          TypeStr = "Socket";
          break;
        case FdtCpuMapHierarchyTypeCluster:
          TypeStr = "Cluster";
          break;
        case FdtCpuMapHierarchyTypeCore:
          TypeStr = "Core";
          break;
        case FdtCpuMapHierarchyTypeThread:
          TypeStr = "Thread";
          break;
        default:
          TypeStr = "UNKNOWN";
          break;
      }

      for (Index = 0; Index < HierarchyLevel; Index++) {
        DEBUG ((DEBUG_INFO, "  "));
      }

      DEBUG ((DEBUG_INFO, "    %a [%u]: HierarchyLevel: %u, IsEnabled: %d\n",
              TypeStr, CpuMapInfo->Id, CpuMapInfo->HierarchyLevel, CpuMapInfo->IsEnabled));

      if (!IsListEmpty (&CpuMapInfo->ChildList)) {
        PrintCpuMapInfos (&CpuMapInfo->ChildList, HierarchyLevel + 1);
      }
    }
  DEBUG_CODE_END ();
}

STATIC
VOID
PrintInfos (
  IN CONST  ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE   *Private
  )
{
  DEBUG_CODE_BEGIN ();
    LIST_ENTRY                *Entry;
    RISCV_ISA_STRING_INFO     *IsaStrInfo;
    RISCV_CMO_INFO            *CmoInfo;
    RISCV_MMU_INFO            *MmuInfo;
    RISCV_HART_INFO           *HartInfo;
    UINTN                     Index;

    DEBUG ((DEBUG_INFO, "ACPI worker [AcpiRhctDsdtCpu] Infos:\n"));

    DEBUG ((DEBUG_INFO, "  TimeBaseFreq: %u\n", Private->TimeBaseFreq));

    DEBUG ((DEBUG_INFO, "  Num of IsaStrInfos: %u\n", Private->NumRiscVIsaStrInfos));
    Index = 0;
    BASE_LIST_FOR_EACH (Entry, &Private->RiscVIsaStrInfoList) {
      IsaStrInfo = LIST_ENTRY_TO_RISCV_ISA_STRING_INFO (Entry);

      DEBUG ((DEBUG_INFO, "    IsaStrInfo[%u] (0x%p):\n", Index, IsaStrInfo));
      DEBUG ((DEBUG_INFO, "      IsaStr: %a\n", IsaStrInfo->IsaStr));

      Index++;
    }

    DEBUG ((DEBUG_INFO, "  Num of CmoInfos: %u\n", Private->NumRiscVCmoInfos));
    Index = 0;
    BASE_LIST_FOR_EACH (Entry, &Private->RiscVCmoInfoList) {
      CmoInfo = LIST_ENTRY_TO_RISCV_CMO_INFO (Entry);

      DEBUG ((DEBUG_INFO, "    CmoInfo[%u] (0x%p):\n", Index, CmoInfo));
      DEBUG ((DEBUG_INFO, "      CbomBlockSize: %u\n", CmoInfo->CbomBlockSize));
      DEBUG ((DEBUG_INFO, "      CbopBlockSize: %u\n", CmoInfo->CbopBlockSize));
      DEBUG ((DEBUG_INFO, "      CbozBlockSize: %u\n", CmoInfo->CbozBlockSize));

      Index++;
    }

    DEBUG ((DEBUG_INFO, "  Num of MmuInfos: %u\n", Private->NumRiscVMmuInfos));
    Index = 0;
    BASE_LIST_FOR_EACH (Entry, &Private->RiscVMmuInfoList) {
      MmuInfo = LIST_ENTRY_TO_RISCV_MMU_INFO (Entry);

      DEBUG ((DEBUG_INFO, "    MmuInfo[%u] (0x%p):\n", Index, MmuInfo));
      DEBUG ((DEBUG_INFO, "      MmuType: %d\n", MmuInfo->MmuType));

      Index++;
    }

    DEBUG ((DEBUG_INFO, "  Num of HartInfos: %u\n", Private->NumRiscVHartInfos));
    Index = 0;
    BASE_LIST_FOR_EACH (Entry, &Private->RiscVHartInfoList) {
      HartInfo = LIST_ENTRY_TO_RISCV_HART_INFO (Entry);

      DEBUG ((DEBUG_INFO, "    HartInfo[%u] (0x%p):\n", Index, HartInfo));
      DEBUG ((DEBUG_INFO, "      Id: %u\n", HartInfo->Id));
      DEBUG ((DEBUG_INFO, "      NumValidInfos: %u\n", HartInfo->NumValidInfos));
      DEBUG ((DEBUG_INFO, "      IsaStrInfo: 0x%p\n", HartInfo->IsaStrInfo));
      DEBUG ((DEBUG_INFO, "      CmoInfo: 0x%p\n", HartInfo->CmoInfo));
      DEBUG ((DEBUG_INFO, "      MmuInfo: 0x%p\n", HartInfo->MmuInfo));
      DEBUG ((DEBUG_INFO, "      IsEnabled: %d\n", HartInfo->IsEnabled));

      Index++;
    }

    if (Private->CpuMapInfoList != NULL) {
      DEBUG ((DEBUG_INFO, "  CPU map:\n"));
      PrintCpuMapInfos (Private->CpuMapInfoList, 0);
    }
  DEBUG_CODE_END ();
}

STATIC
EFI_STATUS
EFIAPI
AcpiRhctDsdtCpuOpGenerateTables (
  IN    ACPI_WORKER     *This,
  OUT   VOID            ***Tables,
  OUT   UINTN           *NumTables
  )
{
  EFI_STATUS                            Status;
  ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE     *Private;
  UINTN                                 NumNodes;
  RHCT_NODE_HELPER                      *NodeHelpers;
  UINTN                                 Index;
  UINTN                                 RhctSize;
  VOID                                  *Rhct;
  VOID                                  **TableArray;

  if (This == NULL || Tables == NULL || NumTables == NULL) {
    Status = EFI_INVALID_PARAMETER;
    goto ErrOut;
  }

  Private = (ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE *) This->Private;

  // RHCT should have at least one ISA String node and at least one MMU node.
  if (Private->NumRiscVIsaStrInfos < 1 || Private->NumRiscVMmuInfos < 1) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Invalid number of ISA String nodes or MMU nodes "
      "(ISA String nodes: %u, MMU nodes: %u, CMO nodes: %u)\n",
      __func__,
      Private->NumRiscVIsaStrInfos,
      Private->NumRiscVMmuInfos,
      Private->NumRiscVCmoInfos
      ));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  NumNodes = Private->NumRiscVIsaStrInfos +
             Private->NumRiscVCmoInfos +
             Private->NumRiscVMmuInfos +
             Private->NumRiscVHartInfos;

  NodeHelpers = AllocateZeroPool (sizeof (RHCT_NODE_HELPER) * NumNodes);
  if (NodeHelpers == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RHCT_NODE_HELPER\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  RhctFillNodeHelpersWithInfos (NodeHelpers, NumNodes, Private);

  RhctSize = 0;
  RhctSize += sizeof (EFI_ACPI_6_6_RISCV_HART_CAPABILITIES_TABLE);
  for (Index = 0; Index < NumNodes; Index++) {
    RhctSize += NodeHelpers[Index].Size;
  }
  Rhct = AllocateZeroPool (RhctSize);
  if (Rhct == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for ACPI RHCT\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeNodeHelpers;
  }

  Status = RhctConstruct (Rhct, RhctSize, Private, NodeHelpers);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to construct ACPI RHCT\n", __func__));
    goto FreeRhct;
  }

  // An array with only one element, which is used to store the pointer to RHCT.
  TableArray = AllocateZeroPool (sizeof (VOID *));
  if (TableArray == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for a ACPI table array\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeRhct;
  }
  TableArray[0] = Rhct;

  Private->AcpiRhct = TableArray;

  *Tables = TableArray;
  *NumTables = 1;

  // Not need the NodeHelpers buffer anymore, free it.
  FreePool (NodeHelpers);

  return EFI_SUCCESS;

FreeRhct:
  FreePool (Rhct);
FreeNodeHelpers:
  FreePool (NodeHelpers);
ErrOut:
  return Status;
}

/**
  This function will create the topology of CPU Device objects in DSDT similar
  to the following:

    Scope (_SB) {
      Device (CL00) {
        Name (_HID, "ACPI0010")
        Name (_UID, 0)

        Device (CP00) {
          Name (_HID, "ACPI0007")
          Name (_UID, 0)
        } // Device (CP00)

        Device (CP01) {
          Name (_HID, "ACPI0007")
          Name (_UID, 1)
        } // Device (CP01)

        ...
      } // Device (CL00)

      Device (CL01) {
        ...
      } // Device (CL01)
      ...
    } // Scope (_SB)

  In addition, if the objects specified by PcdAcpiWorkerTemplateObjectsCpu exist
  in the namespace ACPI_WORKER_AML_CPU_TPL_NAMESPACE_PATH (\TPL.CPU), they will
  be cloned and attached to each Processor Device object (ACPI0007).

  For example, if we specify "_LPI" in PcdAcpiWorkerTemplateObjectsCpu:

    gSpacemitTokenSpaceGuid.PcdAcpiWorkerTemplateObjectsCpu.Num|1
    gSpacemitTokenSpaceGuid.PcdAcpiWorkerTemplateObjectsCpu.Data[0].Name|{"_LPI"}

  then after this function is run, the ASL code:

    Scope (\TPL.CPU) {
      Name (_LPI, Package () { ... })
    }

    Scope (\_SB) {
      Device (CL00) {
        Name (_HID, "ACPI0010")
        Name (_UID, 0)

        Device (CP00) {
          Name (_HID, "ACPI0007")
          Name (_UID, 0)
        } // Device (CP00)

        Device (CP01) {
          Name (_HID, "ACPI0007")
          Name (_UID, 1)
        } // Device (CP01)
        ...
      } // Device (CL00)
    }

  will become:

    Scope (\_SB) {
      Device (CL00) {
        Name (_HID, "ACPI0010")
        Name (_UID, 0)

        Device (CP00) {
          Name (_HID, "ACPI0007")
          Name (_UID, 0)
          Name (_LPI, Package () { ... })     // cloned from \TPL.CPU
        } // Device (CP00)

        Device (CP01) {
          Name (_HID, "ACPI0007")
          Name (_UID, 1)
          Name (_LPI, Package () { ... })     // cloned from \TPL.CPU
        } // Device (CP01)
        ...
      } // Device (CL00)
    }

**/
STATIC
EFI_STATUS
EFIAPI
AcpiRhctDsdtCpuOpFixupTables (
  IN      ACPI_WORKER     *This,
  IN OUT  LIST_ENTRY      *TableList
  )
{
  EFI_STATUS                            Status;
  ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE     *Private;
  ACPI_TABLE_LIST_ENTRY                 *DsdtEntry;
  EFI_ACPI_DESCRIPTION_HEADER           *DsdtFixup;
  VOID                                  *RootNode;

  if (This == NULL || TableList == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE *) This->Private;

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

  Status = AmlDsdtCpuFixup (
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
AcpiRhctDsdtCpuOpReleaseResources (
  IN    ACPI_WORKER     *This
  )
{
  ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE   *Private;
  VOID                                *Rhct;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE *) This->Private;

  AcpiWorkerAmlReleaseRootNode (&Private->AcpiDsdtRootNode);

  if (Private->AcpiDsdtFixup != NULL) {
    FreePool (Private->AcpiDsdtFixup);
    Private->AcpiDsdtFixup = NULL;
  }

  if (Private->AcpiRhct != NULL) {
    Rhct = *(Private->AcpiRhct);
    if (Rhct != NULL) {
      // Free memory of RHCT.
      FreePool (Rhct);
      Rhct = NULL;
    }
    // Free memory of the pointer to RHCT.
    FreePool (Private->AcpiRhct);
    Private->AcpiRhct = NULL;
  }

  FdtReleaseRiscVCpuInfos (Private);

  return EFI_SUCCESS;
}

STATIC ACPI_WORKER_OPS mAcpiRhctDsdtCpuWorkerOps = {
  .GenerateTables       = AcpiRhctDsdtCpuOpGenerateTables,
  .FixupTables          = AcpiRhctDsdtCpuOpFixupTables,
  .ReleaseResources     = AcpiRhctDsdtCpuOpReleaseResources,
};

STATIC ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE mAcpiRhctDsdtCpuWorkerPrivate;

STATIC ACPI_WORKER mAcpiRhctDsdtCpuWorker = {
  .Name     = "AcpiRhctDsdtCpu",
  .Ops      = &mAcpiRhctDsdtCpuWorkerOps,
  .Private  = &mAcpiRhctDsdtCpuWorkerPrivate,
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
AcpiRhctDsdtCpuLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                          Status;
  ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE   *Private;
  CONST VOID                          *Fdt;

  Private = mAcpiRhctDsdtCpuWorker.Private;

  InitializeListHead (&Private->RiscVHartInfoList);
  Private->NumRiscVHartInfos = 0;
  InitializeListHead (&Private->RiscVIsaStrInfoList);
  Private->NumRiscVIsaStrInfos = 0;
  InitializeListHead (&Private->RiscVCmoInfoList);
  Private->NumRiscVCmoInfos = 0;
  InitializeListHead (&Private->RiscVMmuInfoList);
  Private->NumRiscVMmuInfos = 0;
  Private->CpuMapInfoList = NULL;
  Private->AcpiRhct = NULL;
  Private->AcpiDsdtRootNode = NULL;
  Private->AcpiDsdtFixup    = NULL;

  Status = AcpiWorkerRegisterInstance (&mAcpiRhctDsdtCpuWorker);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to register ACPI worker \"%a\"\n",
            __func__, mAcpiRhctDsdtCpuWorker.Name));
    goto ErrOut;
  }

  Fdt = AcpiWorkerGetFdtBase ();
  if (Fdt == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get FDT base address\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  Status = FdtGetRiscVCpuInfos (Fdt, Private);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get hart information from FDT\n", __func__));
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
AcpiRhctDsdtCpuLibDestructor (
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
  FdtReleaseRiscVCpuInfos (mAcpiRhctDsdtCpuWorker.Private);

  Status = AcpiWorkerDeregisterInstance (mAcpiRhctDsdtCpuWorker.Name);
  if (Status != EFI_SUCCESS){
    DEBUG ((DEBUG_ERROR, "%a: Failed to deregister ACPI worker \"%a\"\n",
            __func__, mAcpiRhctDsdtCpuWorker.Name));
  }

  return EFI_SUCCESS;
}
