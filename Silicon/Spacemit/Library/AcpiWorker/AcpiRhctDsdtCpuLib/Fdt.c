/** @file
  ACPI worker: generate RHCT and fix up CPU objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtHelperLib.h>
#include <Library/FdtLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiRhctDsdtCpuLib.h"

STATIC
BOOLEAN
IsPowerOf2 (
  IN UINTN  Val
  )
{
  if (Val == 0) {
    return FALSE;
  }
  return (Val & (Val - 1)) == 0;
}

STATIC
CHAR8
AsciiCharToLower (
  IN  CHAR8   Chr
  )
{
  return (CHAR8)((Chr >= 'A' && Chr <= 'Z') ? ('a' + (Chr - 'A')) : Chr);
}

STATIC
EFI_STATUS
ConcatIsaStrWithBaseAndExt (
  IN CONST  CHAR8     *BaseStr,
  IN        UINTN     BaseStrSize,      // including Null terminator
  IN CONST  CHAR8     *ExtStrList,
  IN        UINTN     ExtStrListSize,   // including Null terminator
  IN OUT    CHAR8     *IsaStr
  )
{
  CHAR8           *IsaStrPos;
  CONST CHAR8     *Pos;
  CONST CHAR8     *End;
  CONST CHAR8     *StrBegin;
  CONST CHAR8     *StrEnd;
  UINTN           StrLen;     // not including Null terminator

  //
  // Copy isa-base string to the beginning of ISA string.
  //
  IsaStrPos = IsaStr;
  CopyMem (IsaStrPos, BaseStr, BaseStrSize - 1);
  IsaStrPos += (BaseStrSize - 1);

  //
  // Iterate over all strings in the isa-extensions stringlist, and concat
  // each of them to the ISA string.
  //
  End = ExtStrList + ExtStrListSize;
  for (Pos = ExtStrList; Pos < End; Pos = StrEnd + 1) {
    StrBegin = Pos;
    while (Pos < End) {
      if (*Pos == '\0') {
        StrEnd = Pos;
        break;
      }
      Pos++;
    }
    if (Pos >= End) {
      break;
    }

    StrLen = StrEnd - StrBegin;
    if (StrLen == 0) {
      continue;

    } else if (StrLen == 1) {   // Single-letter ISA extension name
      //
      // The string in isa-base has included the base ISA extension name,
      // not need to concat again.
      //
      if ('i' == AsciiCharToLower (*StrBegin) ||
          'e' == AsciiCharToLower (*StrBegin)) {
        continue;
      }
      //
      // Append the single-letter ISA extension name to the ISA string directly.
      //
      *IsaStrPos = *StrBegin;
      IsaStrPos++;

    } else {  // Multi-letters ISA entension name
      //
      // Append the multi-letters ISA extension name to the ISA string,
      // with an underscore prefix.
      //
      *IsaStrPos = '_';
      IsaStrPos++;
      CopyMem (IsaStrPos, StrBegin, StrLen);
      IsaStrPos += StrLen;
    }
  }

  *IsaStrPos = '\0';

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
FdtGetIsaStrInfo (
  IN CONST    VOID                      *Fdt,
  IN          INT32                     CpuOffset,
  IN OUT      LIST_ENTRY                *IsaStrInfoList,
  OUT         RISCV_ISA_STRING_INFO     **IsaStrInfo,
  OUT         BOOLEAN                   *IsNewInfo
  )
{
  EFI_STATUS                              Status;
  BOOLEAN                                 UseDeprecatedIsaProp;
  CONST CHAR8                             *FdtStr;
  INT32                                   Len;
  CONST CHAR8                             *FdtBaseStr;
  INT32                                   FdtBaseStrSize;
  CONST CHAR8                             *FdtExtStrList;
  INT32                                   FdtExtStrListSize;
  CHAR8                                   *IsaStr;
  LIST_ENTRY                              *Entry;
  RISCV_ISA_STRING_INFO                   *IsaStrInfoTemp;
  RISCV_HART_CAPABILITY_INFO_LIST_ENTRY   *IsaStrInfoListEntry;

  //
  // Try to get "riscv,isa-base" property first. If it doesn't exist, try to get
  // the deprecated "riscv,isa" property.
  //
  UseDeprecatedIsaProp = FALSE;
  FdtStr = (CONST CHAR8 *) FdtGetProp (Fdt, CpuOffset, "riscv,isa-base", &Len);
  if (FdtStr == NULL || Len <= 0) {
    FdtStr = (CONST CHAR8 *) FdtGetProp (Fdt, CpuOffset, "riscv,isa", &Len);
    if (FdtStr == NULL || Len <= 0) {
      DEBUG ((DEBUG_ERROR,
              "%a: Neither \"riscv,isa-base\" nor \"riscv,isa\" is found in FDT %a\n",
              __func__,
              FdtGetName ((VOID *) Fdt, CpuOffset, NULL)));
      Status = EFI_NOT_FOUND;
      goto ErrOut;
    }
    UseDeprecatedIsaProp = TRUE;
  }

  //
  // Construct the ISA string.
  //
  if (UseDeprecatedIsaProp) {
    IsaStr = AllocateCopyPool (Len, FdtStr);
    if (IsaStr == NULL) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for ISA string\n", __func__));
      Status = EFI_OUT_OF_RESOURCES;
      goto ErrOut;
    }
  } else {
    FdtBaseStr = FdtStr;
    FdtBaseStrSize = Len;
    FdtExtStrList = (CONST CHAR8 *) FdtGetProp (Fdt, CpuOffset, "riscv,isa-extensions", &FdtExtStrListSize);
    if (FdtExtStrList == NULL || FdtExtStrListSize <= 0) {
      DEBUG ((DEBUG_ERROR, "%a: \"riscv,isa-extensions\" not found in FDT %a\n",
              __func__, FdtGetName ((VOID *) Fdt, CpuOffset, NULL)));
      Status = EFI_NOT_FOUND;
      goto ErrOut;
    }
    // To avoid buffer overflow, and for convenience, we use the FDT string
    // length to over-allocate memory for the ISA string.
    IsaStr = AllocateZeroPool (FdtBaseStrSize + FdtExtStrListSize);
    if (IsaStr == NULL) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for ISA string\n", __func__));
      Status = EFI_OUT_OF_RESOURCES;
      goto ErrOut;
    }
    ConcatIsaStrWithBaseAndExt (FdtBaseStr, FdtBaseStrSize, FdtExtStrList, FdtExtStrListSize, IsaStr);
  }

  BASE_LIST_FOR_EACH (Entry, IsaStrInfoList) {
    IsaStrInfoTemp = LIST_ENTRY_TO_RISCV_ISA_STRING_INFO (Entry);
    //
    // An info structure with the same ISA string has been in IsaStrInfoList.
    // Not need to allocate a new one.
    //
    if (0 == AsciiStrCmp (IsaStr, IsaStrInfoTemp->IsaStr)) {
      *IsaStrInfo = IsaStrInfoTemp;
      *IsNewInfo = FALSE;
      return EFI_SUCCESS;
    }
  }

  //
  // No info structure with the same ISA string found in IsaStrInfoList.
  // Need to allocate a new one.
  //
  IsaStrInfoTemp = AllocateZeroPool (sizeof (RISCV_ISA_STRING_INFO));
  if (IsaStrInfoTemp == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_ISA_STRING_INFO\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeIsaStr;
  }
  IsaStrInfoTemp->IsaStr = IsaStr;
  IsaStrInfoListEntry = AllocateZeroPool (sizeof (RISCV_HART_CAPABILITY_INFO_LIST_ENTRY));
  if (IsaStrInfoListEntry == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_HART_CAPABILITY_INFO_LIST_ENTRY\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeIsaStrInfo;
  }
  IsaStrInfoListEntry->Info = IsaStrInfoTemp;

  InsertTailList (IsaStrInfoList, &IsaStrInfoListEntry->Link);
  *IsaStrInfo = IsaStrInfoTemp;
  *IsNewInfo = TRUE;

  return EFI_SUCCESS;

FreeIsaStrInfo:
  FreePool (IsaStrInfoTemp);
FreeIsaStr:
  FreePool (IsaStr);
ErrOut:
  return Status;
}

STATIC
EFI_STATUS
FdtGetCmoInfo (
  IN CONST    VOID              *Fdt,
  IN          INT32             CpuOffset,
  IN OUT      LIST_ENTRY        *CmoInfoList,
  OUT         RISCV_CMO_INFO    **CmoInfo,
  OUT         BOOLEAN           *IsNewInfo
  )
{
  EFI_STATUS                              Status;
  CONST UINT32                            *Val;
  INT32                                   Len;
  RISCV_CMO_INFO                          CmoInfoGot;
  RISCV_CMO_INFO                          *CmoInfoTemp;
  LIST_ENTRY                              *Entry;
  RISCV_HART_CAPABILITY_INFO_LIST_ENTRY   *CmoInfoListEntry;

  CmoInfoGot.CbomBlockSize = 0;
  CmoInfoGot.CbopBlockSize = 0;
  CmoInfoGot.CbozBlockSize = 0;

  Val = (CONST UINT32 *) FdtGetProp (Fdt, CpuOffset, "riscv,cbom-block-size", &Len);
  if (Val != NULL && Len > 0) {
    CmoInfoGot.CbomBlockSize = Fdt32ToCpu (*Val);
    if ((CmoInfoGot.CbomBlockSize != 0) && (!IsPowerOf2 (CmoInfoGot.CbomBlockSize))) {
      DEBUG ((DEBUG_ERROR,
              "%a: Invalid cbom-block-size %u in FDT %a. It should be a power of 2\n",
              __func__,
              CmoInfoGot.CbomBlockSize,
              FdtGetName ((VOID *) Fdt, CpuOffset, NULL)
              ));
      Status = EFI_UNSUPPORTED;
      goto ErrOut;
    }
  }

  Val = (CONST UINT32 *) FdtGetProp (Fdt, CpuOffset, "riscv,cbop-block-size", &Len);
  if (Val != NULL && Len > 0) {
    CmoInfoGot.CbopBlockSize = Fdt32ToCpu (*Val);
    if ((CmoInfoGot.CbopBlockSize != 0) && (!IsPowerOf2 (CmoInfoGot.CbopBlockSize))) {
      DEBUG ((DEBUG_ERROR,
              "%a: Invalid cbop-block-size %u in FDT %a. It should be a power of 2\n",
              __func__,
              CmoInfoGot.CbopBlockSize,
              FdtGetName ((VOID *) Fdt, CpuOffset, NULL)
              ));
      Status = EFI_UNSUPPORTED;
      goto ErrOut;
    }
  }

  Val = (CONST UINT32 *) FdtGetProp (Fdt, CpuOffset, "riscv,cboz-block-size", &Len);
  if (Val != NULL && Len > 0) {
    CmoInfoGot.CbozBlockSize = Fdt32ToCpu (*Val);
    if ((CmoInfoGot.CbozBlockSize != 0) && (!IsPowerOf2 (CmoInfoGot.CbozBlockSize))) {
      DEBUG ((DEBUG_ERROR,
              "%a: Invalid cboz-block-size %u in FDT %a. It should be a power of 2\n",
              __func__,
              CmoInfoGot.CbozBlockSize,
              FdtGetName ((VOID *) Fdt, CpuOffset, NULL)
              ));
      Status = EFI_UNSUPPORTED;
      goto ErrOut;
    }
  }

  //
  // No CMO info found in FDT.
  //
  if (CmoInfoGot.CbomBlockSize == 0 &&
      CmoInfoGot.CbopBlockSize == 0 &&
      CmoInfoGot.CbozBlockSize == 0) {
    *CmoInfo = NULL;
    *IsNewInfo = FALSE;
    return EFI_SUCCESS;
  }

  BASE_LIST_FOR_EACH (Entry, CmoInfoList) {
    CmoInfoTemp = LIST_ENTRY_TO_RISCV_CMO_INFO (Entry);
    //
    // An identical CMO info structure has been in CmoInfoList.
    // Not need to allocate a new one.
    //
    if (0 == CompareMem (CmoInfoTemp, &CmoInfoGot, sizeof (RISCV_CMO_INFO))) {
      *CmoInfo = CmoInfoTemp;
      *IsNewInfo = FALSE;
      return EFI_SUCCESS;
    }
  }

  //
  // No identical CMO info structure found in CmoInfoList.
  // Need to allocate a new one.
  //
  CmoInfoTemp = AllocateZeroPool (sizeof (RISCV_CMO_INFO));
  if (CmoInfoTemp == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_CMO_INFO\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }
  CopyMem (CmoInfoTemp, &CmoInfoGot, sizeof (RISCV_CMO_INFO));
  CmoInfoListEntry = AllocateZeroPool (sizeof (RISCV_HART_CAPABILITY_INFO_LIST_ENTRY));
  if (CmoInfoListEntry == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_HART_CAPABILITY_INFO_LIST_ENTRY\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeCmoInfo;
  }
  CmoInfoListEntry->Info = CmoInfoTemp;

  InsertTailList (CmoInfoList, &CmoInfoListEntry->Link);
  *CmoInfo = CmoInfoTemp;
  *IsNewInfo = TRUE;

  return EFI_SUCCESS;

FreeCmoInfo:
  FreePool (CmoInfoTemp);
ErrOut:
  return Status;
}

STATIC
EFI_STATUS
FdtGetMmuInfo (
  IN CONST    VOID              *Fdt,
  IN          INT32             CpuOffset,
  IN OUT      LIST_ENTRY        *MmuInfoList,
  OUT         RISCV_MMU_INFO    **MmuInfo,
  OUT         BOOLEAN           *IsNewInfo
  )
{
  EFI_STATUS                              Status;
  CONST CHAR8                             *MmuTypeStr;
  INT32                                   Len;
  RISCV_MMU_TYPE                          MmuType;
  RISCV_MMU_INFO                          *MmuInfoTemp;
  LIST_ENTRY                              *Entry;
  RISCV_HART_CAPABILITY_INFO_LIST_ENTRY   *MmuInfoListEntry;

  MmuTypeStr = (CONST CHAR8 *) FdtGetProp (Fdt, CpuOffset, "mmu-type", &Len);
  if (MmuTypeStr == NULL && Len <= 0) {
    DEBUG ((DEBUG_ERROR, "%a: \"mmu-type\" not found in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, CpuOffset, NULL)));
    Status = EFI_NOT_FOUND;
    goto ErrOut;
  }

  if (0 == AsciiStrCmp (MmuTypeStr, "riscv,sv39")) {
    MmuType = RiscVMmuTypeSv39;
  } else if (0 == AsciiStrCmp (MmuTypeStr, "riscv,sv48")) {
    MmuType = RiscVMmuTypeSv48;
  } else if (0 == AsciiStrCmp (MmuTypeStr, "riscv,sv57")) {
    MmuType = RiscVMmuTypeSv57;
  } else {
    DEBUG ((DEBUG_ERROR, "%a: Invalid MMU type \"%a\" in FDT %a\n",
            __func__, FdtGetName ((VOID *) Fdt, CpuOffset, NULL)));
    Status = EFI_UNSUPPORTED;
    goto ErrOut;
  }

  BASE_LIST_FOR_EACH (Entry, MmuInfoList) {
    MmuInfoTemp = LIST_ENTRY_TO_RISCV_MMU_INFO (Entry);
    //
    // An info structure with the same MMU type has been in MmuInfoList.
    // Not need to allocate a new one.
    //
    if (MmuInfoTemp->MmuType == MmuType) {
      *MmuInfo = MmuInfoTemp;
      *IsNewInfo = FALSE;
      return EFI_SUCCESS;
    }
  }

  //
  // No info structure with the same MMU type found in MmuInfoList.
  // Need to allocate a new one.
  //
  MmuInfoTemp = AllocateZeroPool (sizeof (RISCV_MMU_INFO));
  if (MmuInfoTemp == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_MMU_INFO\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }
  MmuInfoTemp->MmuType = MmuType;
  MmuInfoListEntry = AllocateZeroPool (sizeof (RISCV_HART_CAPABILITY_INFO_LIST_ENTRY));
  if (MmuInfoListEntry == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_HART_CAPABILITY_INFO_LIST_ENTRY\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeMmuInfo;
  }
  MmuInfoListEntry->Info = MmuInfoTemp;

  InsertTailList (MmuInfoList, &MmuInfoListEntry->Link);
  *MmuInfo = MmuInfoTemp;
  *IsNewInfo = TRUE;

  return EFI_SUCCESS;

FreeMmuInfo:
  FreePool (MmuInfoTemp);
ErrOut:
  return Status;
}

EFI_STATUS
EFIAPI
FdtGetRiscVCpuInfos (
  IN CONST  VOID                                *Fdt,
  IN OUT    ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE   *Private
  )
{
  EFI_STATUS              Status;
  INT32                   CpusOffset;
  INT32                   CpuOffset;
  INT32                   Len;
  CONST UINT32            *Val32;
  CONST CHAR8             *DeviceType;
  RISCV_HART_INFO         *HartInfo;
  UINT64                  Id;
  RISCV_ISA_STRING_INFO   *IsaStrInfo;
  RISCV_CMO_INFO          *CmoInfo;
  RISCV_MMU_INFO          *MmuInfo;
  BOOLEAN                 IsNewInfo;
  INT32                   CpuMapOffset;
  LIST_ENTRY              *CpuMapInfoList;

  CpusOffset = FdtPathOffset (Fdt, "/cpus");
  if (CpusOffset < 0) {
    DEBUG ((DEBUG_ERROR, "%a: /cpus node not found in FDT\n", __func__));
    Status = EFI_NOT_FOUND;
    goto ErrOut;
  }

  //
  // Get "timebase-frequency" property.
  //
  Val32 = (CONST UINT32 *) FdtGetProp (Fdt, CpusOffset, "timebase-frequency", &Len);
  if (Val32 == NULL || Len != sizeof (UINT32)) {
    DEBUG ((DEBUG_ERROR, "%a: No valid \"timebase-frequency\" in FDT /cpus\n", __func__));
    Status = EFI_NOT_FOUND;
    goto ErrOut;
  }
  Private->TimeBaseFreq = Fdt32ToCpu (*Val32);

  //
  // Iterate over all "cpu" nodes.
  //
  FdtForEachSubnode (CpuOffset, Fdt, CpusOffset) {
    DeviceType = (CONST CHAR8 *) FdtGetProp (Fdt, CpuOffset, "device_type", &Len);
    if (DeviceType == NULL || Len <= 0) {
      continue;
    }
    if (0 != AsciiStrCmp (DeviceType, "cpu")) {
      continue;
    }

    HartInfo = AllocateZeroPool (sizeof (RISCV_HART_INFO));
    if (HartInfo == NULL) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for RISCV_HART_INFO\n", __func__));
      Status = EFI_OUT_OF_RESOURCES;
      goto ErrOut;
    }
    HartInfo->IsEnabled = FdtNodeIsEnabled (Fdt, CpuOffset);
    InsertTailList (&Private->RiscVHartInfoList, &HartInfo->Link);
    Private->NumRiscVHartInfos++;

    //
    // Get hart ID from "reg" property.
    //
    Status = FdtGetNodeAddrSize (Fdt, CpuOffset, 0, &Id, NULL);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: No valid \"reg\" in FDT %a\n",
              __func__, FdtGetName ((VOID *) Fdt, CpuOffset, NULL)));
      goto ReleaseInfos;
    }
    HartInfo->Id = Id;

    //
    // Get ISA string information.
    //
    IsNewInfo = FALSE;
    Status = FdtGetIsaStrInfo (Fdt,
                               CpuOffset,
                               &Private->RiscVIsaStrInfoList,
                               &IsaStrInfo,
                               &IsNewInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to get ISA string information from FDT %a\n",
              __func__, FdtGetName ((VOID *) Fdt, CpuOffset, NULL)));
      goto ReleaseInfos;
    }
    HartInfo->IsaStrInfo = IsaStrInfo;
    if (IsaStrInfo != NULL) {
      HartInfo->NumValidInfos++;
    }
    if (IsNewInfo) {
      Private->NumRiscVIsaStrInfos++;
    }

    //
    // Get CMO information.
    //
    IsNewInfo = FALSE;
    Status = FdtGetCmoInfo (Fdt,
                            CpuOffset,
                            &Private->RiscVCmoInfoList,
                            &CmoInfo,
                            &IsNewInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to get CMO information from FDT %a\n",
              __func__, FdtGetName ((VOID *) Fdt, CpuOffset, NULL)));
      goto ReleaseInfos;
    }
    HartInfo->CmoInfo = CmoInfo;
    if (CmoInfo != NULL) {
      HartInfo->NumValidInfos++;
    }
    if (IsNewInfo) {
      Private->NumRiscVCmoInfos++;
    }

    //
    // Get MMU information.
    //
    IsNewInfo = FALSE;
    Status = FdtGetMmuInfo (Fdt,
                            CpuOffset,
                            &Private->RiscVMmuInfoList,
                            &MmuInfo,
                            &IsNewInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to get MMU information from FDT %a\n",
              __func__, FdtGetName ((VOID *) Fdt, CpuOffset, NULL)));
      goto ReleaseInfos;
    }
    HartInfo->MmuInfo = MmuInfo;
    if (MmuInfo != NULL) {
      HartInfo->NumValidInfos++;
    }
    if (IsNewInfo) {
      Private->NumRiscVMmuInfos++;
    }
  }

  //
  // Get CPU map information.
  //
  CpuMapOffset = FdtSubnodeOffsetNameLen (Fdt, CpusOffset, "cpu-map", 7);
  if (CpuMapOffset >= 0) {
    Status = FdtGetCpuMapInfo (Fdt, CpuMapOffset, &CpuMapInfoList);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to get CPU map information from FDT\n", __func__));
      goto ReleaseInfos;
    }
    Private->CpuMapInfoList = CpuMapInfoList;
  }

  return EFI_SUCCESS;

ReleaseInfos:
  FdtReleaseRiscVCpuInfos (Private);
ErrOut:
  return Status;
}

// This function needs to ensure that it can be executed multiple times safely.
VOID
EFIAPI
FdtReleaseRiscVCpuInfos (
  IN OUT    ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE   *Private
  )
{
  LIST_ENTRY                              *Entry;
  LIST_ENTRY                              *NextEntry;
  RISCV_HART_INFO                         *HartInfo;
  RISCV_HART_CAPABILITY_INFO_LIST_ENTRY   *CapInfoListEntry;
  RISCV_ISA_STRING_INFO                   *IsaStrInfo;
  RISCV_CMO_INFO                          *CmoInfo;
  RISCV_MMU_INFO                          *MmuInfo;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &Private->RiscVHartInfoList) {
    HartInfo = LIST_ENTRY_TO_RISCV_HART_INFO (Entry);
    RemoveEntryList (Entry);
    FreePool (HartInfo);
  }
  Private->NumRiscVHartInfos = 0;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &Private->RiscVIsaStrInfoList) {
    CapInfoListEntry = LIST_ENTRY_TO_RISCV_HART_CAPABILITY_INFO_LIST_ENTRY (Entry);
    IsaStrInfo = CapInfoListEntry->Info;
    RemoveEntryList (Entry);
    FreePool (IsaStrInfo->IsaStr);
    FreePool (IsaStrInfo);
    FreePool (CapInfoListEntry);
  }
  Private->NumRiscVIsaStrInfos = 0;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &Private->RiscVCmoInfoList) {
    CapInfoListEntry = LIST_ENTRY_TO_RISCV_HART_CAPABILITY_INFO_LIST_ENTRY (Entry);
    CmoInfo = CapInfoListEntry->Info;
    RemoveEntryList (Entry);
    FreePool (CmoInfo);
    FreePool (CapInfoListEntry);
  }
  Private->NumRiscVCmoInfos = 0;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &Private->RiscVMmuInfoList) {
    CapInfoListEntry = LIST_ENTRY_TO_RISCV_HART_CAPABILITY_INFO_LIST_ENTRY (Entry);
    MmuInfo = CapInfoListEntry->Info;
    RemoveEntryList (Entry);
    FreePool (MmuInfo);
    FreePool (CapInfoListEntry);
  }

  if (Private->CpuMapInfoList != NULL) {
    FdtReleaseCpuMapInfo (Private->CpuMapInfoList);
    Private->CpuMapInfoList = NULL;
  }
}
