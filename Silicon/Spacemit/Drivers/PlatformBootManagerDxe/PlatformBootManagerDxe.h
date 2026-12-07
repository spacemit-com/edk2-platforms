/** @file

  Copyright (c) 2026, Spacemit Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __PLATFORM_BOOT_MANAGER_DXE_H__
#define __PLATFORM_BOOT_MANAGER_DXE_H__

#include <Base.h>
#include <Uefi.h>
#include <IndustryStandard/Scsi.h>
#include <Guid/GlobalVariable.h>
#include <Library/BaseLib.h>
#include <Library/UefiLib.h>
#include <Library/PcdLib.h>
#include <Library/DebugLib.h>
#include <Library/DevicePathLib.h>
#include <Library/PrintLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootManagerLib.h>
#include <Library/UefiScsiLib.h>
#include <Library/SecurityManagementLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/GenericBdsLib.h>
#include <Protocol/ReportStatusCodeHandler.h>
#include <Protocol/FirmwareVolume2.h>
#include <Protocol/PlatformBootManager.h>
#include <Protocol/PciIo.h>
#include <Protocol/SimpleFileSystem.h>
#include <Protocol/DiskInfo.h>
#include <Protocol/ScsiIo.h>
#include <Protocol/ScsiPassThru.h>
#include <Protocol/ScsiPassThruExt.h>

#define MAX_STRING_LEN    0x200

//
// Per SCSI spec, EFI_SCSI_INQUIRY_DATA.Reserved_5_95[3 - 10] has the
// Vendor identification. EFI_SCSI_INQUIRY_DATA.Reserved_5_95[11 - 26]
// has the product identification
//
#define VENDOR_IDENTIFICATION_OFFSET   3
#define VENDOR_IDENTIFICATION_LENGTH   8
#define PRODUCT_IDENTIFICATION_OFFSET  11
#define PRODUCT_IDENTIFICATION_LENGTH  16

//
// Status code definitions
//
#define STATUS_CODE_BDS_LOAD_IMAGE          FixedPcdGet32(PcdProgressCodeOsLoaderLoad)
#define STATUS_CODE_BDS_START_IMAGE         FixedPcdGet32(PcdProgressCodeOsLoaderStart)
#define STATUS_CODE_BDS_LOAD_IMAGE_FAILURE \
  (EFI_SOFTWARE_DXE_BS_DRIVER | EFI_SW_DXE_BS_EC_BOOT_OPTION_LOAD_ERROR)
#define STATUS_CODE_BDS_START_IMAGE_FAILURE \
  (EFI_SOFTWARE_DXE_BS_DRIVER | EFI_SW_DXE_BS_EC_BOOT_OPTION_FAILED)

//
// Macro for freeing allocated memory pool safely.
//
#define SAFE_FREE_POOL(a) \
  do {                    \
    if ((a) != NULL) {    \
      FreePool ((a));     \
      (a) = NULL;         \
    }                     \
  } while (FALSE)

/**
  Check whether the additional condition of an OS loader entry is satisfied.

  When this callback is NULL, the entry carries no additional condition to be
  checked. When this callback is not NULL, it is invoked before the loader file
  FilePath of the entry is opened, and the entry is skipped when it returns FALSE.

  @param[in]  Handle      The handle on which EFI_SIMPLE_FILE_SYSTEM_PROTOCOL is
                          installed.

  @retval TRUE    The additional condition is satisfied.
  @retval FALSE   The additional condition is not satisfied.

**/
typedef
BOOLEAN
(*UEFI_OS_LOADER_CALLBACK) (
  IN EFI_HANDLE  Handle
  );

//
// Struct to describe a known UEFI OS loader
//
typedef struct {
  CONST CHAR16             *FilePath;     // Loader file path relative to the ESP root.
  CONST CHAR16             *Description;  // Friendly name shown for this OS loader.
  UEFI_OS_LOADER_CALLBACK  Callback;      // Optional callback; returns FALSE to skip this entry.
} UEFI_OS_LOADER_DESC;

extern EFI_GUID   mBmAutoCreateBootOptionGuid;

/**
  Get the device name string.

  The caller is responsible for freeing the returned NULL-terminated Unicode string.

  @param[in]  FullPath    A pointer to the full device path of a file system.

  @return  A pointer to the allocated, NULL-terminated Unicode string.

**/
typedef
CHAR16 *
(*GET_DEVICE_NAME_STRING) (
  IN EFI_DEVICE_PATH_PROTOCOL  *FullPath
  );

/**
  Return TRUE when the boot option is auto-created instead of manually added.

  @param[in]  BootOption    Pointer to the boot option to check.

  @retval TRUE  The boot option is auto-created.
  @retval FALSE The boot option is manually added.

**/
BOOLEAN
BmIsAutoCreateBootOption (
  IN EFI_BOOT_MANAGER_LOAD_OPTION   *BootOption
  );

/**
  Return the boot description for the controller.

  @param Handle                Controller handle.

  @return  The description string.
**/
CHAR16 *
BmGetBootDescription (
  IN EFI_HANDLE  Handle
  );

/**
  Check whether the volume holds an openRuyi OS installation.

  \\EFI\\BOOT\\BOOTRISCV64.EFI alone cannot identify openRuyi, because it is the
  removable media fallback name shared by many distributions. The \\openruyi
  directory is required in addition. Only the presence of that path is checked, so
  a file of the same name satisfies the check as well.

  @param[in]  Handle      The handle on which EFI_SIMPLE_FILE_SYSTEM_PROTOCOL is
                          installed.

  @retval TRUE    The volume holds an openRuyi OS installation.
  @retval FALSE   The volume does not hold an openRuyi OS installation.

**/
BOOLEAN
IsOpenRuyiPresent (
  IN EFI_HANDLE  Handle
  );

#endif // __PLATFORM_BOOT_MANAGER_DXE_H__
