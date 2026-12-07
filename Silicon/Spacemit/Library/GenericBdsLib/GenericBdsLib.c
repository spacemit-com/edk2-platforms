/** @file

  Copyright (c) 2025 - 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include "GenericBdsLibInternal.h"

/**
  Get boot category value by specificed boot option device path.

  @param[in]  DevicePath    Pointer to the boot option device path.

  @retval Boot category value by specificed boot option device path.

**/
UINT8
EFIAPI
GenericBdsLibGetBootCategoryByDevicePath (
  IN CONST EFI_DEVICE_PATH_PROTOCOL  *DevicePath
  )
{
  EFI_STATUS                  Status;
  EFI_HANDLE                  Handle;
  EFI_DEVICE_PATH_PROTOCOL    *Node;
  EFI_DEVICE_PATH_PROTOCOL    *Dp;
  EFI_BLOCK_IO_PROTOCOL       *BlockIo;
  VENDOR_DEVICE_PATH          *Vendor;
  MEDIA_RAM_DISK_DEVICE_PATH  *RamDisk;
  BOOLEAN                     HasCdrom;
  BOOLEAN                     HasPxe;
  BOOLEAN                     HasUsb;
  BOOLEAN                     HasHdd;

  HasCdrom = FALSE;
  HasPxe   = FALSE;
  HasUsb   = FALSE;
  HasHdd   = FALSE;

  if ((DevicePath == NULL) || (!IsDevicePathValid (DevicePath, 0))) {
    return EfiBootCategoryOther;
  }

  if (GenericBdsLibValiateHddShortDevicePath (DevicePath)) {
    return EfiBootCategoryHdd;
  }

  Dp = (EFI_DEVICE_PATH_PROTOCOL *)DevicePath;
  Status = gBS->LocateDevicePath (
                  &gEfiBlockIoProtocolGuid,
                  &Dp,
                  &Handle
                  );
  if (!EFI_ERROR (Status)) {
    Status = gBS->HandleProtocol (
                    Handle,
                    &gEfiBlockIoProtocolGuid,
                    (VOID **)&BlockIo
                    );
    if (!EFI_ERROR (Status) && (BlockIo != NULL) && (BlockIo->Media != NULL)) {
      if (BlockIo->Media->BlockSize == 0x800) {
        return EfiBootCategoryCdrom;
      }
    }
  }

  Dp = (EFI_DEVICE_PATH_PROTOCOL *)DevicePath;
  Status = gBS->LocateDevicePath (
                  &gEfiSimpleFileSystemProtocolGuid,
                  &Dp,
                  &Handle
                  );
  if (EFI_ERROR (Status)) {
    Dp = (EFI_DEVICE_PATH_PROTOCOL *)DevicePath;
    Status = gBS->LocateDevicePath (
                    &gEfiBlockIoProtocolGuid,
                    &Dp,
                    &Handle
                    );
  }

  if (!EFI_ERROR (Status)) {
    Dp = DevicePathFromHandle (Handle);
  } else {
    Dp = NULL;
  }

  if ((Dp == NULL) || (!IsDevicePathValid (Dp, 0))) {
    Dp = (EFI_DEVICE_PATH_PROTOCOL *)DevicePath;
  }

  for (Node = Dp;
       !IsDevicePathEndType (Node);
       Node = NextDevicePathNode (Node))
  {
    if ((DevicePathType (Node) == BBS_DEVICE_PATH) &&
        (DevicePathSubType (Node) == BBS_BBS_DP) &&
        (DevicePathNodeLength (Node) >= sizeof (BBS_BBS_DEVICE_PATH)))
    {
      return InternalGetBootCategoryFromBbsType (
               ((BBS_BBS_DEVICE_PATH *)Node)->DeviceType
               );
    }

    if (DevicePathType (Node) == MESSAGING_DEVICE_PATH) {
      switch (DevicePathSubType (Node)) {
        case MSG_MAC_ADDR_DP:
        case MSG_IPv4_DP:
        case MSG_IPv6_DP:
        case MSG_URI_DP:
          HasPxe = TRUE;
          break;

        case MSG_USB_DP:
        case MSG_USB_CLASS_DP:
        case MSG_USB_WWID_DP:
          HasUsb = TRUE;
          break;

        case MSG_SATA_DP:
        case MSG_NVME_NAMESPACE_DP:
        case MSG_NVME_OF_NAMESPACE_DP:
        case MSG_SD_DP:
        case MSG_EMMC_DP:
        case MSG_UFS_DP:
        case MSG_SCSI_DP:
        case MSG_ISCSI_DP:
        case MSG_FIBRECHANNEL_DP:
        case MSG_FIBRECHANNELEX_DP:
        case MSG_SASEX_DP:
          HasHdd = TRUE;
          break;

        case MSG_VENDOR_DP:
          Vendor = (VENDOR_DEVICE_PATH *)Node;
          if ((DevicePathNodeLength (Vendor) >= sizeof (VENDOR_DEVICE_PATH)) &&
              (CompareGuid (&Vendor->Guid, &gEfiSasDevicePathGuid) == TRUE))
          {
            HasHdd = TRUE;
          }
          break;

        default:
          break;
      }
      continue;
    }

    if (DevicePathType (Node) == MEDIA_DEVICE_PATH) {
      switch (DevicePathSubType (Node)) {
        case MEDIA_CDROM_DP:
          HasCdrom = TRUE;
          break;
        case MEDIA_HARDDRIVE_DP:
          HasHdd = TRUE;
          break;
        case MEDIA_RAM_DISK_DP:
          RamDisk = (MEDIA_RAM_DISK_DEVICE_PATH *)Node;
          if (DevicePathNodeLength (RamDisk) >= sizeof (MEDIA_RAM_DISK_DEVICE_PATH)) {
            if (CompareGuid (&RamDisk->TypeGuid, &gEfiVirtualCdGuid) ||
                CompareGuid (&RamDisk->TypeGuid, &gEfiPersistentVirtualCdGuid))
            {
              HasCdrom = TRUE;
            } else {
              HasHdd = TRUE;
            }
          }
          break;
        default:
          break;
      }
    }
  }

  if ((HasPxe == TRUE) && (HasCdrom == FALSE) && (HasHdd == FALSE)) {
    return EfiBootCategoryPxe;
  }

  if ((HasUsb == TRUE) && (HasCdrom == FALSE) && (HasPxe == FALSE)) {
    return EfiBootCategoryUsb;
  }

  if (HasCdrom == TRUE) {
    return EfiBootCategoryCdrom;
  }

  if (HasHdd == TRUE) {
    return EfiBootCategoryHdd;
  }

  return EfiBootCategoryOther;
}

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
  )
{
  EFI_DEVICE_PATH_PROTOCOL      *Node;

  if (DevicePath == NULL) {
    return NULL;
  }

  if (!IsDevicePathValid (DevicePath, 0)) {
    return NULL;
  }

  Node = DevicePath;
  while (!IsDevicePathEnd (Node)) {
    if ((DevicePathType (Node) == Type) &&
        (DevicePathSubType (Node) == SubType)) {
      break;
    }
    Node = NextDevicePathNode (Node);
  }

  if (IsDevicePathEnd (Node)) {
    return NULL;
  }

  return Node;
}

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
  )
{
  EFI_DEVICE_PATH_PROTOCOL      *Node;
  HARDDRIVE_DEVICE_PATH         *HddNode;

  HddNode = NULL;

  if (DevicePath == NULL) {
    return NULL;
  }

  if (!IsDevicePathValid (DevicePath, 0)) {
    return NULL;
  }

  Node = DevicePath;
  while (!IsDevicePathEnd (Node)) {
    Node = GenericBdsLibGetNextDevicePathNode (Node, MEDIA_DEVICE_PATH, MEDIA_HARDDRIVE_DP);
    if (Node == NULL) {
      break;
    }
    HddNode = (HARDDRIVE_DEVICE_PATH *) Node;
    Node    = NextDevicePathNode (Node);
  }

  return HddNode;
}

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
  )
{
  EFI_DEVICE_PATH_PROTOCOL      *Node;

  if (DevicePath == NULL) {
    return FALSE;
  }

  if (!((DevicePathType (DevicePath) == MEDIA_DEVICE_PATH) &&
        (DevicePathSubType (DevicePath) == MEDIA_HARDDRIVE_DP))) {
    return FALSE;
  }

  Node = NextDevicePathNode (DevicePath);
  Node = GenericBdsLibGetNextDevicePathNode (Node, MEDIA_DEVICE_PATH, MEDIA_FILEPATH_DP);
  if (Node == NULL) {
    return FALSE;
  }

  return TRUE;
}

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
  )
{
  EFI_DEVICE_PATH_PROTOCOL  *Node;
  EFI_DEVICE_PATH_PROTOCOL  *RemainingDevicePath;
  UINTN                     RemainingDevicePathSize;
  UINTN                     Size1;
  UINTN                     Size2;
  BOOLEAN                   Found;

  if ((FirstDevicePath == NULL) ||
      !IsDevicePathValid (FirstDevicePath, 0) ||
      IsDevicePathEnd (FirstDevicePath)) {
    return NULL;
  }

  if ((SecondDevicePath == NULL) ||
      IsDevicePathEnd (SecondDevicePath))
  {
    return DuplicateDevicePath (FirstDevicePath);
  }

  if (!IsDevicePathValid (SecondDevicePath, 0)) {
    return NULL;
  }

  Size1 = GetDevicePathSize (FirstDevicePath) - END_DEVICE_PATH_LENGTH;
  Size2 = GetDevicePathSize (SecondDevicePath) - END_DEVICE_PATH_LENGTH;
  if (Size1 < Size2) {
    return NULL;
  }

  Node  = (EFI_DEVICE_PATH_PROTOCOL *)FirstDevicePath;
  Found = FALSE;
  while (!IsDevicePathEnd (Node)) {
    Found = InternalIsParentDevicePath (SecondDevicePath, Node);
    if (Found == TRUE) {
      break;
    }
    Node = NextDevicePathNode (Node);
  }

  if ((Found == FALSE) || (Node == FirstDevicePath)) {
    return NULL;
  }

  RemainingDevicePathSize = (UINTN)Node - (UINTN)FirstDevicePath + END_DEVICE_PATH_LENGTH;
  RemainingDevicePath     = AllocateZeroPool (RemainingDevicePathSize);
  if (RemainingDevicePath == NULL) {
    return NULL;
  }

  CopyMem (
    RemainingDevicePath,
    FirstDevicePath,
    RemainingDevicePathSize - END_DEVICE_PATH_LENGTH
    );

  SetDevicePathEndNode (
    (VOID *)(((UINTN)RemainingDevicePath) + RemainingDevicePathSize - END_DEVICE_PATH_LENGTH)
    );

  return RemainingDevicePath;
}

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
  )
{
  EFI_DEVICE_PATH_PROTOCOL  *Node;
  EFI_DEVICE_PATH_PROTOCOL  *LastDevicePathNode;
  EFI_DEVICE_PATH_PROTOCOL  *RemainingDevicePath;
  UINTN                     Size;

  if ((DevicePath == NULL) || !IsDevicePathValid (DevicePath, 0)) {
    return NULL;
  }

  Node               = (EFI_DEVICE_PATH_PROTOCOL *)DevicePath;
  LastDevicePathNode = NULL;

  while (!IsDevicePathEnd (Node)) {
    LastDevicePathNode = Node;
    Node               = NextDevicePathNode (Node);
  }

  Size = END_DEVICE_PATH_LENGTH;
  if (LastDevicePathNode != NULL) {
    Size += (UINTN)LastDevicePathNode - (UINTN)DevicePath;
  }

  RemainingDevicePath = AllocateZeroPool (Size);
  if (RemainingDevicePath == NULL) {
    return NULL;
  }

  if (Size > END_DEVICE_PATH_LENGTH) {
    CopyMem (
      RemainingDevicePath,
      DevicePath,
      Size - END_DEVICE_PATH_LENGTH
      );
  }

  SetDevicePathEndNode (
    (VOID *)((UINTN)RemainingDevicePath + Size - END_DEVICE_PATH_LENGTH)
    );

  return RemainingDevicePath;
}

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
  )
{
  EFI_STATUS                Status;
  EFI_HANDLE                Handle;
  EFI_BLOCK_IO_PROTOCOL     *BlockIo;
  EFI_DEVICE_PATH_PROTOCOL  *TempDevicePath;
  EFI_DEVICE_PATH_PROTOCOL  *RemainingDevicePath;

  if ((DevicePath == NULL) ||
      !IsDevicePathValid (DevicePath, 0) ||
      IsDevicePathEnd (DevicePath)) {
    return NULL;
  }

  Handle         = NULL;
  BlockIo        = NULL;
  TempDevicePath = DuplicateDevicePath (DevicePath);

  while ((TempDevicePath != NULL) && !IsDevicePathEnd (TempDevicePath)) {
    RemainingDevicePath = TempDevicePath;
    Status              = gBS->LocateDevicePath (
                                 &gEfiBlockIoProtocolGuid,
                                 &RemainingDevicePath,
                                 &Handle
                                 );
    if (!EFI_ERROR (Status)) {
      Status = gBS->HandleProtocol (
                      Handle,
                      &gEfiBlockIoProtocolGuid,
                      (VOID *)&BlockIo
                      );
      if (!EFI_ERROR (Status)) {
        if ((BlockIo != NULL) &&
            (BlockIo->Media != NULL) &&
            (BlockIo->Media->LogicalPartition == 0))
        {
          break;
        }
      }
    }

    RemainingDevicePath = GenericBdsLibTrimLastDevicePathNode (TempDevicePath);
    FreePool (TempDevicePath);
    TempDevicePath = RemainingDevicePath;

    Handle  = NULL;
    BlockIo = NULL;
  }

  if (TempDevicePath != NULL) {
    FreePool (TempDevicePath);
  }

  return Handle;
}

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
  )
{
  CHAR16        *String;
  UINTN         StringLen;
  UINTN         Index;
  UINTN         StringIndex;

  if ((PathName == NULL) ||
      (*PathName == L'\0')) {
    return NULL;
  }

  String = AllocateZeroPool (StrSize (PathName) + StrLen (L"\\") * sizeof (CHAR16));
  if (String == NULL) {
    return NULL;
  }

  StringIndex           = 0;
  String[StringIndex++] = L'\\';
  StringLen             = StrLen (PathName);

  for (Index = 0; Index < StringLen; Index++) {
    if ((PathName[Index] == L'\\') &&
        ((StringIndex > 0) && (String[StringIndex - 1] == L'\\'))) {
      continue;
    }

    String[StringIndex++] = PathName[Index];
  }

  if ((StringIndex > 1) && (String[StringIndex - 1] == L'\\')) {
    StringIndex--;
  }

  String[StringIndex] = L'\0';

  return String;
}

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
  )
{
  EFI_DEVICE_PATH_PROTOCOL      *FilePathNode;
  EFI_DEVICE_PATH_PROTOCOL      *Node;
  UINTN                         StringLen;
  CHAR16                        *String;
  CHAR16                        *RegularPathName;

  StringLen       = 0;
  String          = NULL;
  RegularPathName = NULL;

  FilePathNode = GenericBdsLibGetNextDevicePathNode (DevicePath, MEDIA_DEVICE_PATH, MEDIA_FILEPATH_DP);
  if (FilePathNode == NULL) {
    return NULL;
  }

  Node = FilePathNode;
  while (!IsDevicePathEnd (Node)) {
    if (!((DevicePathType (Node) == MEDIA_DEVICE_PATH) &&
          (DevicePathSubType (Node) == MEDIA_FILEPATH_DP))) {
      break;
    }

    StringLen += StrLen (((FILEPATH_DEVICE_PATH *) Node)->PathName);
    StringLen += StrLen (L"\\");

    Node = NextDevicePathNode (Node);
  }

  if (StringLen == 0) {
    return NULL;
  }

  String = AllocateZeroPool ((StringLen + 1) * sizeof (CHAR16));
  if (String == NULL) {
    return NULL;
  }

  Node = FilePathNode;
  while (!IsDevicePathEnd (Node)) {
    if (!((DevicePathType (Node) == MEDIA_DEVICE_PATH) &&
          (DevicePathSubType (Node) == MEDIA_FILEPATH_DP))) {
      break;
    }

    StrCatS (
      String,
      StringLen + 1,
      ((FILEPATH_DEVICE_PATH *) Node)->PathName
      );

    StrCatS (
      String,
      StringLen + 1,
      L"\\"
      );

    Node = NextDevicePathNode (Node);
  }

  RegularPathName = GenericBdsLibRegularFilePathName (String);

  FreePool (String);

  return RegularPathName;
}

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
  )
{
  EFI_STATUS                        Status;
  EFI_FILE_INFO                     *FileInfo;
  UINT64                            FileSize;
  UINTN                             BufferSize;
  EFI_IMAGE_DOS_HEADER              DosHeader;
  EFI_IMAGE_OPTIONAL_HEADER_UNION   PeHeader;
  UINT16                            Subsystem;

  FileInfo = NULL;

  ZeroMem (&DosHeader, sizeof (EFI_IMAGE_DOS_HEADER));
  ZeroMem (&PeHeader, sizeof (EFI_IMAGE_OPTIONAL_HEADER_UNION));

  if (FileHandle == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  if (FileBuffer) {
    *FileBuffer = NULL;
  }

  if (FileBufferSize) {
    *FileBufferSize = 0;
  }

  FileInfo = FileHandleGetInfo (FileHandle);
  if (FileInfo == NULL) {
    Status = EFI_DEVICE_ERROR;
    goto FreeExit;
  }

  if (FileInfo->Attribute & EFI_FILE_DIRECTORY) {
    Status = EFI_DEVICE_ERROR;
    goto FreeExit;
  }

  FileSize = FileInfo->FileSize;

  BufferSize = sizeof (EFI_IMAGE_DOS_HEADER);
  Status = FileHandleRead (FileHandle, &BufferSize, &DosHeader);
  if (EFI_ERROR (Status)) {
    goto FreeExit;
  }

  if (!((FileSize >= sizeof (EFI_IMAGE_DOS_HEADER)) &&
        (FileSize > DosHeader.e_lfanew) &&
        (BufferSize >= sizeof (EFI_IMAGE_DOS_HEADER)) &&
        (DosHeader.e_magic == EFI_IMAGE_DOS_SIGNATURE))) {
    Status = EFI_DEVICE_ERROR;
    goto FreeExit;
  }

  Status = FileHandleSetPosition (FileHandle, DosHeader.e_lfanew);
  if (EFI_ERROR (Status)) {
    goto FreeExit;
  }

  BufferSize = sizeof (EFI_IMAGE_OPTIONAL_HEADER_UNION);
  Status = FileHandleRead (FileHandle, &BufferSize, &PeHeader);
  if (EFI_ERROR (Status)) {
    goto FreeExit;
  }

  if (!((FileSize >= (DosHeader.e_lfanew + sizeof (EFI_IMAGE_OPTIONAL_HEADER_UNION))) &&
        (BufferSize >= sizeof (EFI_IMAGE_OPTIONAL_HEADER_UNION)) &&
        (PeHeader.Pe32.Signature == EFI_IMAGE_NT_SIGNATURE) &&
        (EFI_IMAGE_MACHINE_TYPE_SUPPORTED (PeHeader.Pe32.FileHeader.Machine)))) {
    Status = EFI_DEVICE_ERROR;
    goto FreeExit;
  }

  if (PeHeader.Pe32.OptionalHeader.Magic == EFI_IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
    Subsystem = PeHeader.Pe32.OptionalHeader.Subsystem;
  } else if (PeHeader.Pe32Plus.OptionalHeader.Magic == EFI_IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
    Subsystem = PeHeader.Pe32Plus.OptionalHeader.Subsystem;
  } else {
    Status = EFI_DEVICE_ERROR;
    goto FreeExit;
  }

  if (!(Subsystem == EFI_IMAGE_SUBSYSTEM_EFI_APPLICATION)) {
    Status = EFI_DEVICE_ERROR;
    goto FreeExit;
  }

  if (FileBuffer) {
    *FileBuffer = AllocateZeroPool (FileSize);
    if (*FileBuffer == NULL) {
      Status = EFI_OUT_OF_RESOURCES;
      goto FreeExit;
    }

    Status = FileHandleSetPosition (FileHandle, 0);
    if (!EFI_ERROR (Status)) {
      Status = FileHandleRead (FileHandle, (UINTN *) &FileSize, *FileBuffer);
      if (!EFI_ERROR (Status)) {
        if (FileBufferSize) {
          *FileBufferSize = FileSize;
        }
      }
    }
    if (EFI_ERROR (Status)) {
      FreePool (*FileBuffer);
      *FileBuffer = NULL;
    }
  }

FreeExit:
  FileHandleClose (FileHandle);

  if (FileInfo) {
    FreePool (FileInfo);
  }

  return Status;
}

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
  )
{
  EFI_STATUS        Status;

  if ((DestinationBootOption == NULL) || (SourceBootOption == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  Status = EfiBootManagerInitializeLoadOption (
                    DestinationBootOption,
                    SourceBootOption->OptionNumber,
                    SourceBootOption->OptionType,
                    SourceBootOption->Attributes,
                    SourceBootOption->Description,
                    SourceBootOption->FilePath,
                    SourceBootOption->OptionalData,
                    SourceBootOption->OptionalDataSize
                    );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  CopyGuid (&DestinationBootOption->VendorGuid, &SourceBootOption->VendorGuid);

  return EFI_SUCCESS;
}
