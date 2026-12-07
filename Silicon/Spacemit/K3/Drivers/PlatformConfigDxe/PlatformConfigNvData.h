/** @file

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __PLATFORM_CONFIG_NV_DATA_H__
#define __PLATFORM_CONFIG_NV_DATA_H__

//
// The ACPI / Device Tree preference is persisted in the AcpiConfigNvData
// variable, which AcpiConfigDxe reads at boot.  The variable name, attribute,
// structure, and field values are shared via Silicon/Spacemit/K3/Include/AcpiConfig.h
// so the menu and the runtime dispatch driver cannot drift apart.  This driver
// only provides the menu; the runtime dispatch is performed by AcpiConfigDxe.
//
#include <AcpiConfig.h>

#define PLATFORM_CONFIG_ACPI_PREF_DEFAULT  ACPI_CONFIG_ACPI_PREF_DEFAULT

// Single source of truth: reuse the GUID from the DEC so the VFR formset guid
// and the HiiAddPackages() package-list guid cannot drift apart.
#define PLATFORM_CONFIG_FORMSET_GUID  gSpacemitPlatformConfigFormsetGuid

#define PLATFORM_CONFIG_ROOT_FORM_ID  0x1
#define PLATFORM_CONFIG_ACPI_FORM_ID  0x2

#define KEY_VALUE_ACPIPREF  0x1000

#ifdef VFRCOMPILE
#define PLATFORM_CONFIG_NV_DATA_VARSTORE \
  efivarstore ACPI_CONFIG_NV_DATA, \
    attribute = ACPI_CONFIG_NV_DATA_VARIABLE_ATTRIBUTE, \
    name      = AcpiConfigNvData, \
    guid      = gSpacemitProductVariableGuid;
#endif // VFRCOMPILE

#endif // __PLATFORM_CONFIG_NV_DATA_H__
