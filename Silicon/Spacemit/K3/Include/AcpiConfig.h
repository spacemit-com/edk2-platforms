/** @file

  Shared definition of the AcpiConfigNvData UEFI variable.

  The ACPI / Device Tree preference is persisted in this variable and consumed
  by AcpiConfigDxe (runtime dispatch) and edited by PlatformConfigDxe (menu).
  Both drivers include this header so the variable name, attribute, structure,
  and field values stay in sync and cannot drift apart.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __ACPI_CONFIG_H__
#define __ACPI_CONFIG_H__

#include <Uefi/UefiMultiPhase.h>

// ACPI_CONFIG_ACPI_PREF_DEFAULT expands to FixedPcdGetBool (), so PcdLib.h is
// required.  The VFR compiler preprocessor runs with VFRCOMPILE defined and
// cannot include library headers, so skip it there (the default value is
// expanded through the PCD macros emitted for the VFR, not through this header).
#ifndef VFRCOMPILE
#include <Library/PcdLib.h>
#endif // VFRCOMPILE

#define ACPI_CONFIG_NV_DATA_VARIABLE_NAME       L"AcpiConfigNvData"
#define ACPI_CONFIG_NV_DATA_VARIABLE_ATTRIBUTE  EFI_VARIABLE_NON_VOLATILE | \
                                                EFI_VARIABLE_BOOTSERVICE_ACCESS | \
                                                EFI_VARIABLE_RUNTIME_ACCESS

#define ACPI_CONFIG_ACPI_PREF_DEFAULT  FixedPcdGetBool (PcdAcpiPrefDefault)
#define ACPI_PREF_DT                   0x0
#define ACPI_PREF_ACPI                 0x1

#pragma pack (1)
typedef struct {
  UINT8    AcpiPref;
} ACPI_CONFIG_NV_DATA;
#pragma pack ()

#endif // __ACPI_CONFIG_H__
