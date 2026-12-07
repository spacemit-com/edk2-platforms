/** @file
*  SMBIOS Memory Device records for SpacemiT K3 on-board memory.
*  Capacity is read from HOB; no SPD or PlatformData dependency.
*
*  Copyright (c) 2024, SpacemiT Co., Ltd. All rights reserved.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include "MemorySubClass.h"

STATIC EFI_SMBIOS_PROTOCOL  *mSmbios = NULL;

STATIC
UINT64
GetTotalMemorySize (
  VOID
  )
{
  EFI_PEI_HOB_POINTERS  Hob;
  UINT64                Total;

  Total   = 0;
  Hob.Raw = GetHobList ();
  while (!END_OF_HOB_LIST (Hob)) {
    if ((Hob.Header->HobType == EFI_HOB_TYPE_RESOURCE_DESCRIPTOR) &&
        (Hob.ResourceDescriptor->ResourceType == EFI_RESOURCE_SYSTEM_MEMORY) &&
        ((Hob.ResourceDescriptor->ResourceAttribute & EFI_RESOURCE_ATTRIBUTE_TESTED) != 0))
    {
      //
      // ResourceLength is in bytes.
      //
      Total += Hob.ResourceDescriptor->ResourceLength;
    }

    Hob.Raw = GET_NEXT_HOB (Hob);
  }

  return Total;
}

STATIC
EFI_STATUS
SmbiosAddType16Table (
  OUT EFI_SMBIOS_HANDLE  *MemArraySmbiosHandle
  )
{
  EFI_STATUS           Status;
  SMBIOS_TABLE_TYPE16  *Type16Record;

  if (MemArraySmbiosHandle == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Type16Record = AllocateZeroPool (sizeof (SMBIOS_TABLE_TYPE16) + 1 + 1);
  if (Type16Record == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Type16Record->Hdr.Type                     = EFI_SMBIOS_TYPE_PHYSICAL_MEMORY_ARRAY;
  Type16Record->Hdr.Length                   = sizeof (SMBIOS_TABLE_TYPE16);
  Type16Record->Hdr.Handle                   = 0x0;
  Type16Record->Location                     = MemoryArrayLocationSystemBoard;
  Type16Record->Use                          = MemoryArrayUseSystemMemory;
  Type16Record->MemoryErrorCorrection        = MemoryErrorCorrectionNone;
  Type16Record->MemoryErrorInformationHandle = 0xFFFE;
  Type16Record->NumberOfMemoryDevices        = 1;
  Type16Record->MaximumCapacity              = 0x80000000;
  Type16Record->ExtendedMaximumCapacity      = PcdGet64 (PcdMaxMemoryCapacity);

  *MemArraySmbiosHandle = SMBIOS_HANDLE_PI_RESERVED;
  Status                = mSmbios->Add (mSmbios, NULL, MemArraySmbiosHandle, (EFI_SMBIOS_TABLE_HEADER *)Type16Record);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "[%a]:[%dL] Smbios Type16 Table Log Failed! %r\n", __func__, __LINE__, Status));
  }

  FreePool (Type16Record);
  return Status;
}

STATIC
EFI_STATUS
SmbiosAddType19Table (
  IN EFI_SMBIOS_HANDLE  MemArraySmbiosHandle
  )
{
  EFI_STATUS            Status;
  EFI_STATUS            AddStatus;
  SMBIOS_TABLE_TYPE19   *Type19Record;
  EFI_PEI_HOB_POINTERS  Hob;
  EFI_SMBIOS_HANDLE     MemArrayMappedAddrSmbiosHandle;
  UINT64                Start;
  UINT64                End;

  Status       = EFI_SUCCESS;
  Type19Record = AllocateZeroPool (sizeof (SMBIOS_TABLE_TYPE19) + 1 + 1);
  if (Type19Record == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Type19Record->Hdr.Type          = EFI_SMBIOS_TYPE_MEMORY_ARRAY_MAPPED_ADDRESS;
  Type19Record->Hdr.Length        = sizeof (SMBIOS_TABLE_TYPE19);
  Type19Record->Hdr.Handle        = 0x0;
  Type19Record->MemoryArrayHandle = MemArraySmbiosHandle;
  Type19Record->PartitionWidth    = 1;

  Hob.Raw = GetHobList ();
  while (!END_OF_HOB_LIST (Hob)) {
    if ((Hob.Header->HobType == EFI_HOB_TYPE_RESOURCE_DESCRIPTOR) &&
        (Hob.ResourceDescriptor->ResourceType == EFI_RESOURCE_SYSTEM_MEMORY) &&
        ((Hob.ResourceDescriptor->ResourceAttribute & EFI_RESOURCE_ATTRIBUTE_TESTED) != 0) &&
        (Hob.ResourceDescriptor->ResourceLength > 0))
    {
      Start = Hob.ResourceDescriptor->PhysicalStart;
      End   = Start + Hob.ResourceDescriptor->ResourceLength - 1;

      //
      // SMBIOS Type 19 address fields: StartingAddress/EndingAddress are 32-bit
      // and in kilobytes; ExtendedStartingAddress/ExtendedEndingAddress are
      // 64-bit and in bytes. Use the 32-bit fields when the range fits below
      // 4GB; otherwise set them to the 0xFFFFFFFF sentinel and use the
      // extended fields. One record is added per contiguous range.
      //
      if (End < BASE_4GB) {
        Type19Record->StartingAddress         = (UINT32)RShiftU64 (Start, 10);
        Type19Record->EndingAddress           = (UINT32)RShiftU64 (End, 10);
        Type19Record->ExtendedStartingAddress = 0;
        Type19Record->ExtendedEndingAddress   = 0;
      } else {
        Type19Record->StartingAddress         = 0xFFFFFFFF;
        Type19Record->EndingAddress           = 0xFFFFFFFF;
        Type19Record->ExtendedStartingAddress = Start;
        Type19Record->ExtendedEndingAddress   = End;
      }

      MemArrayMappedAddrSmbiosHandle = SMBIOS_HANDLE_PI_RESERVED;
      AddStatus                      = mSmbios->Add (
                                                  mSmbios,
                                                  NULL,
                                                  &MemArrayMappedAddrSmbiosHandle,
                                                  (EFI_SMBIOS_TABLE_HEADER *)Type19Record
                                                  );
      if (EFI_ERROR (AddStatus)) {
        DEBUG ((
          DEBUG_ERROR,
          "[%a]:[%dL] Smbios Type19 Table Log Failed! %r\n",
          __func__,
          __LINE__,
          AddStatus
          ));
        //
        // Preserve the first failure instead of letting a later successful
        // Add overwrite it.
        //
        if (!EFI_ERROR (Status)) {
          Status = AddStatus;
        }
      }
    }

    Hob.Raw = GET_NEXT_HOB (Hob);
  }

  FreePool (Type19Record);
  return Status;
}

STATIC
EFI_STATUS
SmbiosAddType17Table (
  IN EFI_SMBIOS_HANDLE  MemArraySmbiosHandle
  )
{
  STATIC CONST CHAR8  DeviceLocator[] = "System Memory";
  STATIC CONST CHAR8  Manufacturer[]  = "SpacemiT";

  EFI_STATUS           Status;
  SMBIOS_TABLE_TYPE17  *Type17Record;
  EFI_SMBIOS_HANDLE    MemDevSmbiosHandle;
  UINT64               TotalBytes;
  UINT64               TotalMB;
  UINT16               Size;
  UINT32               ExtendedSize;
  UINTN                TableSize;
  CHAR8                *OptionalStrStart;

  TotalBytes = GetTotalMemorySize ();
  TotalMB    = RShiftU64 (TotalBytes, 20);

  if (TotalMB >= 0x7FFF) {
    Size         = 0x7FFF;
    ExtendedSize = (UINT32)TotalMB;
  } else {
    Size         = (UINT16)TotalMB;
    ExtendedSize = 0;
  }

  TableSize = sizeof (SMBIOS_TABLE_TYPE17) +
              sizeof (DeviceLocator) +
              sizeof (Manufacturer) +
              1;

  Type17Record = AllocateZeroPool (TableSize);
  if (Type17Record == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Type17Record->Hdr.Type                                          = EFI_SMBIOS_TYPE_MEMORY_DEVICE;
  Type17Record->Hdr.Length                                        = sizeof (SMBIOS_TABLE_TYPE17);
  Type17Record->Hdr.Handle                                        = 0;
  Type17Record->MemoryArrayHandle                                 = MemArraySmbiosHandle;
  Type17Record->MemoryErrorInformationHandle                      = 0xFFFE;
  Type17Record->TotalWidth                                        = 0xFFFF;
  Type17Record->DataWidth                                         = 0xFFFF;
  Type17Record->Size                                              = Size;
  Type17Record->FormFactor                                        = MemoryFormFactorChip;
  Type17Record->DeviceLocator                                     = 1;
  Type17Record->BankLocator                                       = 0;
  Type17Record->MemoryType                                        = MemoryTypeUnknown;
  Type17Record->TypeDetail.Unknown                                = 1;
  Type17Record->Speed                                             = 0;
  Type17Record->Manufacturer                                      = 2;
  Type17Record->SerialNumber                                      = 0;
  Type17Record->AssetTag                                          = 0;
  Type17Record->PartNumber                                        = 0;
  Type17Record->ExtendedSize                                      = ExtendedSize;
  Type17Record->MemoryTechnology                                  = MemoryTechnologyDram;
  Type17Record->MemoryOperatingModeCapability.Bits.VolatileMemory = 1;
  Type17Record->VolatileSize                                      = TotalBytes;

  OptionalStrStart = (CHAR8 *)(Type17Record + 1);
  CopyMem (OptionalStrStart, DeviceLocator, sizeof (DeviceLocator));
  OptionalStrStart += sizeof (DeviceLocator);
  CopyMem (OptionalStrStart, Manufacturer, sizeof (Manufacturer));

  MemDevSmbiosHandle = SMBIOS_HANDLE_PI_RESERVED;
  Status             = mSmbios->Add (
                                  mSmbios,
                                  NULL,
                                  &MemDevSmbiosHandle,
                                  (EFI_SMBIOS_TABLE_HEADER *)Type17Record
                                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((
      DEBUG_ERROR,
      "[%a]:[%dL] Smbios Type17 Table Log Failed! %r\n",
      __func__,
      __LINE__,
      Status
      ));
  }

  FreePool (Type17Record);
  return Status;
}

EFI_STATUS
EFIAPI
MemorySubClassEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS         Status;
  EFI_STATUS         AddStatus;
  EFI_SMBIOS_HANDLE  MemArraySmbiosHandle;

  Status = gBS->LocateProtocol (&gEfiSmbiosProtocolGuid, NULL, (VOID **)&mSmbios);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = SmbiosAddType16Table (&MemArraySmbiosHandle);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Smbios Add Type16 Table Failed. %r\n", Status));
    return Status;
  }

  AddStatus = SmbiosAddType19Table (MemArraySmbiosHandle);
  if (EFI_ERROR (AddStatus)) {
    DEBUG ((DEBUG_ERROR, "Smbios Add Type19 Table Failed. %r\n", AddStatus));
    Status = AddStatus;
  }

  AddStatus = SmbiosAddType17Table (MemArraySmbiosHandle);
  if (EFI_ERROR (AddStatus)) {
    DEBUG ((DEBUG_ERROR, "Smbios Add Type17 Table Failed. %r\n", AddStatus));
    if (!EFI_ERROR (Status)) {
      Status = AddStatus;
    }
  }

  return Status;
}
