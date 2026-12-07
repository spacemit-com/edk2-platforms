/** @file K3 PCIe ACPI status worker private declarations. */

#ifndef K3_ACPI_DSDT_PCIE_STATUS_LIB_H_
#define K3_ACPI_DSDT_PCIE_STATUS_LIB_H_

#include <Base.h>

typedef struct {
  UINT8      HostReadyMask;
  VOID       *AcpiDsdtFixup;
} K3_ACPI_DSDT_PCIE_STATUS_PRIVATE;

#endif
