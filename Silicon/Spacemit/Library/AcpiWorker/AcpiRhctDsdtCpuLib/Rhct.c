/** @file
  ACPI worker: generate RHCT and fix up CPU objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>

#include "AcpiRhctDsdtCpuLib.h"

STATIC
UINTN
Log2 (
  IN UINTN  Val
  )
{
  UINTN   Exp;

  if (Val == 1) {
    return 0;
  }

  Exp = 0;
  while (Val > 1) {
    Val = Val >> 1;
    Exp++;
  }

  return Exp;
}

STATIC
VOID
FillIsaStrNodeHelpersWithInfos (
  IN OUT    RHCT_NODE_HELPER  *IsaStrNodeHelpers,
  IN CONST  LIST_ENTRY        *IsaStrInfoList,
  IN        UINTN             NumIsaStrInfos
  )
{
  LIST_ENTRY                *Entry;
  RISCV_ISA_STRING_INFO     *IsaStrInfo;
  UINTN                     Index;
  UINTN                     StrSize;
  UINTN                     NodeSize;

  Index = 0;
  BASE_LIST_FOR_EACH (Entry, IsaStrInfoList) {
    if (Index > NumIsaStrInfos) {
      break;
    }

    IsaStrInfo = LIST_ENTRY_TO_RISCV_ISA_STRING_INFO (Entry);

    StrSize = AsciiStrLen (IsaStrInfo->IsaStr) + 1;
    NodeSize = sizeof (EFI_ACPI_6_6_RHCT_NODE_HEADER)   // Node header
                  + sizeof (UINT16)                     // ISA Length
                  + StrSize;                            // ISA String
    // Add padding to make the node aligned at 2 bytes.
    NodeSize = ((NodeSize + 1) >> 1) << 1;

    IsaStrNodeHelpers[Index].Size = NodeSize;
    IsaStrNodeHelpers[Index].Info = IsaStrInfo;

    Index++;
  }
}

STATIC
VOID
FillConstSizeCapNodeHelpersWithInfos (
  IN OUT    RHCT_NODE_HELPER    *NodeHelpers,
  IN        UINTN               NodeSize,
  IN CONST  LIST_ENTRY          *InfoList,
  IN        UINTN               NumInfos
  )
{
  LIST_ENTRY                              *Entry;
  RISCV_HART_CAPABILITY_INFO_LIST_ENTRY   *InfoListEntry;
  UINTN                                   Index;

  Index = 0;
  BASE_LIST_FOR_EACH (Entry, InfoList) {
    if (Index > NumInfos) {
      break;
    }

    InfoListEntry = LIST_ENTRY_TO_RISCV_HART_CAPABILITY_INFO_LIST_ENTRY (Entry);

    NodeHelpers[Index].Size = NodeSize;
    NodeHelpers[Index].Info = InfoListEntry->Info;

    Index++;
  }
}

STATIC
VOID
FillHartInfoNodeHelpersWithInfos (
  IN OUT    RHCT_NODE_HELPER    *HartInfoNodeHelpers,
  IN CONST  LIST_ENTRY          *HartInfoList,
  IN        UINTN               NumHartInfos
  )
{
  LIST_ENTRY            *Entry;
  RISCV_HART_INFO       *HartInfo;
  UINTN                 Index;

  Index = 0;
  BASE_LIST_FOR_EACH (Entry, HartInfoList) {
    if (Index > NumHartInfos) {
      break;
    }

    HartInfo = LIST_ENTRY_TO_RISCV_HART_INFO (Entry);

    HartInfoNodeHelpers[Index].Size =
      sizeof (EFI_ACPI_6_6_RHCT_NODE_HEADER) +      // Node header
      sizeof (UINT16) +                             // Number of offsets
      sizeof (UINT32) +                             // ACPI Processor UID
      sizeof (UINT32) * HartInfo->NumValidInfos;    // Offsets[] array
    HartInfoNodeHelpers[Index].Info = HartInfo;

    Index++;
  }
}

STATIC
VOID
PrintNodeHelpers (
  IN CONST  RHCT_NODE_HELPER  *NodeHelpers,
  IN        UINTN             NumNodeHelpers
  )
{
  DEBUG_CODE_BEGIN ();
    UINTN                   Index;
    CONST RHCT_NODE_HELPER  *Helper;

    DEBUG ((DEBUG_INFO, "ACPI worker [AcpiRhctDsdtCpu] RHCT node helpers:\n"));

    for (Index = 0; Index < NumNodeHelpers; Index++) {
      Helper = &NodeHelpers[Index];
      DEBUG ((DEBUG_INFO, "  [%u] Size: %u, Offset: %u, Info: 0x%p\n",
              Index, Helper->Size, Helper->Offset, Helper->Info));
    }
  DEBUG_CODE_END ();
}

VOID
EFIAPI
RhctFillNodeHelpersWithInfos (
  IN OUT    RHCT_NODE_HELPER                    *NodeHelpers,
  IN        UINTN                               NumNodeHelpers,
  IN CONST  ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE   *Private
  )
{
  RHCT_NODE_HELPER      *CapNodeHelpers;
  RHCT_NODE_HELPER      *IsaStrNodeHelpers;
  RHCT_NODE_HELPER      *CmoNodeHelpers;
  RHCT_NODE_HELPER      *MmuNodeHelpers;
  RHCT_NODE_HELPER      *HartInfoNodeHelpers;
  UINTN                 Index;

  //
  // We will place RHCT nodes in this order:
  //    ISA String nodes
  //    CMO nodes
  //    MMU nodes
  //    Hart Info nodes
  //
  // Here place the helper structures in the same order too.
  //
  CapNodeHelpers = NodeHelpers;
  IsaStrNodeHelpers = CapNodeHelpers;
  CmoNodeHelpers = IsaStrNodeHelpers + Private->NumRiscVIsaStrInfos;
  MmuNodeHelpers = CmoNodeHelpers + Private->NumRiscVCmoInfos;
  HartInfoNodeHelpers = MmuNodeHelpers + Private->NumRiscVMmuInfos;

  FillIsaStrNodeHelpersWithInfos (IsaStrNodeHelpers,
                                  &Private->RiscVIsaStrInfoList,
                                  Private->NumRiscVIsaStrInfos);
  FillConstSizeCapNodeHelpersWithInfos (CmoNodeHelpers,
                                        sizeof (EFI_ACPI_6_6_RHCT_CMO_NODE),
                                        &Private->RiscVCmoInfoList,
                                        Private->NumRiscVCmoInfos);
  FillConstSizeCapNodeHelpersWithInfos (MmuNodeHelpers,
                                        sizeof (EFI_ACPI_6_6_RHCT_MMU_NODE),
                                        &Private->RiscVMmuInfoList,
                                        Private->NumRiscVMmuInfos);
  FillHartInfoNodeHelpersWithInfos (HartInfoNodeHelpers,
                                    &Private->RiscVHartInfoList,
                                    Private->NumRiscVHartInfos);
  NodeHelpers[0].Offset = sizeof (EFI_ACPI_6_6_RISCV_HART_CAPABILITIES_TABLE);
  for (Index = 1; Index < NumNodeHelpers; Index++) {
    NodeHelpers[Index].Offset = NodeHelpers[Index - 1].Offset + NodeHelpers[Index - 1].Size;
  }

  PrintNodeHelpers (NodeHelpers, NumNodeHelpers);
}

STATIC
CONST
RHCT_NODE_HELPER *
FindNodeHelperWithMatchingInfo (
  IN CONST  RHCT_NODE_HELPER  *NodeHelpers,
  IN        UINTN             NumNodeHelpers,
  IN CONST  VOID              *Info
  )
{
  UINTN   Index;

  for (Index = 0; Index < NumNodeHelpers; Index++) {
    if (NodeHelpers[Index].Info == Info) {
      return &NodeHelpers[Index];
    }
  }

  return NULL;
}

EFI_STATUS
EFIAPI
RhctConstruct (
  IN OUT    VOID                                *Rhct,
  IN        UINTN                               RhctSize,
  IN CONST  ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE   *Private,
  IN CONST  RHCT_NODE_HELPER                    *NodeHelpers
  )
{
  EFI_ACPI_6_6_RISCV_HART_CAPABILITIES_TABLE    *RhctHeader;
  EFI_ACPI_DESCRIPTION_HEADER                   *AcpiHeader;
  CONST RHCT_NODE_HELPER                        *IsaStrNodeHelpers;
  CONST RHCT_NODE_HELPER                        *CmoNodeHelpers;
  CONST RHCT_NODE_HELPER                        *MmuNodeHelpers;
  CONST RHCT_NODE_HELPER                        *HartInfoNodeHelpers;
  CONST RHCT_NODE_HELPER                        *NodeHelper;
  VOID                                          *RhctNode;
  UINTN                                         Index;
  EFI_ACPI_6_6_RHCT_ISA_STRING_NODE             *RhctIsaStrNode;
  RISCV_ISA_STRING_INFO                         *IsaStrInfo;
  EFI_ACPI_6_6_RHCT_CMO_NODE                    *RhctCmoNode;
  RISCV_CMO_INFO                                *CmoInfo;
  EFI_ACPI_6_6_RHCT_MMU_NODE                    *RhctMmuNode;
  RISCV_MMU_INFO                                *MmuInfo;
  EFI_ACPI_6_6_RHCT_HART_INFO_NODE              *RhctHartInfoNode;
  RISCV_HART_INFO                               *HartInfo;
  UINTN                                         OffsetIndex;

  RhctHeader = (EFI_ACPI_6_6_RISCV_HART_CAPABILITIES_TABLE *) Rhct;
  AcpiHeader = &RhctHeader->Header;

  IsaStrNodeHelpers = NodeHelpers;
  CmoNodeHelpers = IsaStrNodeHelpers + Private->NumRiscVIsaStrInfos;
  MmuNodeHelpers = CmoNodeHelpers + Private->NumRiscVCmoInfos;
  HartInfoNodeHelpers = MmuNodeHelpers + Private->NumRiscVMmuInfos;

  //
  // ACPI header
  //
  AcpiHeader->Signature = EFI_ACPI_6_6_RISCV_HART_CAPABILITIES_TABLE_SIGNATURE;
  AcpiHeader->Length = RhctSize;
  AcpiHeader->Revision = EFI_ACPI_6_6_RHCT_TABLE_REVISION;
  // The actual checksum will be calculated before the ACPI table is installed in AcpiFactoryDxe.
  AcpiHeader->Checksum = 0;
  CopyMem ((VOID *) AcpiHeader->OemId,
           PcdGetPtr (PcdAcpiDefaultOemId),
           MIN (PcdGetSize (PcdAcpiDefaultOemId), sizeof (AcpiHeader->OemId)));
  AcpiHeader->OemTableId = PcdGet64 (PcdAcpiDefaultOemTableId);
  AcpiHeader->OemRevision = PcdGet32 (PcdAcpiDefaultOemRevision);
  AcpiHeader->CreatorId = PcdGet32 (PcdAcpiDefaultCreatorId);
  AcpiHeader->CreatorRevision = PcdGet32 (PcdAcpiDefaultCreatorRevision);

  //
  // RHCT fields before nodes
  //
  RhctHeader->Flags = 0;
  RhctHeader->TimeBaseFreq = Private->TimeBaseFreq;
  RhctHeader->NodeCount = Private->NumRiscVIsaStrInfos +
                          Private->NumRiscVCmoInfos +
                          Private->NumRiscVMmuInfos +
                          Private->NumRiscVHartInfos;
  RhctHeader->NodeOffset = sizeof (EFI_ACPI_6_6_RISCV_HART_CAPABILITIES_TABLE);

  //
  // RHCT ISA String nodes
  //
  RhctNode = Rhct + sizeof (EFI_ACPI_6_6_RISCV_HART_CAPABILITIES_TABLE);
  for (Index = 0; Index < Private->NumRiscVIsaStrInfos; Index++) {
    RhctIsaStrNode = (EFI_ACPI_6_6_RHCT_ISA_STRING_NODE *) RhctNode;
    NodeHelper = &IsaStrNodeHelpers[Index];
    IsaStrInfo = (RISCV_ISA_STRING_INFO *) NodeHelper->Info;

    RhctIsaStrNode->Node.Type = EFI_ACPI_6_6_RHCT_NODE_TYPE_ISA_STRING;
    RhctIsaStrNode->Node.Length = NodeHelper->Size;
    RhctIsaStrNode->Node.Revision = EFI_ACPI_6_6_RHCT_ISA_NODE_STRUCTURE_VERSION;
    RhctIsaStrNode->IsaLength = AsciiStrLen (IsaStrInfo->IsaStr) + 1;
    CopyMem (RhctIsaStrNode->Isa, IsaStrInfo->IsaStr, RhctIsaStrNode->IsaLength);

    RhctNode += NodeHelper->Size;
  }

  //
  // RHCT CMO nodes
  //
  for (Index = 0; Index < Private->NumRiscVCmoInfos; Index++) {
    RhctCmoNode = (EFI_ACPI_6_6_RHCT_CMO_NODE *) RhctNode;
    NodeHelper = &CmoNodeHelpers[Index];
    CmoInfo = (RISCV_CMO_INFO *) NodeHelper->Info;

    RhctCmoNode->Node.Type = EFI_ACPI_6_6_RHCT_NODE_TYPE_CMO;
    RhctCmoNode->Node.Length = NodeHelper->Size;
    RhctCmoNode->Node.Revision = EFI_ACPI_6_6_RHCT_CMO_NODE_STRUCTURE_VERSION;
    RhctCmoNode->Reserved = 0;
    // Each of these values in RHCT CMO node is the exponent of a power of 2.
    RhctCmoNode->CbomBlockSize = (CmoInfo->CbomBlockSize == 0) ? 0 : Log2 (CmoInfo->CbomBlockSize);
    RhctCmoNode->CbopBlockSize = (CmoInfo->CbopBlockSize == 0) ? 0 : Log2 (CmoInfo->CbopBlockSize);
    RhctCmoNode->CbozBlockSize = (CmoInfo->CbozBlockSize == 0) ? 0 : Log2 (CmoInfo->CbozBlockSize);

    RhctNode += NodeHelper->Size;
  }

  //
  // RHCT MMU nodes
  //
  for (Index = 0; Index < Private->NumRiscVMmuInfos; Index++) {
    RhctMmuNode = (EFI_ACPI_6_6_RHCT_MMU_NODE *) RhctNode;
    NodeHelper = &MmuNodeHelpers[Index];
    MmuInfo = (RISCV_MMU_INFO *) NodeHelper->Info;

    RhctMmuNode->Node.Type = EFI_ACPI_6_6_RHCT_NODE_TYPE_MMU;
    RhctMmuNode->Node.Length = NodeHelper->Size;
    RhctMmuNode->Node.Revision = EFI_ACPI_6_6_RHCT_MMU_NODE_STRUCTURE_VERSION;
    RhctMmuNode->Reserved = 0;
    RhctMmuNode->MmuType = (UINT8) MmuInfo->MmuType;

    RhctNode += NodeHelper->Size;
  }

  //
  // RHCT Hart Info nodes
  //
  for (Index = 0; Index < Private->NumRiscVHartInfos; Index++) {
    RhctHartInfoNode = (EFI_ACPI_6_6_RHCT_HART_INFO_NODE *) RhctNode;
    HartInfo = (RISCV_HART_INFO *) HartInfoNodeHelpers[Index].Info;

    RhctHartInfoNode->Node.Type = EFI_ACPI_6_6_RHCT_NODE_TYPE_HART_INFO;
    RhctHartInfoNode->Node.Length = HartInfoNodeHelpers[Index].Size;
    RhctHartInfoNode->Node.Revision = EFI_ACPI_6_6_RHCT_HART_INFO_NODE_STRUCTURE_VERSION;
    RhctHartInfoNode->NumOffsets = HartInfo->NumValidInfos;
    RhctHartInfoNode->Uid = HartInfo->Id;

    OffsetIndex = 0;
    //
    // Offset of ISA String node
    //
    NodeHelper = FindNodeHelperWithMatchingInfo (IsaStrNodeHelpers,
                                                 Private->NumRiscVIsaStrInfos,
                                                 HartInfo->IsaStrInfo);
    if (NodeHelper == NULL) {
      DEBUG ((DEBUG_ERROR, "%a: Hart %u: Cannot find matching ISA String node helper\n",
              __func__, HartInfo->Id));
      return EFI_NOT_FOUND;
    }
    RhctHartInfoNode->Offsets[OffsetIndex] = NodeHelper->Offset;
    OffsetIndex++;

    //
    // Offset of CMO node
    //
    NodeHelper = FindNodeHelperWithMatchingInfo (CmoNodeHelpers,
                                                 Private->NumRiscVCmoInfos,
                                                 HartInfo->CmoInfo);
    if (NodeHelper != NULL) {
      RhctHartInfoNode->Offsets[OffsetIndex] = NodeHelper->Offset;
      OffsetIndex++;
    }

    //
    // Offset of MMU node
    //
    NodeHelper = FindNodeHelperWithMatchingInfo (MmuNodeHelpers,
                                                 Private->NumRiscVMmuInfos,
                                                 HartInfo->MmuInfo);
    if (NodeHelper == NULL) {
      DEBUG ((DEBUG_ERROR, "%a: Hart %u: Cannot find matching MMU node helper\n",
              __func__, HartInfo->Id));
      return EFI_NOT_FOUND;
    }
    RhctHartInfoNode->Offsets[OffsetIndex] = NodeHelper->Offset;
    OffsetIndex++;

    RhctNode += HartInfoNodeHelpers[Index].Size;
  }

  return EFI_SUCCESS;
}
