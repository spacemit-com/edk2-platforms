/** @file
  A hook-in library for modules depending on gEdkiiPlatformHasDeviceTreeGuid

  Plugging this library instance into the DXE Driver which installs gFdtTableGuid
  into EFI System Configuration Table depend on the platform's dynamic decision
  whether to expose an DT-based hardware description to the operating system.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <Uefi.h>

EFI_STATUS
EFIAPI
PlatformHasDeviceTreeInitialize (
  VOID
  )
{
  //
  // Do nothing, just imbue the DXE Driver which installs gFdtTableGuid
  // dependency on gEdkiiPlatformHasDeviceTreeGuid.
  //
  return EFI_SUCCESS;
}
