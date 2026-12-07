/** @file
*  SMBIOS Processor Information for SpacemiT K3.
*  Fixed topology: 4 clusters, 16 cores total (8xX100 + 8xA100).
*
*  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef _PROCESSOR_SUBCLASS_DRIVER_H
#define _PROCESSOR_SUBCLASS_DRIVER_H

#include <Uefi.h>
#include <Protocol/Smbios.h>
#include <IndustryStandard/SmBios.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseLib.h>
#include <Library/PcdLib.h>
#include <Library/CustomizedRiscVSbiLib.h>
#include <Library/PrintLib.h>
#include <SmbiosProcessorSpecificData.h>

typedef struct {
  UINT32    L1ICache;  // KB
  UINT32    L1DCache;  // KB
  UINT32    L2Cache;   // KB
} K3_CACHE_SIZE;

#endif
