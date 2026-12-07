/** @file

  Copyright (c) 2025 - 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __GENERIC_BDS_LIB_H__
#define __GENERIC_BDS_LIB_H__

//
// Boot category variable name and attribute
//
#define EFI_BOOT_CATEGORY_ORDER_VARIABLE_NAME       L"BootCategoryOrder"
#define EFI_BOOT_CATEGORY_ORDER_VARIABLE_ATTRIBUTE  EFI_VARIABLE_NON_VOLATILE | \
                                                    EFI_VARIABLE_BOOTSERVICE_ACCESS | \
                                                    EFI_VARIABLE_RUNTIME_ACCESS

//
// Boot category type definitions.
//
typedef enum {
  EfiBootCategoryHdd = 0,
  EfiBootCategoryCdrom,
  EfiBootCategoryPxe,
  EfiBootCategoryUsb,
  EfiBootCategoryOther,
  EfiBootCategoryMax
} EFI_BOOT_CATEGORY;

/**
  Get boot category value by specificed boot option device path.

  @param[in]  DevicePath    Pointer to the boot option device path.

  @retval Boot category value by specificed boot option device path.

**/
UINT8
EFIAPI
GenericBdsLibGetBootCategoryByDevicePath (
  IN CONST EFI_DEVICE_PATH_PROTOCOL  *DevicePath
  );

/**
  Get the next device path node instance specified by type and subtype
  in the input device path.

  @param[in]  DevicePath    Pointer to the input device path.
  @param[in]  Type          The type field of device path node to be specified.
  @param[in]  SubType       The subtype field of device path node to be specified.

  @retval Pointer to next path node instance.
          If NULL, the device path node was not found.

**/
EFI_DEVICE_PATH_PROTOCOL *
EFIAPI
GenericBdsLibGetNextDevicePathNode (
  IN EFI_DEVICE_PATH_PROTOCOL   *DevicePath,
  IN UINT8                      Type,
  IN UINT8                      SubType
  );

/**
  Get the last partition device path node instance.

  @param[in]  DevicePath    Pointer to the input device path.

  @retval Pointer to the last partition device path node instance.
          If NULL, the partition device path node was not found.

**/
HARDDRIVE_DEVICE_PATH *
EFIAPI
GenericBdsLibGetLastPartitionDevicePathNode (
  IN EFI_DEVICE_PATH_PROTOCOL   *DevicePath
  );

/**
  Vailidate the specified boot option device path is hdd short form device path.

  @param[in]  DevicePath    Pointer to the specified boot option device path.

  @retval TRUE  - Valid the device path instance.
          FALSE - Invalid the device path instance.

**/
BOOLEAN
EFIAPI
GenericBdsLibValiateHddShortDevicePath (
  IN CONST EFI_DEVICE_PATH_PROTOCOL  *DevicePath
  );

/**
  Creates a copy device path by removing SecondDevicePath from FirstDevicePath.

  This function walks FirstDevicePath to find the node at which SecondDevicePath
  starts, and returns a newly allocated device path holding all nodes before that
  node, terminated with an end-entire node.

  If FirstDevicePath is an invalid device path or has only the end-entire node,
  returns NULL.
  If SecondDevicePath is NULL or has only the end-entire node, creats a copy of
  FirstDevicePath.
  If SecondDevicePath is an invalid device path, returns NULL.
  If the size of SecondDevicePath is greater than the size of FirstDevicePath,
  returns NULL.
  If SecondDevicePath starts from the first node of FirstDevicePath, returns NULL.
  If memory allocates failed, returns NULL.

  The caller is responsible for freeing the returned device path with FreePool().

  @param[in]  FirstDevicePath     A pointer to the device path to be copied.
  @param[in]  SecondDevicePath    Optional pointer to the device path to be removed.

  @return A pointer to the newly allocated device path.

**/
EFI_DEVICE_PATH_PROTOCOL *
EFIAPI
GenericBdsLibDuplicateParentDevicePath (
  IN CONST EFI_DEVICE_PATH_PROTOCOL  *FirstDevicePath,
  IN CONST EFI_DEVICE_PATH_PROTOCOL  *SecondDevicePath  OPTIONAL
  );

