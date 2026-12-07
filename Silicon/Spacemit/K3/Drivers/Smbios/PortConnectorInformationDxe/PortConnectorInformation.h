/** @file
*
*  Copyright (c) 2025, Spacemit Limited. All rights reserved.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
*
**/

#ifndef _PROT_CONNECTOR_INFORMATION_H
#define _PROT_CONNECTOR_INFORMATION_H

#include <Uefi.h>
#include <Protocol/Smbios.h>
#include <IndustryStandard/SmBios.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseLib.h>
#include <Library/PcdLib.h>

typedef struct {
  SMBIOS_TABLE_TYPE8  Type8Data;
  CONST CHAR8         *InternalRefDesignator;
  CONST CHAR8         *ExternalRefDesignator;
  BOOLEAN             (*ShouldReport)(VOID);  // Optional: NULL = always report
} K3_PORT_CONNECTOR_INFO;

#endif
