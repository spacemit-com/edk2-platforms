/** @file
  ACPI worker: generate RISC-V MADT and fix up interrupt controller objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __ACPI_RISCV_MADT_DSDT_INTC_LIB_H__
#define __ACPI_RISCV_MADT_DSDT_INTC_LIB_H__

#include <Base.h>

#define FDT_PATH_BUF_SIZE         128
#define INTC_ASL_PATH_BUF_SIZE    10    // "\_SB.xxxx", with NULL terminator

typedef enum {
  RiscVCpuExtIntcTypeInvalid = 0,
  RiscVCpuExtIntcTypeImsic,
  RiscVCpuExtIntcTypeAplic,
  RiscVCpuExtIntcTypePlic,
} RISCV_CPU_EXT_INTC_TYPE;

typedef struct {
  UINT64  Addr;
  UINT64  Size;
} RISCV_CPU_EXT_INTC_IMSIC_INFO;

typedef struct {
  UINT8   AplicId;
  UINT16  IdcId;
} RISCV_CPU_EXT_INTC_APLIC_INFO;

typedef struct {
  UINT8   PlicId;
  UINT16  ContextId;
} RISCV_CPU_EXT_INTC_PLIC_INFO;

typedef union {
  RISCV_CPU_EXT_INTC_IMSIC_INFO   Imsic;
  RISCV_CPU_EXT_INTC_APLIC_INFO   Aplic;
  RISCV_CPU_EXT_INTC_PLIC_INFO    Plic;
} RISCV_CPU_EXT_INTC_INFO;

// Structure to store the information of "riscv,cpu-intc" node in FDT.
typedef struct {
  LIST_ENTRY    Link;

  // Information of the parent cpu node.
  UINT32        HartId;       // "reg" property
  BOOLEAN       IsEnabled;    // "status" property

  // Information of the external interrupt controller connecting to this cpu.
  RISCV_CPU_EXT_INTC_TYPE   ExtIntcType;
  RISCV_CPU_EXT_INTC_INFO   ExtIntcInfo;
} RISCV_CPU_INTC_INFO;

#define LIST_ENTRY_TO_RISCV_CPU_INTC_INFO(Entry)  \
  BASE_CR (Entry, RISCV_CPU_INTC_INFO, Link)

typedef struct {
  UINT64    Addr;
  UINT64    Size;
} RISCV_IMSIC_GROUP;

typedef struct {
  INTN                    FdtNodeOffset;

  UINT32                  NumSupervisorIntIds;
  UINT32                  NumGuestIntIds;
  UINT32                  GuestIndexBits;
  UINT32                  HartIndexBits;
  UINT32                  GroupIndexBits;
  UINT32                  GroupIndexShift;

  RISCV_IMSIC_GROUP       *Groups;
  UINTN                   NumGroups;

  RISCV_CPU_INTC_INFO     **TargetCpuIntcs;
  UINTN                   NumTargetCpuIntcs;
} RISCV_IMSIC_INFO;

typedef enum {
  RiscVAplicModeInvalid = 0,
  RiscVAplicModeDirectToHart,   // Directly injects interrupts to Harts
  RiscVAplicModeWiredToMsi,     // Converts wired interrupts to MSIs
} RISCV_APLIC_MODE;

typedef struct {
  LIST_ENTRY              Link;

  INTN                    FdtNodeOffset;
  CHAR8                   FdtPath[FDT_PATH_BUF_SIZE];

  UINT64                  Addr;
  UINT64                  Size;

  UINT32                  NumExtIrqSrcs;

  RISCV_APLIC_MODE        Mode;

  // Only be used when Mode is DirectToHart.
  RISCV_CPU_INTC_INFO     **TargetCpuIntcs;
  UINTN                   NumTargetCpuIntcs;

  UINTN                   Id;

  UINT32                  GsiBase;
  CHAR8                   AslPath[INTC_ASL_PATH_BUF_SIZE];
} RISCV_APLIC_INFO;

#define LIST_ENTRY_TO_RISCV_APLIC_INFO(Entry)   \
  BASE_CR (Entry, RISCV_APLIC_INFO, Link)

typedef struct {
  LIST_ENTRY              Link;

  INTN                    FdtNodeOffset;
  CHAR8                   FdtPath[FDT_PATH_BUF_SIZE];

  UINT64                  Addr;
  UINT64                  Size;

  UINT32                  NumExtIrqSrcs;
  UINT32                  MaxPriority;

  RISCV_CPU_INTC_INFO     **TargetCpuIntcs;
  UINTN                   NumTargetCpuIntcs;

  UINTN                   Id;
  UINT32                  GsiBase;
  CHAR8                   AslPath[INTC_ASL_PATH_BUF_SIZE];
} RISCV_PLIC_INFO;

#define LIST_ENTRY_TO_RISCV_PLIC_INFO(Entry)   \
  BASE_CR (Entry, RISCV_PLIC_INFO, Link)

typedef struct {
  LIST_ENTRY            CpuIntcInfoList;
  UINTN                 NumCpuIntcInfos;

  RISCV_IMSIC_INFO      *ImsicInfo;

  LIST_ENTRY            AplicInfoList;
  UINTN                 NumAplicInfos;

  LIST_ENTRY            PlicInfoList;
  UINTN                 NumPlicInfos;

  VOID                  **AcpiMadt;         // A pointer to the pointer to MADT

  VOID                  *AcpiDsdtRootNode;
  VOID                  *AcpiDsdtFixup;     // A pointer to the DSDT after fixup
} ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE;

EFI_STATUS
EFIAPI
FdtGetRiscVIntcInfos (
  IN CONST  VOID                                        *Fdt,
  IN OUT    ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE    *Private
  );

VOID
EFIAPI
FdtReleaseRiscVIntcInfos (
  IN OUT  ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE    *Private
  );

EFI_STATUS
EFIAPI
MadtConstruct (
  IN OUT    VOID                                        *Madt,
  IN        UINTN                                       MadtSize,
  IN CONST  ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE    *Private
  );

EFI_STATUS
EFIAPI
AmlDsdtIntcFixup (
  IN CONST  ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE    *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER                 **DsdtFixup
  );

#endif /* ifndef __ACPI_RISCV_MADT_DSDT_INTC_LIB_H__ */
