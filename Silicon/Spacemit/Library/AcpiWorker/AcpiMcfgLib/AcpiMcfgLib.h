/** @file
  ACPI worker: generate MCFG

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __ACPI_MCFG_LIB_H__
#define __ACPI_MCFG_LIB_H__

#include <Library/PciRootBrdigeResourceConfig.h>

typedef struct {
  PCI_ROOT_BRIDGE_RESOURCE_CONFIG_ARRAY   *PciRbResConfig;

  VOID                                    **AcpiMcfg;   // A pointer to the pointer to MADT
} ACPI_MCFG_WORKER_PRIVATE;

EFI_STATUS
EFIAPI
McfgConstruct (
  IN OUT    VOID                        *Mcfg,
  IN        UINTN                       McfgSize,
  IN CONST  ACPI_MCFG_WORKER_PRIVATE    *Private
  );

#endif /* ifndef __ACPI_MCFG_LIB_H__ */
