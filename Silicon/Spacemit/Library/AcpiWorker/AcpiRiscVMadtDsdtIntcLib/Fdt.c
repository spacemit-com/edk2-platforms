/** @file
  ACPI worker: generate RISC-V MADT and fix up interrupt controller objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <BitOps.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtHelperLib.h>
#include <Library/FdtLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiRiscVMadtDsdtIntcLib.h"

STATIC CONST CHAR8 *mFdtPlicCompStrs[] = {
  "andestech,nceplic100",
  "sifive,plic-1.0.0",
  "thead,c900-plic",
  "riscv,plic0",
};

#define NUM_FDT_PLIC_COMP_STRS  (sizeof (mFdtPlicCompStrs) / sizeof (CONST CHAR8 *))

STATIC
BOOLEAN
IsPlicByCompStrList (
  IN CONST  CHAR8   *CompStrList,
  IN        INT32   ListLen
  )
{
  UINTN   Index;

  for (Index = 0; Index < NUM_FDT_PLIC_COMP_STRS; Index++) {
    if (1 == FdtStringListContains (CompStrList, ListLen, mFdtPlicCompStrs[Index])) {
      return TRUE;
    }
  }
  return FALSE;
}

STATIC
VOID
FdtReleaseTargetCpuIntcInfos (
  IN OUT    RISCV_CPU_INTC_INFO   **CpuIntcInfos,
  IN        UINTN                 NumCpuIntcInfos
  )
{
  UINTN   Index;

  for (Index = 0; Index < NumCpuIntcInfos; Index++) {
    if (CpuIntcInfos[Index] != NULL) {
      FreePool (CpuIntcInfos[Index]);
      CpuIntcInfos[Index] = NULL;
    }
  }
  FreePool (CpuIntcInfos);
}

STATIC
EFI_STATUS
FdtGetTargetCpuIntcInfos (
  IN CONST  VOID                      *Fdt,
  IN        INT32                     NodeOffset,
  IN        RISCV_CPU_EXT_INTC_TYPE   ExtIntcType,
  OUT       RISCV_CPU_INTC_INFO       ***CpuIntcInfos,
  OUT       UINTN                     *NumCpuIntcInfos
  )
{
  EFI_STATUS              Status;
  CONST UINT32            *Prop;
  INT32                   Len;
  UINTN                   NumInfos;
  RISCV_CPU_INTC_INFO     **Infos;
  RISCV_CPU_INTC_INFO     *Info;
  UINTN                   Index;
  UINT32                  Phandle;
  INT32                   CpuIntcNodeOffset;
  INT32                   CpuNodeOffset;
  UINT64                  HartId;

  Prop = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "interrupts-extended", &Len);
  if (Prop == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: \"interrupts-extended\" not found in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_NOT_FOUND;
    goto ErrOut;
  }

  //
  // "#interrupt-cells" of cpu-intc is always 1, so each entry of
  // "interrupts-extended" to cpu-intc is always in the format "<&cpu-intc X>"
  // with two UINT32 values.
  //
  NumInfos = Len / (sizeof (UINT32) * 2);
  if (NumInfos == 0) {
    DEBUG ((DEBUG_ERROR, "%a: Invalid length of \"interrupts-extended\" in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  Infos = AllocateZeroPool (sizeof (RISCV_CPU_INTC_INFO *) * NumInfos);
  if (Infos == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for pointers to RISCV_CPU_INTC_INFO\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  for (Index = 0; Index < NumInfos; Index++) {
    Info = AllocateZeroPool (sizeof (RISCV_CPU_INTC_INFO));
    if (Info == NULL) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_CPU_INTC_INFO\n", __func__));
      Status = EFI_OUT_OF_RESOURCES;
      goto ReleaseCpuIntcInfos;
    }
    Infos[Index] = Info;

    Phandle = Fdt32ToCpu (*(Prop + 2 * Index));

    CpuIntcNodeOffset = FdtNodeOffsetByPhandle (Fdt, Phandle);
    if (CpuIntcNodeOffset < 0) {
      DEBUG ((DEBUG_ERROR, "%a: Invalid phandle %u to cpu-intc in FDT %a\n",
            __func__, Index, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
      Status = EFI_UNSUPPORTED;
      goto ReleaseCpuIntcInfos;
    }
    CpuNodeOffset = FdtParentOffset (Fdt, CpuIntcNodeOffset);
    if (CpuNodeOffset < 0) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to get parent cpu node of cpu-intc %a\n",
            __func__, FdtGetName ((VOID *) Fdt, CpuIntcNodeOffset, NULL)));
      Status = EFI_UNSUPPORTED;
      goto ReleaseCpuIntcInfos;
    }

    Status = FdtGetNodeAddrSize (Fdt, CpuNodeOffset, 0, &HartId, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Invalid \"reg\" in FDT %a\n",
              __func__, FdtGetName ((VOID *) Fdt, CpuNodeOffset, NULL)));
      Status = EFI_UNSUPPORTED;
      goto ReleaseCpuIntcInfos;
    }

    Info->HartId = HartId;
    Info->IsEnabled = FdtNodeIsEnabled (Fdt, CpuNodeOffset);
    Info->ExtIntcType = ExtIntcType;
  }

  *CpuIntcInfos = Infos;
  *NumCpuIntcInfos = NumInfos;

  return EFI_SUCCESS;

ReleaseCpuIntcInfos:
  FdtReleaseTargetCpuIntcInfos (Infos, NumInfos);
ErrOut:
  return Status;
}

STATIC
RISCV_CPU_INTC_INFO *
FindCpuIntcInfoFromList (
  IN CONST  LIST_ENTRY    *CpuIntcInfoList,
  IN        UINTN         HartId
  )
{
  LIST_ENTRY            *Entry;
  RISCV_CPU_INTC_INFO   *Info;

  BASE_LIST_FOR_EACH (Entry, CpuIntcInfoList) {
    Info = LIST_ENTRY_TO_RISCV_CPU_INTC_INFO (Entry);

    if (Info->HartId == HartId) {
      return Info;
    }
  }

  return NULL;
}

STATIC
EFI_STATUS
InsertCpuIntcInfosToList (
  IN        RISCV_CPU_INTC_INFO   **CpuIntcInfos,
  IN        UINTN                 NumCpuIntcInfos,
  IN OUT    LIST_ENTRY            *CpuIntcInfoList,
  IN OUT    UINTN                 *NumInfosInList
  )
{
  UINTN                   Index;
  RISCV_CPU_INTC_INFO     *Info;

  for (Index = 0; Index < NumCpuIntcInfos; Index++) {
    Info = CpuIntcInfos[Index];

    //
    // Normally, on one privileged level, one hart can only be connected to one
    // external interrupt controller, so the CpuIntcInfo of each hart can only
    // be inserted to the CpuIntcInfoList once.
    //
    if (NULL != FindCpuIntcInfoFromList (CpuIntcInfoList, Info->HartId)) {
      DEBUG ((
        DEBUG_ERROR,
        "%a: Hart %u is connected to more than one external interrupt controller, not supported\n",
        __func__,
        Info->HartId
        ));
      return EFI_UNSUPPORTED;
    }

    InsertTailList (CpuIntcInfoList, &Info->Link);
    (*NumInfosInList)++;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
FdtGetNumImsicGroups (
  IN CONST  VOID      *Fdt,
  IN        INT32     NodeOffset,
  OUT       UINTN     *NumGroups
  )
{
  INT32           ParentOffset;
  INT32           AddrCells;
  INT32           SizeCells;
  CONST UINT32    *Prop;
  INT32           Len;
  UINTN           Num;

  ParentOffset = FdtParentOffset (Fdt, NodeOffset);
  if (ParentOffset < 0) {
    return EFI_UNSUPPORTED;
  }

  AddrCells = FdtAddressCells (Fdt, ParentOffset);
  if (AddrCells < 1) {
    return EFI_UNSUPPORTED;
  }
  SizeCells = FdtSizeCells (Fdt, ParentOffset);
  if (SizeCells < 1) {
    return EFI_UNSUPPORTED;
  }

  Prop = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "reg", &Len);
  if (Prop == NULL) {
    return EFI_NOT_FOUND;
  }

  Num = Len / (sizeof (UINT32) * (AddrCells + SizeCells));
  if (Num == 0) {
    return EFI_UNSUPPORTED;
  }

  *NumGroups = Num;

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
UpdateCpuExtIntcInfosImsic (
  IN OUT    RISCV_IMSIC_INFO   *ImsicInfo
  )
{
  UINTN                     IntcIndex;
  RISCV_CPU_EXT_INTC_INFO   *ExtIntcInfo;
  UINT64                    Size;
  UINT64                    Offset;
  UINTN                     GroupIndex;
  RISCV_IMSIC_GROUP         *Group;

  // Size of the IMSIC interrupt file region of each hart.
  Size = BIT (ImsicInfo->GuestIndexBits) * SIZE_4KB;

  for (IntcIndex = 0; IntcIndex < ImsicInfo->NumTargetCpuIntcs; IntcIndex++) {
    ExtIntcInfo = &ImsicInfo->TargetCpuIntcs[IntcIndex]->ExtIntcInfo;

    Offset = Size * IntcIndex;

    for (GroupIndex = 0; GroupIndex < ImsicInfo->NumGroups; GroupIndex++) {
      Group = &ImsicInfo->Groups[GroupIndex];

      if (Offset < Group->Size) {
        // The IMSIC region of this hart locates in this group, break.
        break;
      }

      // The group size got from FDT may be not aligned, align it.
      Offset -= ALIGN_VALUE (Group->Size, Size);
    }
    if (GroupIndex >= ImsicInfo->NumGroups) {
      DEBUG ((DEBUG_ERROR, "%a: IMSIC region of TargetCpuIntcs[%u] not found\n", __func__, IntcIndex));
      return EFI_NOT_FOUND;
    }

    ExtIntcInfo->Imsic.Addr = Group->Addr + Offset;
    ExtIntcInfo->Imsic.Size = Size;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
FdtGetImsicInfo (
  IN CONST  VOID                *Fdt,
  IN        INT32               NodeOffset,
  OUT       RISCV_IMSIC_INFO    **ImsicInfo
  )
{
  EFI_STATUS            Status;
  RISCV_IMSIC_INFO      *Info;
  UINTN                 NumGroups;
  UINTN                 Index;
  UINT64                Addr;
  UINT64                Size;
  CONST UINT32          *Val;
  INT32                 Len;

  Info = AllocateZeroPool (sizeof (RISCV_IMSIC_INFO));
  if (Info == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_IMSIC_INFO\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  Info->FdtNodeOffset = NodeOffset;

  //
  // Get address and size of each IMSIC group from "reg" property.
  //
  Status = FdtGetNumImsicGroups (Fdt, NodeOffset, &NumGroups);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get number of IMSIC groups in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    goto FreeImsicInfo;
  }
  Info->Groups = AllocateZeroPool (sizeof (RISCV_IMSIC_GROUP) * NumGroups);
  if (Info->Groups == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_IMSIC_GROUPs\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeImsicInfo;
  }
  for (Index = 0; Index < NumGroups; Index++) {
    Status = FdtGetNodeAddrSize (Fdt, NodeOffset, Index, &Addr, &Size);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR,
              "%a: Failed to get address and size of IMSIC group %u in FDT %a\n",
              __func__,
              Index,
              FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
      goto FreeImsicGroups;
    }
    Info->Groups[Index].Addr = Addr;
    Info->Groups[Index].Size = Size;
  }
  Info->NumGroups = NumGroups;

  //
  // Get target cpu-intc information from "interrupts-extended" property.
  //
  Status = FdtGetTargetCpuIntcInfos (Fdt,
                                     NodeOffset,
                                     RiscVCpuExtIntcTypeImsic,
                                     &Info->TargetCpuIntcs,
                                     &Info->NumTargetCpuIntcs);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get target cpu-intc info in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    goto FreeImsicGroups;
  }

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "riscv,num-ids", &Len);
  if (Val == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: \"riscv,num-ids\" not found in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_UNSUPPORTED;
    goto FreeTargetCpuIntcs;
  }
  Info->NumSupervisorIntIds = Fdt32ToCpu (*Val);

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "riscv,num-guest-ids", &Len);
  if (Val != NULL && Len > 0) {
    Info->NumGuestIntIds = Fdt32ToCpu (*Val);
  } else {
    Info->NumGuestIntIds = Info->NumSupervisorIntIds;
  }

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "riscv,guest-index-bits", &Len);
  if (Val != NULL && Len > 0) {
    Info->GuestIndexBits = Fdt32ToCpu (*Val);
  } else {
    Info->GuestIndexBits = 0;
  }

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "riscv,hart-index-bits", &Len);
  if (Val != NULL && Len > 0) {
    Info->HartIndexBits = Fdt32ToCpu (*Val);
  } else {
    Info->HartIndexBits = Fls64 ((UINT64) Info->NumTargetCpuIntcs) - 1;
    if (BIT_ULL (Info->HartIndexBits) < Info->NumTargetCpuIntcs) {
      Info->HartIndexBits++;
    }
  }

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "riscv,group-index-bits", &Len);
  if (Val != NULL && Len > 0) {
    Info->GroupIndexBits = Fdt32ToCpu (*Val);
  } else {
    Info->GroupIndexBits = 0;
  }

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "riscv,group-index-shift", &Len);
  if (Val != NULL && Len > 0) {
    Info->GroupIndexShift = Fdt32ToCpu (*Val);
  } else {
    Info->GroupIndexShift = 24;
  }

  //
  // Update the IMSIC info of target harts.
  //
  Status = UpdateCpuExtIntcInfosImsic (Info);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to update IMSIC infos of target harts\n", __func__));
    goto FreeTargetCpuIntcs;
  }

  *ImsicInfo = Info;

  return EFI_SUCCESS;

FreeTargetCpuIntcs:
  FdtReleaseTargetCpuIntcInfos (Info->TargetCpuIntcs, Info->NumTargetCpuIntcs);
FreeImsicGroups:
  FreePool (Info->Groups);
FreeImsicInfo:
  FreePool (Info);
ErrOut:
  return Status;
}

STATIC
EFI_STATUS
UpdateCpuExtIntcInfosAplic (
  IN OUT    RISCV_APLIC_INFO    *AplicInfo
  )
{
  UINTN                       Index;
  RISCV_CPU_EXT_INTC_INFO     *ExtIntcInfo;

  for (Index = 0; Index < AplicInfo->NumTargetCpuIntcs; Index++) {
    ExtIntcInfo = &AplicInfo->TargetCpuIntcs[Index]->ExtIntcInfo;

    ExtIntcInfo->Aplic.AplicId = AplicInfo->Id;
    ExtIntcInfo->Aplic.IdcId = Index;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
FdtGetAplicInfo (
  IN CONST  VOID                *Fdt,
  IN        INT32               NodeOffset,
  IN        UINTN               AplicId,
  OUT       RISCV_APLIC_INFO    **AplicInfo
  )
{
  EFI_STATUS          Status;
  RISCV_APLIC_INFO    *Info;
  INT32               FdtErr;
  CONST UINT32        *Val;
  INT32               Len;
  UINT64              Addr;
  UINT64              Size;

  Info = AllocateZeroPool (sizeof (RISCV_APLIC_INFO));
  if (Info == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_APLIC_INFO\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  Info->FdtNodeOffset = NodeOffset;
  Info->Id = AplicId;

  FdtErr = FdtGetPath ((VOID *) Fdt, NodeOffset, Info->FdtPath, FDT_PATH_BUF_SIZE);
  if (FdtErr == -FDT_ERR_NOSPACE) {
    DEBUG ((DEBUG_ERROR, "%a: Buffer too small to save the FDT path\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeAplicInfo;
  } else if (FdtErr < 0) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get FDT path\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto FreeAplicInfo;
  }

  Status = FdtGetNodeAddrSize (Fdt, NodeOffset, 0, &Addr, &Size);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get address and size of APLIC in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    goto FreeAplicInfo;
  }
  Info->Addr = Addr;
  Info->Size = Size;

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "riscv,num-sources", &Len);
  if (Val == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: \"riscv,num-sources\" not found in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_UNSUPPORTED;
    goto FreeAplicInfo;
  }
  Info->NumExtIrqSrcs = Fdt32ToCpu (*Val);

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "msi-parent", &Len);
  if (Val != NULL && Len > 0) {
    Info->Mode = RiscVAplicModeWiredToMsi;
  } else {
    Info->Mode = RiscVAplicModeDirectToHart;

    Status = FdtGetTargetCpuIntcInfos (Fdt,
                                       NodeOffset,
                                       RiscVCpuExtIntcTypeAplic,
                                       &Info->TargetCpuIntcs,
                                       &Info->NumTargetCpuIntcs);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to get target cpu-intc info in FDT %a\n",
              __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
      goto FreeAplicInfo;
    }

    Status = UpdateCpuExtIntcInfosAplic (Info);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to update APLIC infos of target harts\n", __func__));
      goto FreeTargetCpuIntcs;
    }
  }

  *AplicInfo = Info;

  return EFI_SUCCESS;

FreeTargetCpuIntcs:
  FdtReleaseTargetCpuIntcInfos (Info->TargetCpuIntcs, Info->NumTargetCpuIntcs);
FreeAplicInfo:
  FreePool (Info);
ErrOut:
  return Status;
}

STATIC
EFI_STATUS
UpdateCpuExtIntcInfosPlic (
  IN OUT    RISCV_PLIC_INFO     *PlicInfo
  )
{
  UINTN                     Index;
  RISCV_CPU_EXT_INTC_INFO   *ExtIntcInfo;

  for (Index = 0; Index < PlicInfo->NumTargetCpuIntcs; Index++) {
    ExtIntcInfo = &PlicInfo->TargetCpuIntcs[Index]->ExtIntcInfo;

    ExtIntcInfo->Plic.PlicId = PlicInfo->Id;
    ExtIntcInfo->Plic.ContextId = Index;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
FdtGetPlicInfo (
  IN CONST  VOID                *Fdt,
  IN        INT32               NodeOffset,
  IN        UINTN               PlicId,
  OUT       RISCV_PLIC_INFO     **PlicInfo
  )
{
  EFI_STATUS          Status;
  RISCV_PLIC_INFO     *Info;
  INT32               FdtErr;
  CONST UINT32        *Val;
  INT32               Len;
  UINT64              Addr;
  UINT64              Size;

  Info = AllocateZeroPool (sizeof (RISCV_PLIC_INFO));
  if (Info == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_PLIC_INFO\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  Info->FdtNodeOffset = NodeOffset;
  Info->Id = PlicId;

  FdtErr = FdtGetPath ((VOID *) Fdt, NodeOffset, Info->FdtPath, FDT_PATH_BUF_SIZE);
  if (FdtErr == -FDT_ERR_NOSPACE) {
    DEBUG ((DEBUG_ERROR, "%a: Buffer too small to save the FDT path\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreePlicInfo;
  } else if (FdtErr < 0) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get FDT path\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto FreePlicInfo;
  }

  Status = FdtGetNodeAddrSize (Fdt, NodeOffset, 0, &Addr, &Size);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get address and size of PLIC in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    goto FreePlicInfo;
  }
  Info->Addr = Addr;
  Info->Size = Size;

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "riscv,ndev", &Len);
  if (Val == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: \"riscv,ndev\" not found in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_UNSUPPORTED;
    goto FreePlicInfo;
  }
  Info->NumExtIrqSrcs = Fdt32ToCpu (*Val);

  Val = (CONST UINT32 *) FdtGetProp (Fdt, NodeOffset, "riscv,max-priority", &Len);
  if (Val == NULL || Len <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: \"riscv,max-priority\" not found in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    Status = EFI_UNSUPPORTED;
    goto FreePlicInfo;
  }
  Info->MaxPriority = Fdt32ToCpu (*Val);

  Status = FdtGetTargetCpuIntcInfos (Fdt,
                                     NodeOffset,
                                     RiscVCpuExtIntcTypePlic,
                                     &Info->TargetCpuIntcs,
                                     &Info->NumTargetCpuIntcs);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get target cpu-intc info in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, NodeOffset, NULL)));
    goto FreePlicInfo;
  }

  Status = UpdateCpuExtIntcInfosPlic (Info);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to update PLIC infos of target harts\n", __func__));
    goto FreeTargetCpuIntcs;
  }

  *PlicInfo = Info;

  return EFI_SUCCESS;

FreeTargetCpuIntcs:
  FdtReleaseTargetCpuIntcInfos (Info->TargetCpuIntcs, Info->NumTargetCpuIntcs);
FreePlicInfo:
  FreePool (Info);
ErrOut:
  return Status;
}

// This function needs to ensure that it can be executed multiple times safely.
VOID
EFIAPI
FdtReleaseRiscVIntcInfos (
  IN OUT  ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE  *Private
  )
{
  LIST_ENTRY            *Entry;
  LIST_ENTRY            *NextEntry;
  RISCV_APLIC_INFO      *AplicInfo;
  RISCV_PLIC_INFO       *PlicInfo;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &Private->CpuIntcInfoList) {
    RemoveEntryList (Entry);
  }
  Private->NumCpuIntcInfos = 0;

  if (Private->ImsicInfo != NULL) {
    FdtReleaseTargetCpuIntcInfos (Private->ImsicInfo->TargetCpuIntcs,
                                  Private->ImsicInfo->NumTargetCpuIntcs);
    FreePool (Private->ImsicInfo->Groups);
    FreePool (Private->ImsicInfo);
    Private->ImsicInfo = NULL;
  }

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &Private->AplicInfoList) {
    AplicInfo = LIST_ENTRY_TO_RISCV_APLIC_INFO (Entry);
    RemoveEntryList (Entry);
    if (AplicInfo->Mode == RiscVAplicModeDirectToHart) {
      FdtReleaseTargetCpuIntcInfos (AplicInfo->TargetCpuIntcs,
                                    AplicInfo->NumTargetCpuIntcs);
    }
    FreePool (AplicInfo);
  }
  Private->NumAplicInfos = 0;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &Private->PlicInfoList) {
    PlicInfo = LIST_ENTRY_TO_RISCV_PLIC_INFO (Entry);
    RemoveEntryList (Entry);
    FdtReleaseTargetCpuIntcInfos (PlicInfo->TargetCpuIntcs,
                                  PlicInfo->NumTargetCpuIntcs);
    FreePool (PlicInfo);
  }
  Private->NumPlicInfos = 0;
}

EFI_STATUS
EFIAPI
FdtGetRiscVIntcInfos (
  IN CONST  VOID                                      *Fdt,
  IN OUT    ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE  *Private
  )
{
  EFI_STATUS          Status;
  INT32               Offset;
  INT32               Len;
  CONST CHAR8         *CompStrList;
  RISCV_IMSIC_INFO    *ImsicInfo;
  RISCV_APLIC_INFO    *AplicInfo;
  RISCV_PLIC_INFO     *PlicInfo;

  for (Offset = FdtNextNode (Fdt, 0, NULL);
       Offset >= 0;
       Offset = FdtNextNode (Fdt, Offset, NULL)) {

    CompStrList = (CONST CHAR8 *) FdtGetProp (Fdt, Offset, "compatible", &Len);
    if (CompStrList == NULL || Len <= 0) {
      continue;
    }

    if (1 == FdtStringListContains (CompStrList, Len, "riscv,imsics")) {
      // IMSIC

      //
      // Skip disabled node.
      //
      if (!FdtNodeIsEnabled (Fdt, Offset)) {
        continue;
      }

      if (Private->ImsicInfo != NULL) {
        DEBUG ((DEBUG_ERROR, "%a: More than one S-mode IMSIC, not allowed\n", __func__));
        Status = EFI_UNSUPPORTED;
        goto ReleaseInfos;
      }

      //
      // Get IMSIC info.
      //
      Status = FdtGetImsicInfo (Fdt, Offset, &ImsicInfo);
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR, "%a: Failed to get IMSIC info in FDT %a\n",
                __func__, FdtGetName ((VOID *) Fdt, Offset, NULL)));
        Status = EFI_UNSUPPORTED;
        goto ReleaseInfos;
      }
      Private->ImsicInfo = ImsicInfo;

      //
      // Insert IMSIC TargetCpuIntcs to CpuIntcInfoList
      //
      Status = InsertCpuIntcInfosToList (ImsicInfo->TargetCpuIntcs,
                                         ImsicInfo->NumTargetCpuIntcs,
                                         &Private->CpuIntcInfoList,
                                         &Private->NumCpuIntcInfos);
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR,
                "%a: Failed to insert IMSIC TargetCpuIntcs to CpuIntcInfoList\n",
                __func__));
        goto ReleaseInfos;
      }

    } else if (1 == FdtStringListContains (CompStrList, Len, "riscv,aplic")) {
      // APLIC

      //
      // Skip disabled node.
      //
      if (!FdtNodeIsEnabled (Fdt, Offset)) {
        continue;
      }

      //
      // Get APLIC info.
      //
      Status = FdtGetAplicInfo (Fdt, Offset, Private->NumAplicInfos, &AplicInfo);
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR, "%a: Failed to get APLIC info in FDT %a\n",
                __func__, FdtGetName ((VOID *) Fdt, Offset, NULL)));
        goto ReleaseInfos;
      }
      InsertTailList (&Private->AplicInfoList, &AplicInfo->Link);
      Private->NumAplicInfos++;

      //
      // Insert APLIC TargetCpuIntcs to CpuIntcInfoList
      //
      if (AplicInfo->Mode == RiscVAplicModeDirectToHart) {
        Status = InsertCpuIntcInfosToList (AplicInfo->TargetCpuIntcs,
                                           AplicInfo->NumTargetCpuIntcs,
                                           &Private->CpuIntcInfoList,
                                           &Private->NumCpuIntcInfos);
        if (Status != EFI_SUCCESS) {
          DEBUG ((DEBUG_ERROR,
                  "%a: Failed to insert APLIC TargetCpuIntcs to CpuIntcInfoList\n",
                  __func__));
          goto ReleaseInfos;
        }
      }

    } else if (IsPlicByCompStrList (CompStrList, Len)) {
      // PLIC

      //
      // Skip disabled node.
      //
      if (!FdtNodeIsEnabled (Fdt, Offset)) {
        continue;
      }

      //
      // Get PLIC info.
      //
      Status = FdtGetPlicInfo (Fdt, Offset, Private->NumPlicInfos, &PlicInfo);
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR, "%a: Failed to get PLIC info in FDT %a\n",
                __func__, FdtGetName ((VOID *) Fdt, Offset, NULL)));
        Status = EFI_UNSUPPORTED;
        goto ReleaseInfos;
      }
      InsertTailList (&Private->PlicInfoList, &PlicInfo->Link);
      Private->NumPlicInfos++;

      //
      // Insert PLIC TargetCpuIntcs to CpuIntcInfoList.
      //
      Status = InsertCpuIntcInfosToList (PlicInfo->TargetCpuIntcs,
                                         PlicInfo->NumTargetCpuIntcs,
                                         &Private->CpuIntcInfoList,
                                         &Private->NumCpuIntcInfos);
      if (Status != EFI_SUCCESS) {
        DEBUG ((DEBUG_ERROR,
                "%a: Failed to insert PLIC TargetCpuIntcs to CpuIntcInfoList\n",
                __func__));
        goto ReleaseInfos;
      }
    }
  }

  return EFI_SUCCESS;

ReleaseInfos:
  FdtReleaseRiscVIntcInfos (Private);
  return Status;
}
