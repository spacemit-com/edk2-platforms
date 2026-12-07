/** @file
  ACPI worker: Fix up DesignWare PCIe related objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __ACPI_DSDT_DW_PCIE_LIB_H__
#define __ACPI_DSDT_DW_PCIE_LIB_H__

#include <Library/DesignWarePcieControllerConfig.h>
#include <Library/DesignWarePcieEcamModeLib.h>
#include <Library/PciRootBrdigeResourceConfig.h>

typedef struct {
  DW_PCIE_ECAM_MODE                       EcamMode;

  PCI_ROOT_BRIDGE_RESOURCE_CONFIG_ARRAY   *PciRbResConfig;
  DW_PCIE_CONTROLLER_CONFIGS              *DwPcieConfig;

  VOID                                    *AcpiDsdtRootNode;
  VOID                                    *AcpiDsdtFixup;   // A pointer to the DSDT after fixup.
} ACPI_DSDT_DW_PCIE_WORKER_PRIVATE;

EFI_STATUS
EFIAPI
AmlDsdtDwPcieFixup (
  IN CONST  ACPI_DSDT_DW_PCIE_WORKER_PRIVATE  *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER       **DsdtFixup
  );

#endif /* ifndef __ACPI_DSDT_DW_PCIE_LIB_H__ */
