/** @file
  ACPI worker: generate RHCT and fix up CPU objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __ACPI_RHCT_DSDT_CPU_LIB_H__
#define __ACPI_RHCT_DSDT_CPU_LIB_H__

#include <Base.h>
#include <IndustryStandard/Acpi.h>

#define CPU_ASL_PATH_BUF_SIZE   25    // "\_SB.CLxx.CLxx.CLxx.CPxx" max, with NULL terminator

typedef struct {
  CHAR8   *IsaStr;
} RISCV_ISA_STRING_INFO;

typedef struct {
  UINTN   CbomBlockSize;    // in bytes
  UINTN   CbopBlockSize;    // in bytes
  UINTN   CbozBlockSize;    // in bytes
} RISCV_CMO_INFO;

typedef enum {
  // No Sv32 here. These values follow the RHCT MMU type definitions in ACPI
  // spec v6.6. Here we use -1 to represent an invalid MMU type.
  RiscVMmuTypeInvalid   = -1,
  RiscVMmuTypeSv39      = EFI_ACPI_6_6_RHCT_MMU_TYPE_SV39,
  RiscVMmuTypeSv48      = EFI_ACPI_6_6_RHCT_MMU_TYPE_SV48,
  RiscVMmuTypeSv57      = EFI_ACPI_6_6_RHCT_MMU_TYPE_SV57,
} RISCV_MMU_TYPE;

typedef struct {
  RISCV_MMU_TYPE    MmuType;
} RISCV_MMU_INFO;

typedef struct {
  LIST_ENTRY    Link;

  VOID          *Info;  // A pointer to a hart capability info structure
                        // (RISCV_ISA_STRING_INFO, RISCV_CMO_INFO, RISCV_MMU_INFO, ...)
} RISCV_HART_CAPABILITY_INFO_LIST_ENTRY;

#define LIST_ENTRY_TO_RISCV_HART_CAPABILITY_INFO_LIST_ENTRY(Entry) \
  BASE_CR (Entry, RISCV_HART_CAPABILITY_INFO_LIST_ENTRY, Link)

#define LIST_ENTRY_TO_RISCV_ISA_STRING_INFO(Entry)    \
  (RISCV_ISA_STRING_INFO *)((LIST_ENTRY_TO_RISCV_HART_CAPABILITY_INFO_LIST_ENTRY (Entry))->Info)
#define LIST_ENTRY_TO_RISCV_CMO_INFO(Entry)           \
  (RISCV_CMO_INFO *)((LIST_ENTRY_TO_RISCV_HART_CAPABILITY_INFO_LIST_ENTRY (Entry))->Info)
#define LIST_ENTRY_TO_RISCV_MMU_INFO(Entry)           \
  (RISCV_MMU_INFO *)((LIST_ENTRY_TO_RISCV_HART_CAPABILITY_INFO_LIST_ENTRY (Entry))->Info)

typedef struct {
  LIST_ENTRY                Link;

  UINTN                     Id;
  UINTN                     NumValidInfos;
  RISCV_ISA_STRING_INFO     *IsaStrInfo;
  RISCV_CMO_INFO            *CmoInfo;
  RISCV_MMU_INFO            *MmuInfo;

  CHAR8                     AslPath[CPU_ASL_PATH_BUF_SIZE];

  BOOLEAN                   IsEnabled;
} RISCV_HART_INFO;

#define LIST_ENTRY_TO_RISCV_HART_INFO(Entry)  \
  BASE_CR (Entry, RISCV_HART_INFO, Link)

typedef struct {
  UINTN         TimeBaseFreq;

  LIST_ENTRY    RiscVHartInfoList;
  UINTN         NumRiscVHartInfos;

  LIST_ENTRY    RiscVIsaStrInfoList;
  UINTN         NumRiscVIsaStrInfos;
  LIST_ENTRY    RiscVCmoInfoList;
  UINTN         NumRiscVCmoInfos;
  LIST_ENTRY    RiscVMmuInfoList;
  UINTN         NumRiscVMmuInfos;

  LIST_ENTRY    *CpuMapInfoList;

  VOID          **AcpiRhct;         // A pointer to the pointer to RHCT

  VOID          *AcpiDsdtRootNode;
  VOID          *AcpiDsdtFixup;     // A pointer to the DSDT after fixup.
} ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE;

//
// A helper structure to construct RHCT nodes.
//
typedef struct {
  UINTN     Size;       // Size of the node.
  UINTN     Offset;     // Offset of the node relative to the start of RHCT.
  VOID      *Info;      // Pointer to the info structure for this node.
} RHCT_NODE_HELPER;

EFI_STATUS
EFIAPI
FdtGetRiscVCpuInfos (
  IN CONST  VOID                                  *Fdt,
  IN OUT    ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE	    *Private
  );

VOID
EFIAPI
FdtReleaseRiscVCpuInfos (
  IN OUT    ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE     *Private
  );

VOID
EFIAPI
RhctFillNodeHelpersWithInfos (
  IN OUT    RHCT_NODE_HELPER                      *NodeHelpers,
  IN        UINTN                                 NumNodeHelpers,
  IN CONST  ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE     *Private
  );

EFI_STATUS
EFIAPI
RhctConstruct (
  IN OUT    VOID                                  *Rhct,
  IN        UINTN                                 RhctSize,
  IN CONST  ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE     *Private,
  IN CONST  RHCT_NODE_HELPER                      *NodeHelpers
  );

EFI_STATUS
EFIAPI
AmlDsdtCpuFixup (
  IN CONST  ACPI_RHCT_DSDT_CPU_WORKER_PRIVATE     *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER           **DsdtFixup
  );

#endif /* ifndef __ACPI_RHCT_DSDT_CPU_LIB_H__ */
