/** @file
  ACPI worker: Fix up RISC-V RPMI System MSI interrupt controller object in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __ACPI_DSDT_SYSMSI_LIB_H__
#define __ACPI_DSDT_SYSMSI_LIB_H__

#define FDT_PATH_BUF_SIZE   128

typedef struct {
  INTN          FdtNodeOffset;
  CHAR8         FdtPath[FDT_PATH_BUF_SIZE];

  UINTN         NumMsis;

  UINTN         GsiBase;
  CONST CHAR8   *AslPath;
} RPMI_SYSMSI_INFO;

typedef struct {
  RPMI_SYSMSI_INFO    *RpmiSysmsiInfo;

  VOID                *AcpiDsdtRootNode;
  VOID                *AcpiDsdtFixup;     // A pointer to the DSDT after fixup
} ACPI_DSDT_SYSMSI_WORKER_PRIVATE;

EFI_STATUS
EFIAPI
FdtGetRpmiSysmsiInfo (
  IN CONST  VOID                              *Fdt,
  IN OUT    ACPI_DSDT_SYSMSI_WORKER_PRIVATE   *Private
  );

VOID
EFIAPI
FdtReleaseRpmiSysmsiInfo (
  IN OUT  ACPI_DSDT_SYSMSI_WORKER_PRIVATE   *Private
  );

EFI_STATUS
EFIAPI
AmlDsdtSysmsiFixup (
  IN CONST  ACPI_DSDT_SYSMSI_WORKER_PRIVATE     *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER         **DsdtFixup
  );

#endif /* ifndef __ACPI_DSDT_SYSMSI_LIB_H__ */
