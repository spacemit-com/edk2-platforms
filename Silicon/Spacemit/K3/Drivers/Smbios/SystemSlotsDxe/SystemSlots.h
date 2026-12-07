/** @file
*
*  Copyright (c) 2025, Spacemit Limited. All rights reserved.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
*
**/

#ifndef _SYSTEM_SLOTS_H
#define _SYSTEM_SLOTS_H

#include <Uefi.h>
#include <Protocol/Smbios.h>
#include <IndustryStandard/SmBios.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseLib.h>
#include <Library/PcdLib.h>
#include <Library/PrintLib.h>
#include <Library/DesignWarePcieControllerConfig.h>

//
// TYPE9_BASE_LENGTH is the length of the fixed (formatted) portion of a
// SMBIOS Type 9 (System Slots) record, up to but excluding the trailing
// PeerGroups[1] variable-length array.
//
// This driver depends on an MdePkg IndustryStandard/SmBios.h whose
// SMBIOS_TABLE_TYPE9 already carries the SMBIOS 3.3.0+ peer-grouping
// extension members (DataBusWidth, PeerGroupingCount, PeerGroups). An MdePkg
// whose structure still ends at DeviceFunctionNumber would make both this
// OFFSET_OF and the DataBusWidth / PeerGroupingCount / PeerGroups references
// in SystemSlots.c fail to compile.
//
// PeerGroupingCount is always reported as 0, so no PeerGroups entry is ever
// written and the record's formatted area ends right after PeerGroupingCount.
// If PeerGroupingCount is ever set to a non-zero value, the buffer allocation
// (TotalSize) and Hdr.Length must also grow by sizeof (MISC_SLOT_PEER_GROUP)
// per entry; TYPE9_BASE_LENGTH alone would then under-allocate.
//
#define TYPE9_BASE_LENGTH  OFFSET_OF (SMBIOS_TABLE_TYPE9, PeerGroups)

#endif
