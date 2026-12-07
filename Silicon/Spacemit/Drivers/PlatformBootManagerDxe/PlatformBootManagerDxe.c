/** @file

  Copyright (c) 2026, Spacemit Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include "PlatformBootManagerDxe.h"

STATIC CONST UEFI_OS_LOADER_DESC mUefiOsLoaderTbl[] = {
  { L"\\EFI\\openEuler\\grubriscv64.efi",  L"openEuler",  NULL },
  { L"\\EFI\\ubuntu\\grubriscv64.efi",     L"Ubuntu",     NULL },
  { L"\\EFI\\fedora\\grubriscv64.efi",     L"Fedora",     NULL },
  { L"\\EFI\\debian\\grubriscv64.efi",     L"Debian",     NULL },
  { L"\\EFI\\redhat\\grubriscv64.efi",     L"RedHat",     NULL },
  { L"\\EFI\\rocky\\grubriscv64.efi",      L"Rocky",      NULL },
  { L"\\EFI\\BOOT\\BOOTRISCV64.EFI",       L"openRuyi",   IsOpenRuyiPresent },
  { NULL,                                  NULL,          NULL  }
};

STATIC UINT8  *mBootCategoryData = NULL;
STATIC UINTN  mBootCategorySize  = 0;

/**
  Dump boot option variables.

  @param[in]  BootOptions       An array of the boot options to be dumped.
  @param[in]  BootOptionsCount  The number of elements in BootOptions.

**/
STATIC
VOID
DumpBootOptions (
  IN EFI_BOOT_MANAGER_LOAD_OPTION   *BootOptions,
  IN UINTN                          BootOptionsCount
  )
{
  UINTN   Index;
  CHAR16  *DevicePathString;

  DevicePathString = NULL;

  if ((BootOptions == NULL) || (BootOptionsCount == 0)) {
    return;
  }

  for (Index = 0; Index < BootOptionsCount; Index++) {
    DEBUG ((
      DEBUG_VERBOSE,
      "Boot%04X: %s / BmAuto[%s]\n",
      BootOptions[Index].OptionNumber,
      BootOptions[Index].Description,
      BmIsAutoCreateBootOption (&BootOptions[Index]) ? L"Y" : L"N"
      ));

    DevicePathString = ConvertDevicePathToText (BootOptions[Index].FilePath, FALSE, FALSE);
    if (DevicePathString) {
      DEBUG ((DEBUG_VERBOSE, "  PATH: %s\n", DevicePathString));
    }
    SAFE_FREE_POOL (DevicePathString);
  }

  return;
}

/**
  Dump every boot option listed in the BootOrder variable.

**/
STATIC
VOID
DumpBootOrder (
  VOID
  )
{
  EFI_STATUS                    Status;
  UINTN                         Index;
  UINT16                        *BootOrder;
  UINTN                         BootOrderSize;
  CHAR16                        OptionName[sizeof (L"Boot####")];
  EFI_BOOT_MANAGER_LOAD_OPTION  BootOption;

  BootOrder = NULL;

  Status = GetEfiGlobalVariable2 (
                                EFI_BOOT_ORDER_VARIABLE_NAME,
                                (VOID **) &BootOrder,
                                &BootOrderSize
                                );
  if (EFI_ERROR (Status) || (BootOrder == NULL)) {
    return;
  }

  for (Index = 0; Index < BootOrderSize / sizeof (UINT16); Index++) {
    UnicodeSPrint (OptionName, sizeof (OptionName), L"Boot%04x", BootOrder[Index]);
    ZeroMem (&BootOption, sizeof (BootOption));
    Status = EfiBootManagerVariableToLoadOption (OptionName, &BootOption);
    if (!EFI_ERROR (Status)) {
      DumpBootOptions (&BootOption, 1);
    }
    EfiBootManagerFreeLoadOption (&BootOption);
  }

  SAFE_FREE_POOL (BootOrder);

  return;
}

/**
  Compare two device paths to check if they are the same.

  @param[in]  DevicePath1    A pointer to one device path data structure.
  @param[in]  DevicePath2    A pointer to another one device path data structure.

  @retval TRUE    DevicePaths are same.
  @retval FALSE   DevicePaths are different.

**/
STATIC
BOOLEAN
CompareDevicePath (
  IN EFI_DEVICE_PATH_PROTOCOL *DevicePath1,
  IN EFI_DEVICE_PATH_PROTOCOL *DevicePath2
  )
{
  UINTN   Size1;
  UINTN   Size2;

  if ((DevicePath1 == NULL) || (DevicePath2 == NULL)) {
    return FALSE;
  }

  Size1 = GetDevicePathSize (DevicePath1);
  Size2 = GetDevicePathSize (DevicePath2);

  if (Size1 != Size2) {
    return FALSE;
  }

  if (CompareMem (DevicePath1, DevicePath2, Size1)) {
    return FALSE;
  }

  return TRUE;
}

/**
  Remove the consecutive spaces in the specified ASCII string.

  Every run of more than one space character is replaced with a single space, and
  the leading and trailing spaces are dropped.

  @param[in, out] String    A pointer to the Null-terminated ASCII string to be
                            trimmed.

**/
STATIC
VOID
RemoveExtraSpaces (
  IN OUT CHAR8  *String
  )
{
  UINTN  Index;
  UINTN  NextIndex;

  if (String == NULL) {
    return;
  }

  if (AsciiStrLen (String) == 0) {
    return;
  }

  //
  // Remove the leading and consecutive spaces in the string.
  //
  for (Index = 0, NextIndex = 0; String[Index] != '\0'; Index++) {
    if ((String[Index] != ' ') || ((NextIndex > 0) && (String[NextIndex - 1] != ' '))) {
      String[NextIndex++] = String[Index];
    }
  }

  //
  // Remove the trailing space left by a space-padded field.
  //
  while ((NextIndex > 0) && (String[NextIndex - 1] == ' ')) {
    NextIndex--;
  }

  String[NextIndex] = '\0';

  return;
}

