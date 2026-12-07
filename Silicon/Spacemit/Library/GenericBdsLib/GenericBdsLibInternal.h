/** @file

  Copyright (c) 2025 - 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __GENERIC_BDS_LIB_INTERNAL_H__
#define __GENERIC_BDS_LIB_INTERNAL_H__

#include <Uefi.h>
#include <Base.h>
#include <Library/BaseLib.h>
#include <Library/UefiLib.h>
#include <Library/DebugLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/DevicePathLib.h>
#include <Library/FileHandleLib.h>
#include <Library/UefiBootManagerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/GenericBdsLib.h>
#include <Protocol/DevicePath.h>
#include <Protocol/BlockIo.h>
#include <Protocol/SimpleFileSystem.h>

/**
  Get the boot category of the boot option from its BBS device type.

  @param[in]  BbsType    The BBS device type of the boot option, as defined by
                         the BIOS Boot Specification.

  @return The boot category corresponding to BbsType.

**/
UINT8
InternalGetBootCategoryFromBbsType (
  IN UINT16  BbsType
  );

/**
  Check whether the device path is the parent of another device path.

  This function compares the beginning of ChildPath with ParentPath, excluding
  the end-entire node of ParentPath. ParentPath is regarded as a parent of
  ChildPath if ChildPath starts with all the device path nodes held by
  ParentPath, which is also the case when the two device paths are identical.

  If ParentPath or ChildPath is NULL, returns FALSE.
  If ParentPath or ChildPath is an invalid device path, returns FALSE.
  If ParentPath contains only the end-entire node, returns FALSE.
  If ParentPath is larger than ChildPath, returns FALSE.

  @param[in]  ParentPath    Pointer to the device path to be checked as parent.
  @param[in]  ChildPath     Pointer to the device path to be checked as child.

  @retval TRUE    ParentPath is a parent of ChildPath.
  @retval FALSE   ParentPath is not a parent of ChildPath.

**/
BOOLEAN
InternalIsParentDevicePath (
  IN CONST EFI_DEVICE_PATH_PROTOCOL  *ParentPath,
  IN CONST EFI_DEVICE_PATH_PROTOCOL  *ChildPath
  );

#endif // __GENERIC_BDS_LIB_INTERNAL_H__