/**
  Creates a copy of the device path with trimming off its last node.

  This function locates the last node of DevicePath that is not the end-entire node,
  and returns a newly allocated device path that holds all the nodes before it,
  terminated with an end-entire node.

  If DevicePath is an invalid device path, returns NULL.
  If memory allocates failed, returns NULL.
  If DevicePath has only the end-entire node, returns an end-entire node device path.

  The caller is responsible for freeing the returned device path with FreePool().

  @param[in]  DevicePath    A pointer to the device path.

  @return A pointer to the newly allocated device path.

**/
EFI_DEVICE_PATH_PROTOCOL *
EFIAPI
GenericBdsLibTrimLastDevicePathNode (
  IN CONST EFI_DEVICE_PATH_PROTOCOL  *DevicePath
  );

/**
  Get the physical device block I/O handle that hosts the specified device path.

  This function walks DevicePath up one node at a time and looks for an
  EFI_BLOCK_IO_PROTOCOL instance on every device path it passes by, until the
  physical device block I/O handle is found.

  @param[in]  DevicePath    A pointer to the device path.

  @retval NULL    DevicePath is an invalid device path.
  @retval NULL    DevicePath has only the end-entire node.
  @retval NULL    memory allocates failed.
  @retval NULL    The physical device block I/O handle is not found.
  @retval Other   The physical device block I/O handle.

**/
EFI_HANDLE
EFIAPI
GenericBdsLibGetPhysicalDeviceBlockIoHandle (
  IN CONST EFI_DEVICE_PATH_PROTOCOL  *DevicePath
  );

/**
  Normalize a file path string by ensuring it starts with a backslash,
  removing consecutive duplicate backslashes, and stripping the trailing
  backslash.

  The caller is responsible for freeing the returned string with FreePool().

  @param[in] PathName  The file path string to normalize.

  @retval NULL    PathName is NULL, empty, or memory allocation failed.
  @retval Other   A pointer to the newly allocated normalized path string.

**/
CHAR16 *
EFIAPI
GenericBdsLibRegularFilePathName (
  IN CHAR16     *PathName
  );

/**
  Extract and concatenate all file path names from consecutive
  MEDIA_FILEPATH_DP device path nodes, then return the normalized
  result.

  This function locates the first MEDIA_FILEPATH_DP node in the given
  device path, concatenates the PathName of all consecutive file path
  nodes separated by backslashes, and normalizes the combined string
  via GenericBdsLibRegularFilePathName().

  The caller is responsible for freeing the returned string with FreePool().

  @param[in] DevicePath  A pointer to the device path protocol instance.

  @retval NULL    No MEDIA_FILEPATH_DP node found, or memory allocation failed.
  @retval Other   A pointer to the newly allocated normalized file path string.

**/
CHAR16 *
EFIAPI
GenericBdsLibGetFilePathName (
  IN EFI_DEVICE_PATH_PROTOCOL   *DevicePath
  );

/**
  Validate the PE image specified by the file handle.

  @param[in]  FileHandle        The file handle to be validated.
  @param[out] FileBuffer        Optional a pointer to buffer to store file content.
                                The buffer is allocated by this routine and it is the
                                responsibility of the caller to free the memory allocated.
  @param[out] FileBufferSize    Optional a pointer to buffer to store the file content.
                                If FileBuffer is not NULL, FileBufferSize must be not NULL too.

  @retval EFI_SUCCESS           The PE image is valid and read file successfully if FileBuffer
                                is not NULL.
  @retval EFI_INVALID_PARAMETER One of the input parameters is invalid.
  @retval EFI_OUT_OF_RESOURCES  Allocate memory failed.
  @retval EFI_DEVICE_ERROR      The file operations are failed.
  @retval Others                Other failures.

**/
EFI_STATUS
EFIAPI
GenericBdsLibValidatePeImage (
  IN  EFI_FILE_HANDLE           FileHandle,
  OUT VOID                      **FileBuffer    OPTIONAL,
  OUT UINT64                    *FileBufferSize OPTIONAL
  );

/**
  Duplicates boot option.

  The caller is responsible for allocating memory buffer for destination boot
  option.

  @param[in] DestinationBootOption  Destination boot option buffer.
  @param[in] SourceBootOption       Source boot option buffer.

  @retval EFI_SUCCESS               Boot option duplicated successfully.
  @retval EFI_INVALID_PARAMETER     Input is not correct.
  @retval Others                    Errors returned from EfiBootManagerInitializeLoadOption.

**/
EFI_STATUS
EFIAPI
GenericBdsLibDuplicateBootOption (
  OUT EFI_BOOT_MANAGER_LOAD_OPTION  *DestinationBootOption,
  IN  EFI_BOOT_MANAGER_LOAD_OPTION  *SourceBootOption
  );

#endif // __GENERIC_BDS_LIB_H__