/**
  Get BootCategoryOrder variable data. If there is no BootCategoryOrder variable,
  used default boot category order and create BootCategoryOrder variable.

  @param[out] Buffer    Pointer to boot category data buffer.
  @param[out] Size      Pointer to boot category data buffer size.

  @retval EFI_SUCCESS             Get data successfully.
  @retval EFI_INVALID_PARAMETER   One of the input parameters is invalid.
  @retval EFI_OUT_OF_RESOURCES    Allocate buffer failed.

**/
STATIC
EFI_STATUS
GetBootCategoryData (
  OUT UINT8       **Buffer,
  OUT UINTN       *Size
  )
{
  EFI_STATUS      Status;
  BOOLEAN         IsDefaultBootCategory;
  UINT8           *BootCategory;
  UINTN           BootCategorySize;

  if ((Buffer == NULL) || (Size == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  IsDefaultBootCategory = FALSE;
  BootCategory          = NULL;
  BootCategorySize      = 0;

  Status = GetVariable2 (
                  EFI_BOOT_CATEGORY_ORDER_VARIABLE_NAME,
                  &gSpacemitProductVariableGuid,
                  (VOID **) &BootCategory,
                  &BootCategorySize
                  );
  if (Status == EFI_NOT_FOUND) {
    IsDefaultBootCategory = TRUE;
  } else if (EFI_ERROR (Status) || (BootCategorySize != EfiBootCategoryMax)) {
    gRT->SetVariable (
                  EFI_BOOT_CATEGORY_ORDER_VARIABLE_NAME,
                  &gSpacemitProductVariableGuid,
                  EFI_BOOT_CATEGORY_ORDER_VARIABLE_ATTRIBUTE,
                  0,
                  NULL
                  );
    IsDefaultBootCategory = TRUE;
  }

  if (IsDefaultBootCategory) {
    SAFE_FREE_POOL (BootCategory);

    BootCategorySize = EfiBootCategoryMax;

    ASSERT (FixedPcdGetSize (PcdDefaultBootPriority) == BootCategorySize);

    BootCategory = AllocateZeroPool (BootCategorySize);
    if (BootCategory == NULL) {
      return EFI_OUT_OF_RESOURCES;
    }

    CopyMem (
      BootCategory,
      FixedPcdGetPtr (PcdDefaultBootPriority),
      BootCategorySize
      );

    gRT->SetVariable (
                  EFI_BOOT_CATEGORY_ORDER_VARIABLE_NAME,
                  &gSpacemitProductVariableGuid,
                  EFI_BOOT_CATEGORY_ORDER_VARIABLE_ATTRIBUTE,
                  BootCategorySize,
                  BootCategory
                  );
  }

  *Buffer = BootCategory;
  *Size   = BootCategorySize;

  return EFI_SUCCESS;
}

/**
  Produces a Null-terminated Unicode string based on a Null-terminated Unicode format string
  and variable argument list and return it.

  The Unicode string is produced by parsing the format string specified by FormatString.
  Arguments are pulled from the variable argument list based on the contents of the format string.

  The caller is responsible for freeing the returned NULL-terminated Unicode string.

  @param[in]  FormatString    A NULL-terminated Unicode format string.
  @param[in]  ...             Variable argument list whose contents are accessed based on the
                              format string specified by FormatString.

  @return  A pointer to the newly allocated, NULL-terminated Unicode string. NULL is returned
           if the pool allocation fails.

**/
STATIC
CHAR16 *
EFIAPI
ConstructUnicodeString (
  IN CONST CHAR16     *FormatString,
  ...
  )
{
  CHAR16    StringBuffer[MAX_STRING_LEN];
  CHAR16    *String;
  VA_LIST   Marker;
  UINTN     NumberOfPrinted;

  ZeroMem (StringBuffer, sizeof (StringBuffer));

  VA_START (Marker, FormatString);

  NumberOfPrinted = UnicodeVSPrint (
                      StringBuffer,
                      sizeof (StringBuffer),
                      FormatString,
                      Marker
                      );

  VA_END (Marker);

  String = AllocateZeroPool ((NumberOfPrinted + 1) * sizeof (CHAR16));
  if (String) {
    CopyMem (
      String,
      StringBuffer,
      NumberOfPrinted * sizeof (CHAR16)
      );
  }

  return String;
}

/**
  Check whether a file or directory exists on the specific file system.

  @param[in]  Handle      The handle on which EFI_SIMPLE_FILE_SYSTEM_PROTOCOL is
                          installed.
  @param[in]  FilePath    The path, relative to the volume root, to look for.

  @retval TRUE    FilePath exists on the volume.
  @retval FALSE   FilePath does not exist, or the volume cannot be accessed.

**/
STATIC
BOOLEAN
IsFilePathExist (
  IN EFI_HANDLE    Handle,
  IN CONST CHAR16  *FilePath
  )
{
  EFI_STATUS                       Status;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL  *SimpleFileSystem;
  EFI_FILE_HANDLE                  Root;
  EFI_FILE_HANDLE                  FileHandle;
  BOOLEAN                          Exists;

  Root       = NULL;
  FileHandle = NULL;
  Exists     = FALSE;

  if ((Handle == NULL) || (FilePath == NULL)) {
    return FALSE;
  }

  Status = gBS->HandleProtocol (
                  Handle,
                  &gEfiSimpleFileSystemProtocolGuid,
                  (VOID **) &SimpleFileSystem
                  );
  if (EFI_ERROR (Status)) {
    return FALSE;
  }

  Status = SimpleFileSystem->OpenVolume (SimpleFileSystem, &Root);
  if (EFI_ERROR (Status)) {
    return FALSE;
  }

  Status = Root->Open (Root, &FileHandle, (CHAR16 *)FilePath, EFI_FILE_READ_ONLY, 0);
  if (!EFI_ERROR (Status)) {
    Exists = TRUE;
    FileHandle->Close (FileHandle);
  }

  Root->Close (Root);

  return Exists;
}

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
  )
{
  return IsFilePathExist (Handle, L"\\openruyi");
}

/**
  Get the physical device block I/O handle that hosts the specified device path.

  This function strips the hard-drive node and everything after it from FullPath,
  then locates the EFI_BLOCK_IO_PROTOCOL instance on the remaining device path.
  Only the physical device block I/O handle is accepted, so a block I/O handle
  for a logical partition is rejected.

  @param[in]  FullPath    A pointer to the full device path of a file system.

  @return  The physical device block I/O handle.

**/
STATIC
EFI_HANDLE
GetDeviceBlockIoHandle (
  IN EFI_DEVICE_PATH_PROTOCOL  *FullPath
  )
{
  EFI_DEVICE_PATH_PROTOCOL  *HdDevicePath;
  EFI_DEVICE_PATH_PROTOCOL  *RemainingDevicePath;
  EFI_HANDLE                Handle;

  if ((FullPath == NULL) ||
      !IsDevicePathValid (FullPath, 0) ||
      IsDevicePathEnd (FullPath)) {
    return NULL;
  }

  HdDevicePath = GenericBdsLibGetNextDevicePathNode (
                   FullPath,
                   MEDIA_DEVICE_PATH,
                   MEDIA_HARDDRIVE_DP
                   );
  if (HdDevicePath == NULL) {
    return NULL;
  }

  RemainingDevicePath = GenericBdsLibDuplicateParentDevicePath (
                          FullPath,
                          HdDevicePath
                          );
  if (RemainingDevicePath == NULL) {
    return NULL;
  }

  Handle = GenericBdsLibGetPhysicalDeviceBlockIoHandle (RemainingDevicePath);
  SAFE_FREE_POOL (RemainingDevicePath);

  return Handle;
}

/**
  Build the device name string of a SCSI device from its INQUIRY data.

  The name is built from the vendor and product identification fields of the
  INQUIRY data as "UEFI <Vendor> <Product>".

  The caller is responsible for freeing the returned NULL-terminated Unicode string.

  @param[in]  InquiryData    A pointer to the INQUIRY data of the SCSI device.

  @return  A pointer to the allocated, NULL-terminated Unicode string.

**/
STATIC
CHAR16 *
ScsiInquiryDeviceNameString (
  IN EFI_SCSI_INQUIRY_DATA  *InquiryData
  )
{
  CHAR8  VendorStr[VENDOR_IDENTIFICATION_LENGTH + 1];
  CHAR8  ProductStr[PRODUCT_IDENTIFICATION_LENGTH + 1];

  if (InquiryData == NULL) {
    return NULL;
  }

  ZeroMem (VendorStr, sizeof (VendorStr));
  CopyMem (
    VendorStr,
    &InquiryData->Reserved_5_95[VENDOR_IDENTIFICATION_OFFSET],
    VENDOR_IDENTIFICATION_LENGTH
    );
  RemoveExtraSpaces (VendorStr);

  ZeroMem (ProductStr, sizeof (ProductStr));
  CopyMem (
    ProductStr,
    &InquiryData->Reserved_5_95[PRODUCT_IDENTIFICATION_OFFSET],
    PRODUCT_IDENTIFICATION_LENGTH
    );
  RemoveExtraSpaces (ProductStr);

  return ConstructUnicodeString (L"UEFI %a %a", VendorStr, ProductStr);
}

/**
  Get the device name string of a SCSI device through its EFI_SCSI_IO_PROTOCOL.

  This function issues an INQUIRY command to the SCSI device that the specified
  EFI_SCSI_IO_PROTOCOL instance is bound to.

  The caller is responsible for freeing the returned NULL-terminated Unicode string.

  @param[in]  ScsiIo    A pointer to the EFI_SCSI_IO_PROTOCOL instance of the SCSI device.

  @return  A pointer to the allocated, NULL-terminated Unicode string.

**/
STATIC
CHAR16 *
ScsiIoInquiryDeviceNameString (
  IN EFI_SCSI_IO_PROTOCOL  *ScsiIo
  )
{
  EFI_STATUS             Status;
  CHAR16                 *String;
  EFI_SCSI_INQUIRY_DATA  *InquiryData;
  UINT32                 InquiryDataLength;
  UINT8                  SenseDataLength;
  UINT8                  HostAdapterStatus;
  UINT8                  TargetStatus;

  String          = NULL;
  SenseDataLength = 0;

  if (ScsiIo == NULL) {
    return NULL;
  }

  InquiryData = AllocateAlignedPages (
                  EFI_SIZE_TO_PAGES (sizeof (EFI_SCSI_INQUIRY_DATA)),
                  ScsiIo->IoAlign
                  );
  if (InquiryData == NULL) {
    return NULL;
  }

  InquiryDataLength = sizeof (EFI_SCSI_INQUIRY_DATA);
  ZeroMem (InquiryData, InquiryDataLength);

  Status = ScsiInquiryCommand (
             ScsiIo,
             EFI_TIMER_PERIOD_SECONDS (30),
             NULL,
             &SenseDataLength,
             &HostAdapterStatus,
             &TargetStatus,
             (VOID *)InquiryData,
             &InquiryDataLength,
             FALSE
             );
  if (!EFI_ERROR (Status) &&
      (HostAdapterStatus == EFI_SCSI_IO_STATUS_HOST_ADAPTER_OK) &&
      (TargetStatus == EFI_SCSI_IO_STATUS_TARGET_GOOD))
  {
    String = ScsiInquiryDeviceNameString (InquiryData);
  }

  FreeAlignedPages (
    InquiryData,
    EFI_SIZE_TO_PAGES (sizeof (EFI_SCSI_INQUIRY_DATA))
    );

  return String;
}

/**
  Get the device name string of a SCSI device through an EFI_EXT_SCSI_PASS_THRU_PROTOCOL.

  This function first translates DevicePath to the Target and LUN expected by the
  pass thru protocol, then issues an INQUIRY command through the SCSI channel. It
  is used for SCSI devices that do not expose an EFI_SCSI_IO_PROTOCOL instance of
  their own, such as logical volumes of some RAID controllers.

  The caller is responsible for freeing the returned NULL-terminated Unicode string.

  @param[in]  ScsiPassThru    A pointer to the EFI_EXT_SCSI_PASS_THRU_PROTOCOL instance.
  @param[in]  DevicePath      A pointer to the device path node that identifies
                              the SCSI device.

  @return  A pointer to the allocated, NULL-terminated Unicode string.

**/
STATIC
CHAR16 *
ScsiPassThruExtInquiryDeviceNameString (
  IN EFI_EXT_SCSI_PASS_THRU_PROTOCOL  *ScsiPassThru,
  IN EFI_DEVICE_PATH_PROTOCOL         *DevicePath
  )
{
  EFI_STATUS                                  Status;
  CHAR16                                      *String;
  UINT8                                       TargetAarry[TARGET_MAX_BYTES];
  UINT8                                       *Target;
  UINT64                                      Lun;
  EFI_SCSI_INQUIRY_DATA                       *InquiryData;
  EFI_SCSI_SENSE_DATA                         *SenseData;
  EFI_EXT_SCSI_PASS_THRU_SCSI_REQUEST_PACKET  RequestPacket;
  UINTN                                       IoAlign;
  UINT8                                       Cdb[6];

  String      = NULL;
  InquiryData = NULL;
  SenseData   = NULL;
  Target      = &TargetAarry[0];
  Lun         = 0;

  SetMem (TargetAarry, sizeof (TargetAarry), 0xFF);

  if (ScsiPassThru == NULL) {
    return NULL;
  }

  Status = ScsiPassThru->GetTargetLun (
                           ScsiPassThru,
                           DevicePath,
                           &Target,
                           &Lun
                           );
  if (EFI_ERROR (Status)) {
    goto FreeExit;
  }

  if (ScsiPassThru->Mode == NULL) {
    goto FreeExit;
  }

  //
  // The pass thru protocol requires both buffers to meet the alignment
  // requirement that the channel reports.
  //
  IoAlign     = ScsiPassThru->Mode->IoAlign;
  InquiryData = AllocateAlignedPages (
                  EFI_SIZE_TO_PAGES (sizeof (EFI_SCSI_INQUIRY_DATA)),
                  IoAlign
                  );
  if (InquiryData == NULL) {
    goto FreeExit;
  }

  SenseData = AllocateAlignedPages (
                EFI_SIZE_TO_PAGES (sizeof (EFI_SCSI_SENSE_DATA)),
                IoAlign
                );
  if (SenseData == NULL) {
    goto FreeExit;
  }

  ZeroMem (InquiryData, sizeof (EFI_SCSI_INQUIRY_DATA));
  ZeroMem (SenseData, sizeof (EFI_SCSI_SENSE_DATA));
  ZeroMem (&RequestPacket, sizeof (RequestPacket));
  ZeroMem (Cdb, sizeof (Cdb));

  Cdb[0] = EFI_SCSI_OP_INQUIRY;
  Cdb[4] = (UINT8)sizeof (EFI_SCSI_INQUIRY_DATA);

  RequestPacket.Timeout          = EFI_TIMER_PERIOD_SECONDS (30);
  RequestPacket.InDataBuffer     = InquiryData;
  RequestPacket.InTransferLength = sizeof (EFI_SCSI_INQUIRY_DATA);
  RequestPacket.SenseData        = SenseData;
  RequestPacket.SenseDataLength  = sizeof (EFI_SCSI_SENSE_DATA);
  RequestPacket.Cdb              = Cdb;
  RequestPacket.CdbLength        = (UINT8)sizeof (Cdb);
  RequestPacket.DataDirection    = EFI_EXT_SCSI_DATA_DIRECTION_READ;

  Status = ScsiPassThru->PassThru (
                           ScsiPassThru,
                           Target,
                           Lun,
                           &RequestPacket,
                           NULL
                           );
  if (!EFI_ERROR (Status) &&
      (RequestPacket.HostAdapterStatus == EFI_EXT_SCSI_STATUS_HOST_ADAPTER_OK) &&
      (RequestPacket.TargetStatus == EFI_EXT_SCSI_STATUS_TARGET_GOOD))
  {
    String = ScsiInquiryDeviceNameString (InquiryData);
  }

FreeExit:
  if (SenseData != NULL) {
    FreeAlignedPages (
      SenseData,
      EFI_SIZE_TO_PAGES (sizeof (EFI_SCSI_SENSE_DATA))
      );
  }

  if (InquiryData != NULL) {
    FreeAlignedPages (
      InquiryData,
      EFI_SIZE_TO_PAGES (sizeof (EFI_SCSI_INQUIRY_DATA))
      );
  }

  return String;
}

/**
  Get the device name string of a SCSI device through an EFI_SCSI_PASS_THRU_PROTOCOL.

  This function first translates DevicePath to the Target ID and LUN expected by
  the legacy pass thru protocol, then issues an INQUIRY command through the SCSI
  channel. It is the counterpart of ScsiPassThruExtInquiryDeviceNameString() for
  the legacy pass thru protocol.

  The caller is responsible for freeing the returned NULL-terminated Unicode string.

  @param[in]  ScsiPassThru    A pointer to the EFI_SCSI_PASS_THRU_PROTOCOL instance.
  @param[in]  DevicePath      A pointer to the device path node that identifies
                              the SCSI device.

  @return  A pointer to the allocated, NULL-terminated Unicode string.

**/
STATIC
CHAR16 *
ScsiPassThruInquiryDeviceNameString (
  IN EFI_SCSI_PASS_THRU_PROTOCOL  *ScsiPassThru,
  IN EFI_DEVICE_PATH_PROTOCOL     *DevicePath
  )
{
  EFI_STATUS                              Status;
  CHAR16                                  *String;
  UINT32                                  Target;
  OUT UINT64                              Lun;
  EFI_SCSI_INQUIRY_DATA                   *InquiryData;
  EFI_SCSI_SENSE_DATA                     *SenseData;
  EFI_SCSI_PASS_THRU_SCSI_REQUEST_PACKET  RequestPacket;
  UINTN                                   IoAlign;
  UINT8                                   Cdb[6];

  String      = NULL;
  Target      = 0;
  Lun         = 0;
  InquiryData = NULL;
  SenseData   = NULL;

  if (ScsiPassThru == NULL) {
    return NULL;
  }

  Status = ScsiPassThru->GetTargetLun (
                           ScsiPassThru,
                           DevicePath,
                           &Target,
                           &Lun
                           );
  if (EFI_ERROR (Status)) {
    return NULL;
  }

  if (ScsiPassThru->Mode == NULL) {
    return NULL;
  }

  //
  // The pass thru protocol requires both buffers to meet the alignment
  // requirement that the channel reports.
  //
  IoAlign     = ScsiPassThru->Mode->IoAlign;
  InquiryData = AllocateAlignedPages (
                  EFI_SIZE_TO_PAGES (sizeof (EFI_SCSI_INQUIRY_DATA)),
                  IoAlign
                  );
  if (InquiryData == NULL) {
    goto FreeExit;
  }

  SenseData = AllocateAlignedPages (
                EFI_SIZE_TO_PAGES (sizeof (EFI_SCSI_SENSE_DATA)),
                IoAlign
                );
  if (SenseData == NULL) {
    goto FreeExit;
  }

  ZeroMem (InquiryData, sizeof (EFI_SCSI_INQUIRY_DATA));
  ZeroMem (SenseData, sizeof (EFI_SCSI_SENSE_DATA));
  ZeroMem (&RequestPacket, sizeof (RequestPacket));
  ZeroMem (Cdb, sizeof (Cdb));

  Cdb[0] = EFI_SCSI_OP_INQUIRY;
  Cdb[4] = (UINT8)sizeof (EFI_SCSI_INQUIRY_DATA);

  RequestPacket.Timeout         = EFI_TIMER_PERIOD_SECONDS (30);
  RequestPacket.DataBuffer      = InquiryData;
  RequestPacket.TransferLength  = sizeof (EFI_SCSI_INQUIRY_DATA);
  RequestPacket.SenseData       = SenseData;
  RequestPacket.SenseDataLength = sizeof (EFI_SCSI_SENSE_DATA);
  RequestPacket.Cdb             = Cdb;
  RequestPacket.CdbLength       = (UINT8)sizeof (Cdb);
  RequestPacket.DataDirection   = EFI_SCSI_DATA_IN;

  Status = ScsiPassThru->PassThru (
                           ScsiPassThru,
                           Target,
                           Lun,
                           &RequestPacket,
                           NULL
                           );
  if (!EFI_ERROR (Status) &&
      (RequestPacket.HostAdapterStatus == EFI_SCSI_STATUS_HOST_ADAPTER_OK) &&
      (RequestPacket.TargetStatus == EFI_SCSI_STATUS_TARGET_GOOD))
  {
    String = ScsiInquiryDeviceNameString (InquiryData);
  }

FreeExit:
  if (SenseData != NULL) {
    FreeAlignedPages (
      SenseData,
      EFI_SIZE_TO_PAGES (sizeof (EFI_SCSI_SENSE_DATA))
      );
  }

  if (InquiryData != NULL) {
    FreeAlignedPages (
      InquiryData,
      EFI_SIZE_TO_PAGES (sizeof (EFI_SCSI_INQUIRY_DATA))
      );
  }

  return String;
}

/**
  Get the device name string of a SCSI device by its INQUIRY data.

  This function first checks whether FullPath is hosted by a device with a
  supported EFI_DISK_INFO_PROTOCOL interface. For AHCI, IDE, SCSI, UFS, and
  SD/MMC disk interfaces it returns NULL so that the regular block-device
  description path handles the device. Otherwise, it builds the device name of
  a SCSI device from the following sources, in order:

  1. The EFI_SCSI_IO_PROTOCOL instance that hosts FullPath, which issues an
     INQUIRY command to the device.
  2. The EFI_EXT_SCSI_PASS_THRU_PROTOCOL instance of the SCSI channel that hosts
     FullPath, for the SCSI devices that do not have an EFI_SCSI_IO_PROTOCOL
     instance of their own, such as the logical volumes of some RAID controllers.
  3. The EFI_SCSI_PASS_THRU_PROTOCOL instance of the SCSI channel that hosts
     FullPath, for the channels that only implement the legacy pass thru protocol.

  The device name is built from the vendor and product identification fields as
  "UEFI <Vendor> <Product>". The first available SCSI protocol is used; if its
  INQUIRY command fails, or if FullPath is not a supported SCSI device or has a
  supported disk interface, NULL is returned.

  The caller is responsible for freeing the returned NULL-terminated Unicode string.

  @param[in]  FullPath    A pointer to the full device path of a file system.

  @return  A pointer to the allocated, NULL-terminated Unicode string.

**/
STATIC
CHAR16 *
GetScsiDeviceNameString (
  IN EFI_DEVICE_PATH_PROTOCOL  *FullPath
  )
{
  EFI_STATUS                       Status;
  EFI_HANDLE                       Handle;
  EFI_DEVICE_PATH_PROTOCOL         *RemainingDevicePath;
  EFI_DISK_INFO_PROTOCOL           *DiskInfo;
  EFI_SCSI_IO_PROTOCOL             *ScsiIo;
  EFI_EXT_SCSI_PASS_THRU_PROTOCOL  *ScsiPassThruExt;
  EFI_SCSI_PASS_THRU_PROTOCOL      *ScsiPassThru;

  RemainingDevicePath = FullPath;
  Status              = gBS->LocateDevicePath (
                               &gEfiDiskInfoProtocolGuid,
                               &RemainingDevicePath,
                               &Handle
                               );
  if (!EFI_ERROR (Status)) {
    Status = gBS->HandleProtocol (
                    Handle,
                    &gEfiDiskInfoProtocolGuid,
                    (VOID **)&DiskInfo
                    );
    if (!EFI_ERROR (Status)) {
      if (CompareGuid (&DiskInfo->Interface, &gEfiDiskInfoAhciInterfaceGuid) ||
          CompareGuid (&DiskInfo->Interface, &gEfiDiskInfoIdeInterfaceGuid) ||
          CompareGuid (&DiskInfo->Interface, &gEfiDiskInfoScsiInterfaceGuid) ||
          CompareGuid (&DiskInfo->Interface, &gEfiDiskInfoUfsInterfaceGuid) ||
          CompareGuid (&DiskInfo->Interface, &gEfiDiskInfoSdMmcInterfaceGuid))
      {
        return NULL;
      }
    }
  }

  RemainingDevicePath = FullPath;
  Status              = gBS->LocateDevicePath (
                               &gEfiScsiIoProtocolGuid,
                               &RemainingDevicePath,
                               &Handle
                               );
  if (!EFI_ERROR (Status)) {
    Status = gBS->HandleProtocol (
                    Handle,
                    &gEfiScsiIoProtocolGuid,
                    (VOID **)&ScsiIo
                    );
    if (!EFI_ERROR (Status)) {
      return ScsiIoInquiryDeviceNameString (ScsiIo);
    }
  }

  RemainingDevicePath = FullPath;
  Status              = gBS->LocateDevicePath (
                               &gEfiExtScsiPassThruProtocolGuid,
                               &RemainingDevicePath,
                               &Handle
                               );
  if (!EFI_ERROR (Status)) {
    Status = gBS->HandleProtocol (
                    Handle,
                    &gEfiExtScsiPassThruProtocolGuid,
                    (VOID **)&ScsiPassThruExt
                    );
    if (!EFI_ERROR (Status)) {
      return ScsiPassThruExtInquiryDeviceNameString (
               ScsiPassThruExt,
               RemainingDevicePath
               );
    }
  }

  RemainingDevicePath = FullPath;
  Status              = gBS->LocateDevicePath (
                               &gEfiScsiPassThruProtocolGuid,
                               &RemainingDevicePath,
                               &Handle
                               );
  if (!EFI_ERROR (Status)) {
    Status = gBS->HandleProtocol (
                    Handle,
                    &gEfiScsiPassThruProtocolGuid,
                    (VOID **)&ScsiPassThru
                    );
    if (!EFI_ERROR (Status)) {
      return ScsiPassThruInquiryDeviceNameString (
               ScsiPassThru,
               RemainingDevicePath
               );
    }
  }

  return NULL;
}

STATIC GET_DEVICE_NAME_STRING  mDeviceNameStringHandlers[] = {
  GetScsiDeviceNameString,
  NULL
};

/**
  Get the device name string of the specified device path.

  This function walks the handlers registered in mDeviceNameStringHandlers in
  order and returns the name string produced by the first handler that recognizes
  the device path.

  The caller is responsible for freeing the returned NULL-terminated Unicode string.

  @param[in]  FullPath    A pointer to the full device path of a file system.

  @return  A pointer to the allocated, NULL-terminated Unicode string.

**/
STATIC
CHAR16 *
GetDeviceNameString (
  IN EFI_DEVICE_PATH_PROTOCOL  *FullPath
  )
{
  UINTN   Index;
  CHAR16  *String;

  String = NULL;

  if ((FullPath == NULL) || !IsDevicePathValid (FullPath, 0)) {
    return NULL;
  }

  for (Index = 0; mDeviceNameStringHandlers[Index] != NULL; Index++) {
    String = mDeviceNameStringHandlers[Index] (FullPath);
    if (String != NULL) {
      break;
    }
  }

  return String;
}

/**
  Get the PCI location string of the specified device path.

  This function locates the EFI_PCI_IO_PROTOCOL instance that hosts FullPath and
  builds its location string as "PCI <Segment>:<Bus>:<Device>.<Function>".

  The caller is responsible for freeing the returned NULL-terminated Unicode string.

  @param[in]  FullPath    A pointer to the full device path of a file system.

  @return  A pointer to the allocated, NULL-terminated Unicode string.

**/
STATIC
CHAR16 *
GetDevicePciLocationString (
  IN EFI_DEVICE_PATH_PROTOCOL  *FullPath
  )
{
  EFI_STATUS                Status;
  EFI_HANDLE                Handle;
  EFI_DEVICE_PATH_PROTOCOL  *RemainingDevicePath;
  EFI_PCI_IO_PROTOCOL       *PciIo;
  UINTN                     Segment;
  UINTN                     Bus;
  UINTN                     Device;
  UINTN                     Function;

  if ((FullPath == NULL) || !IsDevicePathValid (FullPath, 0)) {
    return NULL;
  }

  RemainingDevicePath = FullPath;
  Status              = gBS->LocateDevicePath (
                               &gEfiPciIoProtocolGuid,
                               &RemainingDevicePath,
                               &Handle
                               );
  if (EFI_ERROR (Status)) {
    return NULL;
  }

  Status = gBS->HandleProtocol (Handle, &gEfiPciIoProtocolGuid, (VOID **)&PciIo);
  if (EFI_ERROR (Status)) {
    return NULL;
  }

  Status = PciIo->GetLocation (PciIo, &Segment, &Bus, &Device, &Function);
  if (EFI_ERROR (Status)) {
    return NULL;
  }

  return ConstructUnicodeString (
           L"PCI %04X:%02X:%02X.%X",
           Segment,
           Bus,
           Device,
           Function
           );
}

/**
  Get the bus topology string of the specified device path.

  This function walks FullPath for the first supported messaging device path node
  and builds a short topology string.

  The caller is responsible for freeing the returned NULL-terminated Unicode string.

  @param[in]  FullPath    A pointer to the full device path of a file system.

  @return  A pointer to the allocated, NULL-terminated Unicode string.

**/
STATIC
CHAR16 *
GetDeviceTopologyString (
  IN EFI_DEVICE_PATH_PROTOCOL  *FullPath
  )
{
  EFI_DEVICE_PATH_PROTOCOL  *Node;

  if ((FullPath == NULL) || !IsDevicePathValid (FullPath, 0)) {
    return NULL;
  }

  for (Node = FullPath; !IsDevicePathEnd (Node); Node = NextDevicePathNode (Node)) {
    if (DevicePathType (Node) != MESSAGING_DEVICE_PATH) {
      continue;
    }

    switch (DevicePathSubType (Node)) {
      case MSG_SCSI_DP:
        return ConstructUnicodeString (
                 L"SCSI %u:%u",
                 ((SCSI_DEVICE_PATH *)Node)->Pun,
                 ((SCSI_DEVICE_PATH *)Node)->Lun
                 );

      case MSG_VENDOR_DP:
        if (CompareGuid (&((VENDOR_DEVICE_PATH *)Node)->Guid, &gEfiSasDevicePathGuid)) {
          return ConstructUnicodeString (
                   L"SAS %lX:%lX",
                   ((SAS_DEVICE_PATH *)Node)->SasAddress,
                   ((SAS_DEVICE_PATH *)Node)->Lun
                   );
        }
        break;

      case MSG_SASEX_DP:
        return ConstructUnicodeString (
                 L"SAS %lX:%lX",
                 SwapBytes64 (ReadUnaligned64 ((UINT64 *)(((SASEX_DEVICE_PATH *)Node)->SasAddress))),
                 SwapBytes64 (ReadUnaligned64 ((UINT64 *)(((SASEX_DEVICE_PATH *)Node)->Lun)))
                 );

      case MSG_FIBRECHANNEL_DP:
        return ConstructUnicodeString (
                 L"FC %lX:%lX",
                 ((FIBRECHANNEL_DEVICE_PATH *)Node)->WWN,
                 ((FIBRECHANNEL_DEVICE_PATH *)Node)->Lun
                 );

      case MSG_FIBRECHANNELEX_DP:
        return ConstructUnicodeString (
                 L"FC %lX:%lX",
                 SwapBytes64 (ReadUnaligned64 ((UINT64 *)(((FIBRECHANNELEX_DEVICE_PATH *)Node)->WWN))),
                 SwapBytes64 (ReadUnaligned64 ((UINT64 *)(((FIBRECHANNELEX_DEVICE_PATH *)Node)->Lun)))
                 );

      case MSG_UFS_DP:
        return ConstructUnicodeString (
                 L"UFS %u:%u",
                 ((UFS_DEVICE_PATH *)Node)->Pun,
                 ((UFS_DEVICE_PATH *)Node)->Lun
                 );

      default:
        break;
    }
  }

  return NULL;
}

/**
  Get the partition string of the specified device path.

  This function takes the last hard-drive node of FullPath and builds its
  partition string as "Partition <PartitionNumber>".

  The caller is responsible for freeing the returned NULL-terminated Unicode string.

  @param[in]  FullPath    A pointer to the full device path of a file system.

  @return  A pointer to the allocated, NULL-terminated Unicode string.

**/
STATIC
CHAR16 *
GetDevicePartitionString (
  IN EFI_DEVICE_PATH_PROTOCOL  *FullPath
  )
{
  HARDDRIVE_DEVICE_PATH  *HdDevicePath;

  if ((FullPath == NULL) || !IsDevicePathValid (FullPath, 0)) {
    return NULL;
  }

  HdDevicePath = GenericBdsLibGetLastPartitionDevicePathNode (FullPath);
  if (HdDevicePath != NULL) {
    return ConstructUnicodeString (L"Partition %u", HdDevicePath->PartitionNumber);
  }

  return NULL;
}

/**
  Build a detailed boot description string for a UEFI OS loader hosted on the
  given file system handle.

  The function assembles the string from up to four components:

  Device name   Obtained by calling GetDeviceNameString() first. If that
                returns NULL and Description is provided, Description is
                duplicated and used instead. If Description is also NULL,
                the whole-disk BlockIo handle is located via
                GetDeviceBlockIoHandle() and passed to BmGetBootDescription()
                to derive a generic name. The function returns NULL when no
                device name can be determined.

  PCI Location  A PCI segment/bus/device/function string of the form
                "PCI SSSS:BB:DD.F", produced by GetDevicePciLocationString().
                Absent when the device has no PCI ancestor.

  Bus topology  A short bus-level string such as "SCSI 0:0",
                "SAS 5000C500A1B2C3D4:1", "FC 5000C500A1B2C3D4:1", or
                "UFS 0:0", produced by GetDeviceTopologyString(). Absent when
                no recognised messaging node is present.

  Partition     "Partition <n>" derived from the last hard-drive node in the
                device path via GetDevicePartitionString(). Absent for
                non-partitioned volumes.

  The components are combined as below:
    "DeviceName, Location[/Topology], Partition"

  For example:
      UEFI Samsung SSD 870 EVO, PCI 0000:00:17.0, Partition 1
      UEFI Samsung PM9A1, PCI 0000:01:00.0, Partition 1
      UEFI AVAGO Virtual Disk, PCI 0000:05:00.0/SCSI 0:1, Partition 2
      UEFI SEAGATE ST1200MM0009, PCI 0000:06:00.0/SAS 5000C500A1B2C3D4:1, Partition 1
      UEFI HPE HSV450, PCI 0000:07:00.0/FC 5000C500A1B2C3D4:1, Partition 3
      UEFI KIOXIA UFS, PCI 0000:08:00.0/UFS 0:0, Partition 1

  The caller is responsible for freeing the returned NULL-terminated Unicode string.

  @param[in]  Handle          The handle on which EFI_SIMPLE_FILE_SYSTEM_PROTOCOL
                              is installed.
  @param[in]  Description     Optional NULL-terminated Unicode string of base
                              description to duplicate and extend.

  @return  A pointer to the newly allocated, NULL-terminated Unicode string.

**/
STATIC
CHAR16 *
ConstructUefiOsLoaderAddtionalDescription (
  IN EFI_HANDLE  Handle,
  IN CHAR16      *Description  OPTIONAL
  )
{
  EFI_DEVICE_PATH_PROTOCOL  *FullPath;
  EFI_HANDLE                BlockIoHandle;
  CHAR16                    *DeviceName;
  CHAR16                    *PciLocation;
  CHAR16                    *Topology;
  CHAR16                    *Partition;
  CHAR16                    *String;
  CHAR16                    *TempString;

  FullPath      = NULL;
  BlockIoHandle = NULL;
  DeviceName    = NULL;
  PciLocation   = NULL;
  Topology      = NULL;
  Partition     = NULL;
  String        = NULL;
  TempString    = NULL;

  if (Handle == NULL) {
    return NULL;
  }

  FullPath = DevicePathFromHandle (Handle);

  DeviceName = GetDeviceNameString (FullPath);
  if (DeviceName == NULL) {
    if (Description == NULL) {
      BlockIoHandle = GetDeviceBlockIoHandle (FullPath);
      if (BlockIoHandle != NULL) {
        DeviceName = BmGetBootDescription (BlockIoHandle);
      }
    } else {
      DeviceName = AllocateCopyPool (StrSize (Description), Description);
    }
  }

  if (DeviceName == NULL) {
    return NULL;
  }

  PciLocation = GetDevicePciLocationString (FullPath);
  Topology    = GetDeviceTopologyString (FullPath);
  Partition   = GetDevicePartitionString (FullPath);

  String = ConstructUnicodeString (L"%s", DeviceName);
  if (String == NULL) {
    goto FreeExit;
  }

  if (PciLocation != NULL) {
    TempString = ConstructUnicodeString (L"%s, %s", String, PciLocation);
    if (TempString != NULL) {
      SAFE_FREE_POOL (String);
      String = TempString;
    }
  }

  if (Topology != NULL) {
    TempString = ConstructUnicodeString (L"%s/%s", String, Topology);
    if (TempString != NULL) {
      SAFE_FREE_POOL (String);
      String = TempString;
    }
  }

  if (Partition != NULL) {
    TempString = ConstructUnicodeString (L"%s, %s", String, Partition);
    if (TempString != NULL) {
      SAFE_FREE_POOL (String);
      String = TempString;
    }
  }

FreeExit:
  SAFE_FREE_POOL (DeviceName);
  SAFE_FREE_POOL (PciLocation);
  SAFE_FREE_POOL (Topology);
  SAFE_FREE_POOL (Partition);

  return String;
}

/**
  Append a boot option to output array.

  This function reallocates the boot option array to hold one additional
  element and duplicates the given BootOption into the new slot. The caller
  owns the array and is responsible for freeing it.

  @param[in]  BootOption                The boot option to append.
  @param[out] UpdatedBootOptions        On input, a pointer to the current
                                        array. On output, the reallocated
                                        array with the new element appended.
  @param[out] UpdatedBootOptionsCount   On input, the current element count.
                                        On output, incremented by one.

  @retval EFI_SUCCESS             The boot option was appended successfully.
  @retval EFI_INVALID_PARAMETER   A required parameter is NULL.
  @retval EFI_OUT_OF_RESOURCES    Memory reallocation failed.

**/
STATIC
EFI_STATUS
AppendBootOption (
  IN  EFI_BOOT_MANAGER_LOAD_OPTION  *BootOption,
  OUT EFI_BOOT_MANAGER_LOAD_OPTION  **UpdatedBootOptions,
  OUT UINTN                         *UpdatedBootOptionsCount
  )
{
  EFI_STATUS                    Status;
  EFI_BOOT_MANAGER_LOAD_OPTION  *NewBootOptions;

  if ((BootOption == NULL) ||
      (UpdatedBootOptions == NULL) ||
      (UpdatedBootOptionsCount == NULL))
  {
    return EFI_INVALID_PARAMETER;
  }

  NewBootOptions = AllocateZeroPool (
                     sizeof (EFI_BOOT_MANAGER_LOAD_OPTION) * (*UpdatedBootOptionsCount + 1)
                     );
  if (NewBootOptions == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  if ((*UpdatedBootOptions != NULL) && (*UpdatedBootOptionsCount != 0)) {
    CopyMem (
      NewBootOptions,
      *UpdatedBootOptions,
      sizeof (EFI_BOOT_MANAGER_LOAD_OPTION) * (*UpdatedBootOptionsCount)
      );
  }

  Status = GenericBdsLibDuplicateBootOption (
             &(NewBootOptions[*UpdatedBootOptionsCount]),
             BootOption
             );
  if (EFI_ERROR (Status)) {
    SAFE_FREE_POOL (NewBootOptions);
    return Status;
  }

  SAFE_FREE_POOL (*UpdatedBootOptions);

  *UpdatedBootOptions = NewBootOptions;
  (*UpdatedBootOptionsCount)++;

  return EFI_SUCCESS;
}

/**
  Open and validate a single OS loader from the specified file system handle.

  This function opens the volume associated with the given handle, locates the
  boot file at FilePath, validates it as a valid PE image, and performs security
  verification. If BootOption is provided and validation succeeds, a new
  boot option is produced with the full device path of the OS loader.

  @param[in]  Handle        The handle on which EFI_SIMPLE_FILE_SYSTEM_PROTOCOL
                            is installed.
  @param[in]  FilePath      A pointer to a Unicode string specifying the boot
                            file path relative to the volume root.
  @param[in]  Description   A pointer to a Unicode string describing the boot
                            option. Required when BootOption is not NULL.
  @param[out] BootOption    On output, a pointer to the newly allocated boot
                            option. If NULL, the function only validates the
                            OS loader without creating a boot option. The caller
                            is responsible for freeing it after consuming it.

  @retval EFI_SUCCESS             The OS loader was found and validated.
  @retval EFI_INVALID_PARAMETER   Handle or FilePath is NULL, or BootOption is
                                  not NULL while Description is NULL.
  @retval EFI_OUT_OF_RESOURCES    Memory allocation failed.
  @retval Others                  Other failures.

**/
STATIC
EFI_STATUS
OpenSingleUefiOsLoader (
  IN  EFI_HANDLE                    Handle,
  IN  CHAR16                        *FilePath,
  IN  CHAR16                        *Description  OPTIONAL,
  OUT EFI_BOOT_MANAGER_LOAD_OPTION  **BootOption  OPTIONAL
  )
{
  EFI_STATUS                        Status;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL   *SimpleFileSystem;
  EFI_FILE_HANDLE                   Root;
  EFI_FILE_HANDLE                   FileHandle;
  VOID                              *FileBuffer;
  UINT64                            FileSize;
  EFI_DEVICE_PATH_PROTOCOL          *DevicePath;

  Root       = NULL;
  FileHandle = NULL;
  FileBuffer = NULL;
  FileSize   = 0;
  DevicePath = NULL;

  if ((Handle == NULL) || (FilePath == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  if ((BootOption != NULL) && (Description == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  if (BootOption != NULL) {
    *BootOption = NULL;
  }

  Status = gBS->HandleProtocol (
                          Handle,
                          &gEfiSimpleFileSystemProtocolGuid,
                          (VOID **) &SimpleFileSystem
                          );
  if (EFI_ERROR (Status)) {
    goto FreeExit;
  }

  Status = SimpleFileSystem->OpenVolume (SimpleFileSystem, &Root);
  if (EFI_ERROR (Status)) {
    goto FreeExit;
  }

  Status = Root->Open (Root, &FileHandle, FilePath, EFI_FILE_READ_ONLY, 0);
  if (EFI_ERROR (Status)) {
    goto FreeExit;
  }

  Status = GenericBdsLibValidatePeImage (FileHandle, &FileBuffer, &FileSize);
  if (EFI_ERROR (Status)) {
    goto FreeExit;
  }

  DevicePath = FileDevicePath (Handle, FilePath);
  if (DevicePath == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeExit;
  }

  Status = ExecuteSecurity2Handlers (
                          EFI_AUTH_OPERATION_VERIFY_IMAGE,
                          0,
                          DevicePath,
                          FileBuffer,
                          FileSize,
                          FALSE
                          );
  if (EFI_ERROR (Status)) {
    goto FreeExit;
  }

  if (BootOption) {
    *BootOption = AllocateZeroPool (sizeof (EFI_BOOT_MANAGER_LOAD_OPTION));
    if (*BootOption == NULL) {
      Status = EFI_OUT_OF_RESOURCES;
      goto FreeExit;
    }

    Status = EfiBootManagerInitializeLoadOption (
                          *BootOption,
                          LoadOptionNumberUnassigned,
                          LoadOptionTypeBoot,
                          LOAD_OPTION_ACTIVE,
                          Description,
                          DevicePath,
                          NULL,
                          0
                          );
    if (EFI_ERROR (Status)) {
      EfiBootManagerFreeLoadOption (*BootOption);
      SAFE_FREE_POOL (*BootOption);
      goto FreeExit;
    }
  }

FreeExit:
  if (Root != NULL) {
    Root->Close (Root);
  }

  SAFE_FREE_POOL (FileBuffer);
  SAFE_FREE_POOL (DevicePath);

  return Status;
}

/**
  Enumerate OS loaders in mUefiOsLoaderTbl on the specific file system and produce boot options.

  This function iterates through mUefiOsLoaderTbl and attempts to open and validate
  each OS loader on the volume associated with Handle. An entry is skipped when its
  Callback is set and returns FALSE. For each OS loader found, a new boot option is
  appended to the UpdatedBootOptions output array. If
  AddtionalDescription is provided, the boot option description is formatted as
  "OsName (AddtionalDescription)".

  @param[in]  Handle                    The handle on which EFI_SIMPLE_FILE_SYSTEM_PROTOCOL
                                        is installed.
  @param[in]  AddtionalDescription      Optional pointer to a Unicode string to be appended to
                                        the boot option description.
  @param[out] UpdatedBootOptions        On output, the array of boot options produced for matched
                                        OS loaders. The caller must free it after consuming it.
  @param[out] UpdatedBootOptionsCount   On output, the number of elements in UpdatedBootOptions.

  @retval EFI_SUCCESS             At least one OS loader was found and a boot option was produced.
  @retval EFI_INVALID_PARAMETER   Handle, UpdatedBootOptions, or UpdatedBootOptionsCount is NULL.
  @retval EFI_NOT_FOUND           None of the OS loaders in mUefiOsLoaderTbl is valid on the
                                  specified volume.

**/
STATIC
EFI_STATUS
OpenUefiOsLoader (
  IN  EFI_HANDLE                        Handle,
  IN  CHAR16                            *AddtionalDescription OPTIONAL,
  OUT EFI_BOOT_MANAGER_LOAD_OPTION      **UpdatedBootOptions,
  OUT UINTN                             *UpdatedBootOptionsCount
  )
{
  EFI_STATUS                      Status;
  UINTN                           Index;
  CHAR16                          *DescriptionString;
  EFI_BOOT_MANAGER_LOAD_OPTION    *BootOption;
  BOOLEAN                         FindOsLoader;

  DescriptionString = NULL;
  BootOption        = NULL;
  FindOsLoader      = FALSE;

  if ((Handle == NULL) ||
      (UpdatedBootOptions == NULL) ||
      (UpdatedBootOptionsCount == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  for (Index = 0; mUefiOsLoaderTbl[Index].FilePath != NULL; Index++) {
    if (mUefiOsLoaderTbl[Index].Description == NULL) {
      continue;
    }

    if ((mUefiOsLoaderTbl[Index].Callback != NULL) &&
        !mUefiOsLoaderTbl[Index].Callback (Handle))
    {
      continue;
    }

    if ((AddtionalDescription != NULL) && (*AddtionalDescription != L'\0')) {
      DescriptionString = ConstructUnicodeString (
                                  L"%s (%s)",
                                  mUefiOsLoaderTbl[Index].Description,
                                  AddtionalDescription
                                  );
    }

    Status = OpenSingleUefiOsLoader (
                                  Handle,
                                  (CHAR16 *) mUefiOsLoaderTbl[Index].FilePath,
                                  DescriptionString ? \
                                  DescriptionString : \
                                  ((CHAR16 *) mUefiOsLoaderTbl[Index].Description),
                                  &BootOption
                                  );
    SAFE_FREE_POOL (DescriptionString);
    if (EFI_ERROR (Status)) {
      continue;
    }

    Status = AppendBootOption (BootOption, UpdatedBootOptions, UpdatedBootOptionsCount);
    if (!EFI_ERROR (Status) && (FindOsLoader == FALSE)) {
      FindOsLoader = TRUE;
    }

    EfiBootManagerFreeLoadOption (BootOption);
    SAFE_FREE_POOL (BootOption);
  }

  if (FindOsLoader == FALSE) {
    return EFI_NOT_FOUND;
  }

  return EFI_SUCCESS;
}

/**
  Compares boot priorities of two boot options.

  @param[in]  Left      The left boot option.
  @param[in]  Right     The right boot option.

  @retval   The difference between the Left and Right boot options.

**/
STATIC
INTN
EFIAPI
CompareBootOption (
  IN CONST VOID   *Left,
  IN CONST VOID   *Right
  )
{
  UINTN                         Index;
  EFI_BOOT_MANAGER_LOAD_OPTION  *BootOption1;
  EFI_BOOT_MANAGER_LOAD_OPTION  *BootOption2;
  UINTN                         BootIndex1;
  UINTN                         BootIndex2;
  UINT8                         BootCategory1;
  UINT8                         BootCategory2;
  INTN                          RetVal;

  if ((Left == NULL) || (Right == NULL)) {
    return 0;
  }

  BootOption1   = (EFI_BOOT_MANAGER_LOAD_OPTION *) Left;
  BootOption2   = (EFI_BOOT_MANAGER_LOAD_OPTION *) Right;

  BootIndex1    = mBootCategorySize;
  BootIndex2    = mBootCategorySize;

  BootCategory1 = GenericBdsLibGetBootCategoryByDevicePath (BootOption1->FilePath);
  BootCategory2 = GenericBdsLibGetBootCategoryByDevicePath (BootOption2->FilePath);

  for (Index = 0; Index < mBootCategorySize; Index++) {
    if (BootCategory1 == mBootCategoryData[Index]) {
      BootIndex1 = Index;
    }

    if (BootCategory2 == mBootCategoryData[Index]) {
      BootIndex2 = Index;
    }
  }

  if (BootIndex1 < BootIndex2) {
    RetVal = -1;
  } else if (BootIndex1 > BootIndex2) {
    RetVal = 1;
  } else {
    RetVal = 0;
  }

  return RetVal;
}

/**
  Remove all MemoryMapped(...)/FvFile(...) and Fv(...)/FvFile(...) boot options
  whose device paths do not resolve exactly to an FvFile in the system.

  This removes any boot options that point to binaries built into the firmware
  and have become stale due to any of the following:
  - FvMain's base address or size changed (historical),
  - FvMain's FvNameGuid changed,
  - the FILE_GUID of the pointed-to binary changed,
  - the referenced binary is no longer built into the firmware.

  EfiBootManagerFindLoadOption() used in PlatformRegisterFvBootOption() only
  avoids exact duplicates.

**/
STATIC
VOID
RemoveStaleFvFileOptions (
  VOID
  )
{
  EFI_STATUS                          Status;
  UINTN                               Index;
  UINTN                               BootOptionCount;
  EFI_BOOT_MANAGER_LOAD_OPTION        *BootOptions;
  EFI_DEVICE_PATH_PROTOCOL            *Node1;
  EFI_DEVICE_PATH_PROTOCOL            *Node2;
  EFI_DEVICE_PATH_PROTOCOL            *SearchNode;
  EFI_HANDLE                          FvHandle;
  EFI_FIRMWARE_VOLUME2_PROTOCOL       *FvProtocol;
  MEDIA_FW_VOL_FILEPATH_DEVICE_PATH   *FvFileNode;
  UINTN                               BufferSize;
  EFI_FV_FILETYPE                     FoundType;
  EFI_FV_FILE_ATTRIBUTES              FileAttributes;
  UINT32                              AuthenticationStatus;

  BootOptionCount = 0;
  BootOptions     = NULL;

  BootOptions = EfiBootManagerGetLoadOptions (
                                &BootOptionCount,
                                LoadOptionTypeBoot
                                );
  if ((BootOptions == NULL) || (BootOptionCount == 0)) {
    return;
  }

  for (Index = 0; Index < BootOptionCount; ++Index) {
    //
    // If the device path starts with neither MemoryMapped(...) nor Fv(...),
    // then keep the boot option.
    //
    Node1 = BootOptions[Index].FilePath;
    if (Node1 == NULL) {
      continue;
    }

    if (!((DevicePathType (Node1) == HARDWARE_DEVICE_PATH) &&
          (DevicePathSubType (Node1) == HW_MEMMAP_DP)) &&
        !((DevicePathType (Node1) == MEDIA_DEVICE_PATH) &&
          (DevicePathSubType (Node1) == MEDIA_PIWG_FW_VOL_DP))) {
      continue;
    }

    //
    // If the second device path node is not FvFile(...), then keep the boot
    // option.
    //
    Node2 = NextDevicePathNode (Node1);
    if ((DevicePathType (Node2) != MEDIA_DEVICE_PATH) ||
        (DevicePathSubType (Node2) != MEDIA_PIWG_FW_FILE_DP)) {
      continue;
    }

    //
    // Locate the Firmware Volume2 protocol instance that is denoted by the
    // boot option. If this lookup fails (i.e., the boot option references a
    // firmware volume that doesn't exist), then we'll proceed to delete the
    // boot option.
    //
    SearchNode = Node1;
    Status     = gBS->LocateDevicePath (
                                &gEfiFirmwareVolume2ProtocolGuid,
                                &SearchNode,
                                &FvHandle
                                );
    if (!EFI_ERROR (Status)) {
      //
      // The firmware volume was found; now let's see if it contains the FvFile
      // identified by GUID.
      //
      Status = gBS->HandleProtocol (
                                FvHandle,
                                &gEfiFirmwareVolume2ProtocolGuid,
                                (VOID **) &FvProtocol
                                );
      if (!EFI_ERROR (Status)) {
        FvFileNode = (MEDIA_FW_VOL_FILEPATH_DEVICE_PATH *) Node2;
        //
        // Buffer==NULL means we request metadata only: BufferSize, FoundType,
        // FileAttributes.
        //
        Status = FvProtocol->ReadFile (
                                FvProtocol,
                                &FvFileNode->FvFileName, // NameGuid
                                NULL,                    // Buffer
                                &BufferSize,
                                &FoundType,
                                &FileAttributes,
                                &AuthenticationStatus
                                );
        if (!EFI_ERROR (Status)) {
          //
          // The FvFile was found. Keep the boot option.
          //
          continue;
        }
      }
    }

    //
    // Delete the boot option.
    //
    Status = EfiBootManagerDeleteLoadOptionVariable (
                                BootOptions[Index].OptionNumber,
                                LoadOptionTypeBoot
                                );
    DEBUG_CODE_BEGIN ();
      CHAR16  *DevicePathString;
      DevicePathString = ConvertDevicePathToText (
                                BootOptions[Index].FilePath,
                                FALSE,
                                FALSE
                                );
      DEBUG ((
        EFI_ERROR (Status) ? DEBUG_WARN : DEBUG_VERBOSE,
        "%a: removing stale Boot#%04x %s: %r\n",
        __func__,
        (UINT32) BootOptions[Index].OptionNumber,
        DevicePathString == NULL ? L"<unavailable>" : DevicePathString,
        Status
        ));

      SAFE_FREE_POOL (DevicePathString);
    DEBUG_CODE_END ();
  }

  EfiBootManagerFreeLoadOptions (BootOptions, BootOptionCount);

  return;
}

/**
  Sort boot options by boot category order.

**/
STATIC
VOID
SortBootOptions (
  VOID
  )
{
  EFI_STATUS  Status;

  DEBUG_CODE (
    DEBUG ((DEBUG_VERBOSE, "%a: Dump BootOrder before sorting.\n", __func__));
    DumpBootOrder ();
    );

  Status = GetBootCategoryData (&mBootCategoryData, &mBootCategorySize);
  if (!EFI_ERROR (Status)) {
    EfiBootManagerSortLoadOptionVariable (LoadOptionTypeBoot, CompareBootOption);
  }

  SAFE_FREE_POOL (mBootCategoryData);
  mBootCategorySize = 0;

  DEBUG_CODE (
    DEBUG ((DEBUG_VERBOSE, "%a: Dump BootOrder after sorting.\n", __func__));
    DumpBootOrder ();
    );

  return;
}

/**
  Check if a boot option should be expanded into the customized boot option.

  @param[in]  DevicePath    Pointer to the boot option device path.

  @retval TRUE   The boot option should be expanded.
  @retval FALSE  The boot option should not be expanded.

**/
STATIC
BOOLEAN
IsExpandableBootOption (
  IN CONST EFI_DEVICE_PATH_PROTOCOL  *DevicePath
  )
{
  UINT8  Category;

  Category = GenericBdsLibGetBootCategoryByDevicePath (DevicePath);

  return (BOOLEAN)(Category == EfiBootCategoryHdd);
}

/**
  This function parses the boot manager auto enumerated boot options and makes platform specific
  customizations to it.

  @param[in const] BootOptions            An array of auto enumerated platform boot options.
                                          Output array would be used upon exiting of this function
                                          succefully.
  @param[in const]  BootOptionsCount      The number of elements in BootOptions.
  @param[out] UpdatedBootOptions          An array of boot options that have been customized
                                          for the platform on top of input boot options. This
                                          array would be allocated by this function and would be
                                          freed by caller after consuming it.
  @param[out] UpdatedBootOptionsCount     The number of elements in UpdatedBootOptions.

**/
STATIC
VOID
RefreshBmEnumerateBootOptions (
  IN  CONST EFI_BOOT_MANAGER_LOAD_OPTION  *BootOptions,
  IN  CONST UINTN                         BootOptionsCount,
  OUT       EFI_BOOT_MANAGER_LOAD_OPTION  **UpdatedBootOptions,
  OUT       UINTN                         *UpdatedBootOptionsCount
  )
{
  EFI_STATUS                      Status;
  UINTN                           HandleIndex;
  EFI_HANDLE                      *HandleBuffer;
  UINTN                           HandleCount;
  UINTN                           Index;
  EFI_DEVICE_PATH_PROTOCOL        *FsDevicePath;
  BOOLEAN                         *Deleted;
  CHAR16                          *AddtionalDescription;
  BOOLEAN                         HasOsLoader;
  BOOLEAN                         HasDefaultOsLoader;

  Deleted              = NULL;
  AddtionalDescription = NULL;

  if ((BootOptions == NULL) ||
      (BootOptionsCount == 0) ||
      (UpdatedBootOptions == NULL) ||
      (UpdatedBootOptionsCount == NULL)) {
    return;
  }

  Status = gBS->LocateHandleBuffer (
                        ByProtocol,
                        &gEfiSimpleFileSystemProtocolGuid,
                        NULL,
                        &HandleCount,
                        &HandleBuffer
                        );
  if (EFI_ERROR (Status)) {
    HandleCount  = 0;
    HandleBuffer = NULL;
  }

  Deleted = AllocateZeroPool (BootOptionsCount * sizeof (BOOLEAN));
  if (Deleted == NULL) {
    goto FreeExit;
  }

  for (Index = 0; Index < BootOptionsCount; Index++) {
    if (!IsExpandableBootOption (BootOptions[Index].FilePath)) {
      continue;
    }

    Deleted[Index]     = TRUE;
    HasOsLoader        = FALSE;
    HasDefaultOsLoader = FALSE;

    for (HandleIndex = 0; HandleIndex < HandleCount; HandleIndex++) {
      FsDevicePath = DevicePathFromHandle (HandleBuffer[HandleIndex]);
      if (FsDevicePath == NULL) {
        continue;
      }

      ASSERT (BootOptions[Index].FilePath != NULL);
      ASSERT (GetDevicePathSize (BootOptions[Index].FilePath) > END_DEVICE_PATH_LENGTH);

      if (CompareMem (
            BootOptions[Index].FilePath,
            FsDevicePath,
            GetDevicePathSize (BootOptions[Index].FilePath) - END_DEVICE_PATH_LENGTH)) {
        continue;
      }

      AddtionalDescription = ConstructUefiOsLoaderAddtionalDescription (
                                HandleBuffer[HandleIndex],
                                BootOptions[Index].Description
                                );

      Status = OpenUefiOsLoader (
                                HandleBuffer[HandleIndex],
                                AddtionalDescription,
                                UpdatedBootOptions,
                                UpdatedBootOptionsCount
                                );
      SAFE_FREE_POOL (AddtionalDescription);
      if (!EFI_ERROR (Status)) {
        HasOsLoader = TRUE;
        continue;
      }

      if (HasOsLoader == FALSE) {
        Status = OpenSingleUefiOsLoader (
                                HandleBuffer[HandleIndex],
                                EFI_REMOVABLE_MEDIA_FILE_NAME,
                                NULL,
                                NULL
                                );
        if (!EFI_ERROR (Status)) {
          HasDefaultOsLoader = TRUE;
          continue;
        }
      }
    }

    if ((HasOsLoader == FALSE) && (HasDefaultOsLoader == TRUE)) {
      Deleted[Index] = FALSE;
    }
  }

  for (Index = 0; Index < BootOptionsCount; Index++) {
    if (Deleted[Index] == FALSE) {
      AppendBootOption (
        (EFI_BOOT_MANAGER_LOAD_OPTION *) &BootOptions[Index],
        UpdatedBootOptions,
        UpdatedBootOptionsCount
        );
    }
  }

  for (Index = 0; (*UpdatedBootOptions != NULL) && (Index < *UpdatedBootOptionsCount); Index++) {
    SAFE_FREE_POOL ((*UpdatedBootOptions)[Index].OptionalData);

    (*UpdatedBootOptions)[Index].OptionalData = AllocateCopyPool (sizeof (EFI_GUID), &mBmAutoCreateBootOptionGuid);
    if ((*UpdatedBootOptions)[Index].OptionalData != NULL) {
      (*UpdatedBootOptions)[Index].OptionalDataSize = sizeof (EFI_GUID);
    }
  }

FreeExit:
  SAFE_FREE_POOL (HandleBuffer);
  SAFE_FREE_POOL (Deleted);

  return;
}

/**
  Refresh NV boot options by validating them against currently available
  file systems and synchronizing with the updated boot option list.

  This function performs three operations:
  1. For each non-auto-created NV boot option with a short HDD device path,
     verify that the referenced OS loader still exists on a matching partition.
     If not found, delete the NV variable. If found, remove duplicates from
     UpdatedBootOptions that share the same full device path.
  2. Delete auto-created NV boot options that are no longer present in
     UpdatedBootOptions.
  3. Add entries from UpdatedBootOptions that are not yet in NV storage.

  @param[out] UpdatedBootOptions        A pointer to the boot option array
                                        to be synchronized with NV storage.
  @param[out] UpdatedBootOptionsCount   A pointer to the element count of
                                        UpdatedBootOptions.

**/
STATIC
VOID
RefreshNvBootOptions (
  OUT EFI_BOOT_MANAGER_LOAD_OPTION  **UpdatedBootOptions,
  OUT UINTN                         *UpdatedBootOptionsCount
  )
{
  EFI_STATUS                        Status;
  UINTN                             HandleIndex;
  UINTN                             HandleCount;
  EFI_HANDLE                        *HandleBuffer;
  UINTN                             NvOptionIndex;
  UINTN                             OptionIndex;
  EFI_BOOT_MANAGER_LOAD_OPTION      *NvBootOptions;
  UINTN                             NvBootOptionsCount;
  HARDDRIVE_DEVICE_PATH             *HddDevicePath;
  EFI_DEVICE_PATH_PROTOCOL          *DevicePath;
  CHAR16                            *PathName;
  CHAR16                            *String;
  CHAR16                            *NewString;
  BOOLEAN                           Deleted;

  NvBootOptions      = NULL;
  NvBootOptionsCount = 0;
  HandleBuffer       = NULL;
  HandleCount        = 0;
  PathName           = NULL;
  String             = NULL;
  NewString          = NULL;

  if ((UpdatedBootOptions == NULL) ||
      (UpdatedBootOptionsCount == NULL)) {
    return;
  }

  NvBootOptions = EfiBootManagerGetLoadOptions (&NvBootOptionsCount, LoadOptionTypeBoot);
  if ((NvBootOptions == NULL) || (NvBootOptionsCount == 0)) {
    goto FreeExit;
  }

  Status = gBS->LocateHandleBuffer (
                      ByProtocol,
                      &gEfiSimpleFileSystemProtocolGuid,
                      NULL,
                      &HandleCount,
                      &HandleBuffer
                      );
  if (EFI_ERROR (Status)) {
    goto FreeExit;
  }

  for (NvOptionIndex = 0; NvOptionIndex < NvBootOptionsCount; NvOptionIndex++) {
    if (BmIsAutoCreateBootOption (&NvBootOptions[NvOptionIndex])) {
      continue;
    }

    if (!IsExpandableBootOption (NvBootOptions[NvOptionIndex].FilePath)) {
      continue;
    }

    HddDevicePath = GenericBdsLibGetLastPartitionDevicePathNode (NvBootOptions[NvOptionIndex].FilePath);
    if (HddDevicePath == NULL) {
      continue;
    }

    for (HandleIndex = 0, Deleted = TRUE; HandleIndex < HandleCount; HandleIndex++) {
      DevicePath = DevicePathFromHandle (HandleBuffer[HandleIndex]);
      if (DevicePath == NULL) {
        continue;
      }

      if (!IsExpandableBootOption (DevicePath)) {
        continue;
      }

      DevicePath = (EFI_DEVICE_PATH_PROTOCOL *) GenericBdsLibGetLastPartitionDevicePathNode (DevicePath);
      if (DevicePath == NULL) {
        continue;
      }

      if (CompareMem (HddDevicePath, DevicePath, DevicePathNodeLength (HddDevicePath))) {
        continue;
      }

      PathName = GenericBdsLibGetFilePathName (NvBootOptions[NvOptionIndex].FilePath);
      if (PathName == NULL) {
        break;
      }

      Status = OpenSingleUefiOsLoader (
                                HandleBuffer[HandleIndex],
                                PathName,
                                NULL,
                                NULL
                                );
      if (EFI_ERROR (Status)) {
        break;
      }

      Deleted = FALSE;

      String = ConstructUefiOsLoaderAddtionalDescription (
                                HandleBuffer[HandleIndex],
                                NULL
                                );
      if (String) {
        ASSERT (NvBootOptions[NvOptionIndex].Description != NULL);
        if (!StrStr (NvBootOptions[NvOptionIndex].Description, String)) {
          NewString = ConstructUnicodeString (
                                L"%s (%s)",
                                NvBootOptions[NvOptionIndex].Description,
                                String
                                );
          if (NewString) {
            SAFE_FREE_POOL (NvBootOptions[NvOptionIndex].Description);
            NvBootOptions[NvOptionIndex].Description = NewString;
            EfiBootManagerLoadOptionToVariable (
              (CONST EFI_BOOT_MANAGER_LOAD_OPTION *) &NvBootOptions[NvOptionIndex]
              );
          }
        }
      }

      SAFE_FREE_POOL (String);

      DevicePath = FileDevicePath (HandleBuffer[HandleIndex], PathName);
      if (DevicePath == NULL) {
        break;
      }

      for (OptionIndex = 0; OptionIndex < *UpdatedBootOptionsCount; OptionIndex++) {
        if (CompareDevicePath (DevicePath, (*UpdatedBootOptions)[OptionIndex].FilePath)) {
          EfiBootManagerFreeLoadOption (&(*UpdatedBootOptions)[OptionIndex]);
          ZeroMem (&(*UpdatedBootOptions)[OptionIndex], sizeof (EFI_BOOT_MANAGER_LOAD_OPTION));

          if ((OptionIndex + 1) < *UpdatedBootOptionsCount) {
            CopyMem (
              &((*UpdatedBootOptions)[OptionIndex]),
              &((*UpdatedBootOptions)[OptionIndex + 1]),
              (*UpdatedBootOptionsCount - OptionIndex - 1) * sizeof (EFI_BOOT_MANAGER_LOAD_OPTION)
              );
          }

          (*UpdatedBootOptionsCount)--;
          OptionIndex--;
        }
      }

      SAFE_FREE_POOL (DevicePath);
      break;
    }

    SAFE_FREE_POOL (PathName);

    if (Deleted) {
      EfiBootManagerDeleteLoadOptionVariable (NvBootOptions[NvOptionIndex].OptionNumber, LoadOptionTypeBoot);

      EfiBootManagerFreeLoadOption (&NvBootOptions[NvOptionIndex]);
      ZeroMem (&NvBootOptions[NvOptionIndex], sizeof (EFI_BOOT_MANAGER_LOAD_OPTION));

      if ((NvOptionIndex + 1) < NvBootOptionsCount) {
        CopyMem (
          &NvBootOptions[NvOptionIndex],
          &NvBootOptions[NvOptionIndex + 1],
          (NvBootOptionsCount - NvOptionIndex - 1) * sizeof (EFI_BOOT_MANAGER_LOAD_OPTION)
          );
      }

      NvBootOptionsCount--;
      NvOptionIndex--;
    }
  }

  for (NvOptionIndex = 0; NvOptionIndex < NvBootOptionsCount; NvOptionIndex++) {
    if (BmIsAutoCreateBootOption (&NvBootOptions[NvOptionIndex])) {
      if (EfiBootManagerFindLoadOption (&NvBootOptions[NvOptionIndex], *UpdatedBootOptions, *UpdatedBootOptionsCount) == -1) {
        EfiBootManagerDeleteLoadOptionVariable (NvBootOptions[NvOptionIndex].OptionNumber, LoadOptionTypeBoot);
      }
    }
  }

  for (OptionIndex = 0; OptionIndex < *UpdatedBootOptionsCount; OptionIndex++) {
    if (EfiBootManagerFindLoadOption (&(*UpdatedBootOptions)[OptionIndex], NvBootOptions, NvBootOptionsCount) == -1) {
      EfiBootManagerAddLoadOptionVariable (&(*UpdatedBootOptions)[OptionIndex], (UINTN) -1);
    }
  }

FreeExit:
  EfiBootManagerFreeLoadOptions (NvBootOptions, NvBootOptionsCount);

  SAFE_FREE_POOL (HandleBuffer);

  return;
}

/**
  This function allows platform to refresh all boot options specific to the platform. Within
  this function, platform can make modifications to the auto enumerated platform boot options
  as well as NV boot options.

  @param[in const] BootOptions              An array of auto enumerated platform boot options.
                                            This array will be freed by caller upon successful
                                            exit of this function and output array would be used.
  @param[in const] BootOptionsCount         The number of elements in BootOptions.
  @param[out]      UpdatedBootOptions       An array of boot options that have been customized
                                            for the platform on top of input boot options. This
                                            array would be allocated by REFRESH_ALL_BOOT_OPTIONS
                                            and would be freed by caller after consuming it.
  @param[out]      UpdatedBootOptionsCount  The number of elements in UpdatedBootOptions.

  @retval EFI_SUCCESS                       Platform refresh to input BootOptions and
                                            BootCount have been done.

**/
STATIC
EFI_STATUS
EFIAPI
RefreshAllBootOptions (
  IN  CONST EFI_BOOT_MANAGER_LOAD_OPTION    *BootOptions,
  IN  CONST UINTN                           BootOptionsCount,
  OUT       EFI_BOOT_MANAGER_LOAD_OPTION    **UpdatedBootOptions,
  OUT       UINTN                           *UpdatedBootOptionsCount
  )
{
  if ((BootOptions == NULL) ||
      (BootOptionsCount == 0) ||
      (UpdatedBootOptions == NULL) ||
      (UpdatedBootOptionsCount == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  *UpdatedBootOptions      = NULL;
  *UpdatedBootOptionsCount = 0;

  RefreshBmEnumerateBootOptions (
    BootOptions,
    BootOptionsCount,
    UpdatedBootOptions,
    UpdatedBootOptionsCount
    );

  RefreshNvBootOptions (
    UpdatedBootOptions,
    UpdatedBootOptionsCount
    );

  RemoveStaleFvFileOptions ();

  SortBootOptions ();

  return EFI_SUCCESS;
}

EDKII_PLATFORM_BOOT_MANAGER_PROTOCOL  mPlatformBootManager = {
  EDKII_PLATFORM_BOOT_MANAGER_PROTOCOL_REVISION,
  RefreshAllBootOptions
};

/**
  Notification function of END_OF_DXE.

  This is a notification function registered on the END_OF_DXE event. It ensures
  this driver's implementation of the EDKII Platform Boot Manager Protocol is the
  one in effect: it first locates and uninstalls any existing instances of
  gEdkiiPlatformBootManagerProtocolGuid, then installs mPlatformBootManager onto a
  fresh handle.

  @param[in]  Event         A pointer to the Event that triggered the callback.
  @param[in]  Context       A pointer to private data registered with the callback function.

**/
STATIC
VOID
EFIAPI
PlatformBootManagerEndOfDxeCallback (
  IN EFI_EVENT    Event,
  IN VOID         *Context
  )
{
  EFI_STATUS                            Status;
  UINTN                                 Index;
  UINTN                                 HandleCount;
  EFI_HANDLE                            *HandleBuffer;
  EDKII_PLATFORM_BOOT_MANAGER_PROTOCOL  *Interface;
  EFI_HANDLE                            Handle;

  HandleCount  = 0;
  HandleBuffer = NULL;
  Handle       = NULL;

  Status = gBS->LocateHandleBuffer (
                              ByProtocol,
                              &gEdkiiPlatformBootManagerProtocolGuid,
                              NULL,
                              &HandleCount,
                              &HandleBuffer
                              );
  if (!EFI_ERROR (Status)) {
    for (Index = 0; Index < HandleCount; Index++) {
      Status = gBS->HandleProtocol (
                              HandleBuffer[Index],
                              &gEdkiiPlatformBootManagerProtocolGuid,
                              (VOID **) &Interface
                              );
      if (EFI_ERROR (Status)) {
        continue;
      }

      gBS->UninstallProtocolInterface (
                              HandleBuffer[Index],
                              &gEdkiiPlatformBootManagerProtocolGuid,
                              (VOID *) Interface
                              );
    }
  }

  Status = gBS->InstallMultipleProtocolInterfaces (
                              &Handle,
                              &gEdkiiPlatformBootManagerProtocolGuid,
                              &mPlatformBootManager,
                              NULL
                              );
  if (EFI_ERROR (Status)) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Failed to install PlatformBootManager Protocol - %r\n",
      __func__,
      Status
      ));
  }

  SAFE_FREE_POOL (HandleBuffer);

  return;
}

/**
  Report status code listener for the DXE phase.

  This listener filters for the BDS "start image" progress code
  (STATUS_CODE_BDS_START_IMAGE). When that code is reported, BDS is about to
  hand control to the selected boot option, so this routine logs a boot-complete
  banner and prints the description and device path of the current boot option
  (resolved from the BootCurrent variable). All other status codes are ignored.

  @param[in]  CodeType      Indicates the type of status code being reported.
  @param[in]  Value         Describes the current status of a hardware or software entity.
                            This included information about the class and subclass that is
                            used to classify the entity as well as an operation.
  @param[in]  Instance      The enumeration of a hardware or software entity within the system.
                            A system may contain multiple entities that match a class/subclass
                            pairing. The instance differentiates between them. An instance of 0
                            indicates that instance information is unavailable, not meaningful,
                            or not relevant. Valid instance numbers start with 1.
  @param[in]  CallerId      This optional parameter may be used to identify the caller.
                            This parameter allows the status code driver to apply different rules
                            to different callers.
  @param[in]  Data          This optional parameter may be used to pass additional data.

  @retval EFI_SUCCESS       The reported status code was the BDS start-image code and the
                            current boot option was successfully logged.
  @retval EFI_UNSUPPORTED   The reported status code is not the BDS start-image progress code.
  @retval Others            Failed to read the BootCurrent variable or convert it to a load option.

**/
STATIC
EFI_STATUS
EFIAPI
PlatformBootManagerStatusCodeListenerDxe (
  IN EFI_STATUS_CODE_TYPE       CodeType,
  IN EFI_STATUS_CODE_VALUE      Value,
  IN UINT32                     Instance,
  IN EFI_GUID                   *CallerId,
  IN EFI_STATUS_CODE_DATA       *Data
  )
{
  EFI_STATUS                    Status;
  UINT16                        BootCurrent;
  UINTN                         BootCurrentSize;
  EFI_BOOT_MANAGER_LOAD_OPTION  BootOption;
  CHAR16                        BootOptionName[sizeof ("Boot####")];
  CHAR16                        *DevicePathString;
  static BOOLEAN                PrintBootComplete = FALSE;

  DevicePathString = NULL;

  ZeroMem (&BootOption, sizeof (BootOption));
  ZeroMem (BootOptionName, sizeof (BootOptionName));

  if (!(((CodeType & EFI_STATUS_CODE_TYPE_MASK) == EFI_PROGRESS_CODE) &&
        (Value == STATUS_CODE_BDS_START_IMAGE))) {
    return EFI_UNSUPPORTED;
  }

  if (PrintBootComplete == FALSE) {
    DEBUG ((DEBUG_ERROR, ">>>>>>>> UEFI Boot Complete <<<<<<<<\n"));
    PrintBootComplete = TRUE;
  }

  BootCurrentSize = sizeof (BootCurrent);
  Status = gRT->GetVariable (
                      EFI_BOOT_CURRENT_VARIABLE_NAME,
                      &gEfiGlobalVariableGuid,
                      NULL,
                      &BootCurrentSize,
                      (VOID *) &BootCurrent
                      );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  UnicodeSPrint (
    BootOptionName,
    sizeof (BootOptionName),
    L"Boot%04x",
    BootCurrent
    );

  Status = EfiBootManagerVariableToLoadOption (BootOptionName, &BootOption);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  DevicePathString = ConvertDevicePathToText (BootOption.FilePath, FALSE, FALSE);

  DEBUG ((
    DEBUG_ERROR,
    DevicePathString ? "Booting %s (%s)\n\n" : "Booting %s%s\n\n",
    BootOption.Description,
    DevicePathString ? DevicePathString : L""
    ));

  SAFE_FREE_POOL (DevicePathString);

  EfiBootManagerFreeLoadOption (&BootOption);

  return EFI_SUCCESS;
}

/**
  Notification function of EVT_SIGNAL_EXIT_BOOT_SERVICES.

  This is a notification function registered on the EVT_SIGNAL_EXIT_BOOT_SERVICES
  event. It performs cleanup before the OS takes over: using the
  EFI_RSC_HANDLER_PROTOCOL passed in via Context, it unregisters the report status
  code listener (PlatformBootManagerStatusCodeListenerDxe) that was installed at
  driver entry, then closes the event itself.

  @param[in]  Event         Event whose notification function is being invoked.
  @param[in]  Context       Pointer to the notification function's context, which is the
                            EFI_RSC_HANDLER_PROTOCOL used to unregister the status code listener.

**/
STATIC
VOID
EFIAPI
PlatformBootManagerExitBootServicesCallback (
  IN EFI_EVENT              Event,
  IN VOID                   *Context
  )
{
  EFI_RSC_HANDLER_PROTOCOL  *RscHandlerProtocol;

  if (Context == NULL) {
    return;
  }

  RscHandlerProtocol = (EFI_RSC_HANDLER_PROTOCOL *) Context;
  RscHandlerProtocol->Unregister (PlatformBootManagerStatusCodeListenerDxe);

  gBS->CloseEvent (Event);

  return;
}

/**
  The entry point for platform boot manager dxe driver.

  @param[in]  ImageHandle   The image handle of the process.
  @param[in]  SystemTable   The EFI System Table pointer.

  @retval EFI_SUCCESS       Function completed successfully.
  @retval Others            Function occur errors.

**/
EFI_STATUS
EFIAPI
PlatformBootManagerDxeEntryPoint (
  IN EFI_HANDLE             ImageHandle,
  IN EFI_SYSTEM_TABLE       *SystemTable
  )
{
  EFI_STATUS                Status;
  EFI_RSC_HANDLER_PROTOCOL  *RscHandlerProtocol;
  EFI_EVENT                 ExitBootServicesEvent;
  EFI_EVENT                 EndOfDxeEvent;

  ExitBootServicesEvent = NULL;
  EndOfDxeEvent         = NULL;

  Status = gBS->LocateProtocol (&gEfiRscHandlerProtocolGuid, NULL, (VOID *) &RscHandlerProtocol);
  if (!EFI_ERROR (Status)) {
    Status = RscHandlerProtocol->Register (PlatformBootManagerStatusCodeListenerDxe, TPL_CALLBACK);
    if (!EFI_ERROR (Status)) {
      Status = gBS->CreateEventEx (
                            EVT_NOTIFY_SIGNAL,
                            TPL_CALLBACK,
                            PlatformBootManagerExitBootServicesCallback,
                            (VOID *) RscHandlerProtocol,
                            &gEfiEventExitBootServicesGuid,
                            &ExitBootServicesEvent
                            );
      if (EFI_ERROR (Status)) {
        RscHandlerProtocol->Unregister (PlatformBootManagerStatusCodeListenerDxe);
      }
    }
  }

  Status = gBS->CreateEventEx (
                            EVT_NOTIFY_SIGNAL,
                            TPL_CALLBACK,
                            PlatformBootManagerEndOfDxeCallback,
                            NULL,
                            &gEfiEndOfDxeEventGroupGuid,
                            &EndOfDxeEvent
                            );
  if (EFI_ERROR (Status)) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Failed to register an event callback on EndOfDxe - %r.\n",
      __func__,
      Status
      ));
  }

  return EFI_SUCCESS;
}
