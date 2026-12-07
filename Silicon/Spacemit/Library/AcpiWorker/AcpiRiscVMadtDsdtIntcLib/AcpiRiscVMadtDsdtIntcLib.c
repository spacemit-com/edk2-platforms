/** @file
  ACPI worker: generate RISC-V MADT and fix up interrupt controller objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiRiscVMadtDsdtIntcLib.h"

STATIC
EFI_STATUS
EFIAPI
AcpiRiscVMadtDsdtIntcOpGenerateTables (
  IN    ACPI_WORKER     *This,
  OUT   VOID            ***Tables,
  OUT   UINTN           *NumTables
  )
{
  EFI_STATUS                                  Status;
  ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE    *Private;
  UINTN                                       MadtSize;
  VOID                                        *Madt;
  VOID                                        **TableArray;

  if (This == NULL || Tables == NULL || NumTables == NULL) {
    Status = EFI_INVALID_PARAMETER;
    goto ErrOut;
  }

  Private = (ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE *) This->Private;

  MadtSize = 0;
  MadtSize += sizeof (EFI_ACPI_6_6_MULTIPLE_APIC_DESCRIPTION_TABLE_HEADER);
  MadtSize += sizeof (EFI_ACPI_6_6_RINTC_STRUCTURE) * Private->NumCpuIntcInfos;
  if (Private->ImsicInfo != NULL) {
    MadtSize += sizeof (EFI_ACPI_6_6_IMSIC_STRUCTURE);
  }
  MadtSize += sizeof (EFI_ACPI_6_6_APLIC_STRUCTURE) * Private->NumAplicInfos;
  MadtSize += sizeof (EFI_ACPI_6_6_PLIC_STRUCTURE) * Private->NumPlicInfos;

  Madt = AllocateZeroPool (MadtSize);
  if (Madt == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for ACPI MADT\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  Status = MadtConstruct (Madt, MadtSize, Private);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to construct ACPI MADT\n", __func__));
    goto FreeMadt;
  }

  // An array with only one element, which is used to store the pointer to MADT.
  TableArray = AllocateZeroPool (sizeof (VOID *));
  if (TableArray == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for a ACPI table array\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeMadt;
  }
  TableArray[0] = Madt;

  Private->AcpiMadt = TableArray;

  *Tables = TableArray;
  *NumTables = 1;

  return EFI_SUCCESS;

FreeMadt:
  FreePool (Madt);
ErrOut:
  return Status;
}

STATIC
EFI_STATUS
EFIAPI
AcpiRiscVMadtDsdtIntcOpFixupTables (
  IN      ACPI_WORKER     *This,
  IN OUT  LIST_ENTRY      *TableList
  )
{
  EFI_STATUS                                  Status;
  ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE    *Private;
  ACPI_TABLE_LIST_ENTRY                       *DsdtEntry;
  EFI_ACPI_DESCRIPTION_HEADER                 *DsdtFixup;
  VOID                                        *RootNode;

  if (This == NULL || TableList == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE *) This->Private;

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

  Status = AmlDsdtIntcFixup (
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
AcpiRiscVMadtDsdtIntcOpReleaseResources (
  IN    ACPI_WORKER     *This
  )
{
  ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE    *Private;
  VOID                                        *Madt;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE *) This->Private;

  AcpiWorkerAmlReleaseRootNode (&Private->AcpiDsdtRootNode);

  if (Private->AcpiDsdtFixup != NULL) {
    FreePool (Private->AcpiDsdtFixup);
    Private->AcpiDsdtFixup = NULL;
  }

  if (Private->AcpiMadt != NULL) {
    Madt = *(Private->AcpiMadt);
    if (Madt != NULL) {
      // Free memory of MADT.
      FreePool (Madt);
      Madt = NULL;
    }
    // Free memory of the pointer to MADT.
    FreePool (Private->AcpiMadt);
    Private->AcpiMadt = NULL;
  }

  FdtReleaseRiscVIntcInfos (Private);

  return EFI_SUCCESS;
}

STATIC ACPI_WORKER_OPS mAcpiRiscVMadtDsdtIntcWorkerOps = {
  .GenerateTables       = AcpiRiscVMadtDsdtIntcOpGenerateTables,
  .FixupTables          = AcpiRiscVMadtDsdtIntcOpFixupTables,
  .ReleaseResources     = AcpiRiscVMadtDsdtIntcOpReleaseResources,
};

STATIC ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE mAcpiRiscVMadtDsdtIntcWorkerPrivate;

STATIC ACPI_WORKER mAcpiRiscVMadtDsdtIntcWorker = {
  .Name     = "AcpiRiscVMadtDsdtIntc",
  .Ops      = &mAcpiRiscVMadtDsdtIntcWorkerOps,
  .Private  = &mAcpiRiscVMadtDsdtIntcWorkerPrivate,
};

STATIC
EFI_STATUS
GetIntcAslPath (
  IN CONST  CHAR8     *FdtPath,
  IN OUT    UINTN     *AmlNameId,
  IN OUT    CHAR8     *AslPathBuf,
  IN        UINTN     AslPathBufSize
  )
{
  EFI_STATUS      Status;
  CHAR8           *AslPath;
  UINTN           AslPathLen;
  CONST CHAR8     *AslPathPrefix = "\\_SB.";
  UINTN           PrefixLen;
  UINTN           NameId;

  //
  // First try to find the ASL path from the PCD mappings config by FDT path.
  //
  AslPath = (CHAR8 *) AcpiWorkerPcdFindAslPathByFdtPath (FdtPath);
  if (AslPath != NULL) {
    AslPathLen = AsciiStrLen (AslPath);
    if (AslPathLen > AslPathBufSize - 1) {
      DEBUG ((DEBUG_ERROR, "%a: Buffer too small to save the ASL path: %a\n", __func__, AslPath));
      Status = EFI_OUT_OF_RESOURCES;
      goto Out;
    }
    CopyMem (AslPathBuf, AslPath, AslPathLen);
    Status = EFI_SUCCESS;
    goto Out;
  }

  //
  // If we cannot find the ASL path by FDT path, then construct the ASL the path
  // with the AmlNameId.
  //

  PrefixLen = AsciiStrLen (AslPathPrefix);
  AslPathLen = PrefixLen + AML_NAME_SEG_SIZE;
  if (AslPathLen > AslPathBufSize - 1) {
      DEBUG ((DEBUG_ERROR, "%a: Buffer too small to save the ASL path: %a\n", __func__));
      Status = EFI_OUT_OF_RESOURCES;
      goto Out;
  }

  AslPath = AllocateZeroPool (AslPathLen + 1);
  if (AslPath == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for ASL path buffer\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto Out;
  }
  CopyMem (AslPath, AslPathPrefix, PrefixLen);

  NameId = *AmlNameId;
  while (1) {
    Status = AcpiWorkerConstructAmlName (
                ACPI_WORKER_AML_INTC_DEV_NAME_BASE,
                AsciiStrLen (ACPI_WORKER_AML_INTC_DEV_NAME_BASE),
                NameId,
                &AslPath[PrefixLen]
                );
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to construct AML name\n", __func__));
      goto FreeAslPath;
    }

    //
    // Check whether this ASL path exists in the PCD mappings config. If it
    // doesn't exist, we can use it. Otherwise it means that it has been used
    // for another device, and we need to construct another name.
    //
    if (NULL == AcpiWorkerPcdFindFdtPathByAslPath (AslPath)) {
      CopyMem (AslPathBuf, AslPath, AslPathLen + 1);
      // Update AslNameId for the next interrupt controller device to use.
      *AmlNameId = NameId + 1;
      break;
    }

    NameId++;
  }

  Status = EFI_SUCCESS;

FreeAslPath:
  FreePool (AslPath);
Out:
  return Status;
}

STATIC
EFI_STATUS
UpdateIntcAcpiInfos (
  IN OUT    ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE  *Private
  )
{
  EFI_STATUS                Status;
  UINTN                     AmlNameId;
  LIST_ENTRY                *Entry;
  ACPI_WORKER_INTC_INFO     *IntcInfo;
  RISCV_APLIC_INFO          *AplicInfo;
  RISCV_PLIC_INFO           *PlicInfo;

  AmlNameId = 0;

  BASE_LIST_FOR_EACH (Entry, &Private->AplicInfoList) {
    AplicInfo = LIST_ENTRY_TO_RISCV_APLIC_INFO (Entry);

    Status = GetIntcAslPath (AplicInfo->FdtPath,
                             &AmlNameId,
                             AplicInfo->AslPath,
                             INTC_ASL_PATH_BUF_SIZE);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: APLIC %u: Failed to get ASL path\n", __func__, AplicInfo->Id));
      return Status;
    }

    IntcInfo = AcpiWorkerRegisterIntcInfo (AplicInfo->FdtNodeOffset,
                                           AplicInfo->AslPath,
                                           AplicInfo->NumExtIrqSrcs);
    if (IntcInfo == NULL) {
      DEBUG ((
        DEBUG_ERROR,
        "%a: APLIC %u: Failed to register interrupt controller info to ACPI worker\n",
        __func__,
        AplicInfo->Id
        ));
      return EFI_UNSUPPORTED;
    }
    AplicInfo->GsiBase = IntcInfo->GsiBase;
  }

  BASE_LIST_FOR_EACH (Entry, &Private->PlicInfoList) {
    PlicInfo = LIST_ENTRY_TO_RISCV_PLIC_INFO (Entry);

    Status = GetIntcAslPath (PlicInfo->FdtPath,
                             &AmlNameId,
                             PlicInfo->AslPath,
                             INTC_ASL_PATH_BUF_SIZE);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: PLIC %u: Failed to get ASL path\n", __func__, PlicInfo->Id));
      return Status;
    }

    IntcInfo = AcpiWorkerRegisterIntcInfo (PlicInfo->FdtNodeOffset,
                                           PlicInfo->AslPath,
                                           PlicInfo->NumExtIrqSrcs);
    if (IntcInfo == NULL) {
      DEBUG ((DEBUG_ERROR, "%a: PLIC %u: Failed to register intc info to ACPI worker\n",
              __func__, PlicInfo->Id));
      return EFI_UNSUPPORTED;
    }
    PlicInfo->GsiBase = IntcInfo->GsiBase;

    AmlNameId++;
  }

  return EFI_SUCCESS;
}

STATIC
VOID
PrintInfos (
  IN CONST  ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE  *Private
  )
{
  DEBUG_CODE_BEGIN ();
    LIST_ENTRY                *Entry;
    RISCV_CPU_INTC_INFO       *CpuIntcInfo;
    RISCV_IMSIC_INFO          *ImsicInfo;
    RISCV_APLIC_INFO          *AplicInfo;
    RISCV_PLIC_INFO           *PlicInfo;
    UINTN                     Index;
    CONST CHAR8               *Str;

    DEBUG ((DEBUG_INFO, "ACPI worker [AcpiRiscVMadtDsdtIntc] Infos:\n"));

    DEBUG ((DEBUG_INFO, "  Num of CpuIntcInfos: %u\n", Private->NumCpuIntcInfos));
    Index = 0;
    BASE_LIST_FOR_EACH (Entry, &Private->CpuIntcInfoList) {
      CpuIntcInfo = LIST_ENTRY_TO_RISCV_CPU_INTC_INFO (Entry);

      DEBUG ((DEBUG_INFO,
              "    CpuIntcInfo[%u]: HartId: %u, IsEnabled: %d, ExtIntc: ",
              Index,
              CpuIntcInfo->HartId,
              CpuIntcInfo->IsEnabled));
      switch (CpuIntcInfo->ExtIntcType) {
        case RiscVCpuExtIntcTypeImsic:
          DEBUG ((DEBUG_INFO,
                  "IMSIC (Addr: 0x%lx, Size: 0x%lx)\n",
                  CpuIntcInfo->ExtIntcInfo.Imsic.Addr,
                  CpuIntcInfo->ExtIntcInfo.Imsic.Size));
          break;
        case RiscVCpuExtIntcTypeAplic:
          DEBUG ((DEBUG_INFO,
                  "APLIC (AplicId: %u, IdcId: %u)\n",
                  CpuIntcInfo->ExtIntcInfo.Aplic.AplicId,
                  CpuIntcInfo->ExtIntcInfo.Aplic.IdcId));
          break;
        case RiscVCpuExtIntcTypePlic:
          DEBUG ((DEBUG_INFO,
                  "PLIC (PlicId: %u, ContextId: %u)\n",
                  CpuIntcInfo->ExtIntcInfo.Plic.PlicId,
                  CpuIntcInfo->ExtIntcInfo.Plic.ContextId));
          break;
        default:
          DEBUG ((DEBUG_INFO, "(invalid)\n"));
          break;
      }

      Index++;
    }

    ImsicInfo = Private->ImsicInfo;
    if (ImsicInfo != NULL) {
      DEBUG ((DEBUG_INFO, "  ImsicInfo:\n"));

      DEBUG ((DEBUG_INFO, "    NumSupervisorIntIds: %u\n", ImsicInfo->NumSupervisorIntIds));
      DEBUG ((DEBUG_INFO, "    NumGuestIntIds: %u\n", ImsicInfo->NumGuestIntIds));
      DEBUG ((DEBUG_INFO, "    GuestIndexBits: %u\n", ImsicInfo->GuestIndexBits));
      DEBUG ((DEBUG_INFO, "    HartIndexBits: %u\n", ImsicInfo->HartIndexBits));
      DEBUG ((DEBUG_INFO, "    GroupIndexBits: %u\n", ImsicInfo->GroupIndexBits));
      DEBUG ((DEBUG_INFO, "    GroupIndexShift: %u\n", ImsicInfo->GroupIndexShift));

      DEBUG ((DEBUG_INFO, "    NumGroups: %u\n", ImsicInfo->NumGroups));
      for (Index = 0; Index < ImsicInfo->NumGroups; Index++) {
        DEBUG ((DEBUG_INFO,
                "      Group[%u]: Addr: 0x%lx, Size: 0x%lx\n",
                Index,
                ImsicInfo->Groups[Index].Addr,
                ImsicInfo->Groups[Index].Size));
      }
    }

    DEBUG ((DEBUG_INFO, "  Num of AplicInfos: %u\n", Private->NumAplicInfos));
    Index = 0;
    BASE_LIST_FOR_EACH (Entry, &Private->AplicInfoList) {
      AplicInfo = LIST_ENTRY_TO_RISCV_APLIC_INFO (Entry);

      DEBUG ((DEBUG_INFO, "    AplicInfo[%u]:\n", Index));
      DEBUG ((DEBUG_INFO, "      FdtPath: %a\n", AplicInfo->FdtPath));
      DEBUG ((DEBUG_INFO, "      Addr: 0x%lx\n", AplicInfo->Addr));
      DEBUG ((DEBUG_INFO, "      Size: 0x%lx\n", AplicInfo->Size));
      switch (AplicInfo->Mode) {
        case RiscVAplicModeDirectToHart:
          Str = "DirectToHart";
          break;
        case RiscVAplicModeWiredToMsi:
          Str = "WiredToMsi";
          break;
        default:
          Str = "(invalid)";
          break;
      }
      DEBUG ((DEBUG_INFO, "      Mode: %a\n", Str));
      DEBUG ((DEBUG_INFO, "      NumExtIrqSrcs: %u\n", AplicInfo->NumExtIrqSrcs));
      DEBUG ((DEBUG_INFO, "      Id: %u\n", AplicInfo->Id));
      DEBUG ((DEBUG_INFO, "      GsiBase: %u\n", AplicInfo->GsiBase));
      DEBUG ((DEBUG_INFO, "      AslPath: %a\n", AplicInfo->AslPath));
    }

    DEBUG ((DEBUG_INFO, "  Num of PlicInfos: %u\n", Private->NumPlicInfos));
    Index = 0;
    BASE_LIST_FOR_EACH (Entry, &Private->PlicInfoList) {
      PlicInfo = LIST_ENTRY_TO_RISCV_PLIC_INFO (Entry);

      DEBUG ((DEBUG_INFO, "    PlicInfo[%u]:\n", Index));
      DEBUG ((DEBUG_INFO, "      FdtPath: %a\n", PlicInfo->FdtPath));
      DEBUG ((DEBUG_INFO, "      Addr: 0x%lx\n", PlicInfo->Addr));
      DEBUG ((DEBUG_INFO, "      Size: 0x%lx\n", PlicInfo->Size));
      DEBUG ((DEBUG_INFO, "      NumExtIrqSrcs: %u\n", PlicInfo->NumExtIrqSrcs));
      DEBUG ((DEBUG_INFO, "      MaxPriority: %u\n", PlicInfo->MaxPriority));
      DEBUG ((DEBUG_INFO, "      Id: %u\n", PlicInfo->Id));
      DEBUG ((DEBUG_INFO, "      GsiBase: %u\n", PlicInfo->GsiBase));
      DEBUG ((DEBUG_INFO, "      AslPath: %a\n", PlicInfo->AslPath));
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
AcpiRiscVMadtDsdtIntcLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                                  Status;
  ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE    *Private;
  CONST VOID                                  *Fdt;

  Private = mAcpiRiscVMadtDsdtIntcWorker.Private;

  InitializeListHead (&Private->CpuIntcInfoList);
  Private->NumCpuIntcInfos = 0;
  Private->ImsicInfo = NULL;
  InitializeListHead (&Private->AplicInfoList);
  Private->NumAplicInfos = 0;
  InitializeListHead (&Private->PlicInfoList);
  Private->NumPlicInfos = 0;
  Private->AcpiMadt = NULL;
  Private->AcpiDsdtRootNode = NULL;
  Private->AcpiDsdtFixup    = NULL;

  Status = AcpiWorkerRegisterInstance (&mAcpiRiscVMadtDsdtIntcWorker);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to register ACPI worker \"%a\"\n",
            __func__, mAcpiRiscVMadtDsdtIntcWorker.Name));
    goto ErrOut;
  }

  Fdt = AcpiWorkerGetFdtBase ();
  if (Fdt == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get FDT base address\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  Status = FdtGetRiscVIntcInfos (Fdt, Private);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR,
            "%a: Failed to get RISC-V interrupt controller information from FDT\n",
            __func__));
    goto ErrOut;
  }

  Status = UpdateIntcAcpiInfos (Private);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR,
            "%a: Failed to update interrupt controller ACPI information\n",
            __func__));
    goto ReleaseAllInfos;
  }

  PrintInfos (Private);

  return EFI_SUCCESS;

ReleaseAllInfos:
  FdtReleaseRiscVIntcInfos (Private);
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
AcpiRiscVMadtDsdtIntcLibDestructor (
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
  FdtReleaseRiscVIntcInfos (mAcpiRiscVMadtDsdtIntcWorker.Private);

  Status = AcpiWorkerDeregisterInstance (mAcpiRiscVMadtDsdtIntcWorker.Name);
  if (Status != EFI_SUCCESS){
    DEBUG ((DEBUG_ERROR, "%a: Failed to deregister ACPI worker \"%a\"\n",
            __func__, mAcpiRiscVMadtDsdtIntcWorker.Name));
  }

  return EFI_SUCCESS;
}
