/** @file
*
*  Copyright (c) 2025, Spacemit Limited. All rights reserved.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
*
**/

#include "SystemSlots.h"

STATIC EFI_SMBIOS_PROTOCOL  *mSmbios = NULL;

STATIC UINT8
NumLanesToSlotType (
  IN UINT32  NumLanes
  )
{
  switch (NumLanes) {
    case 1:  return SlotTypePciExpressGen3X1;
    case 2:  return SlotTypePciExpressGen3X2;
    case 4:  return SlotTypePciExpressGen3X4;
    case 8:  return SlotTypePciExpressGen3X8;
    case 16: return SlotTypePciExpressGen3X16;
    default: return SlotTypePciExpressGen3X1;
  }
}

STATIC UINT8
NumLanesToSlotDataBusWidth (
  IN UINT32  NumLanes
  )
{
  switch (NumLanes) {
    case 1:  return SlotDataBusWidth1X;
    case 2:  return SlotDataBusWidth2X;
    case 4:  return SlotDataBusWidth4X;
    case 8:  return SlotDataBusWidth8X;
    case 16: return SlotDataBusWidth16X;
    default: return SlotDataBusWidth1X;
  }
}

STATIC EFI_STATUS
SmbiosAddType9Table (
  IN UINT32  SlotIndex,
  IN UINT32  NumLanes
  )
{
  EFI_STATUS          Status;
  EFI_SMBIOS_HANDLE   SmbiosHandle;
  SMBIOS_TABLE_TYPE9  *SmbiosRecord;
  CHAR8               *OptionalStrStart;
  CHAR8               SlotDesignation[32];
  UINTN               SlotStrLen;
  UINTN               TotalSize;

  AsciiSPrint (SlotDesignation, sizeof (SlotDesignation), "PCIe Slot %d", SlotIndex);
  SlotStrLen = AsciiStrLen (SlotDesignation);
  //
  // TYPE9_BASE_LENGTH excludes the PeerGroups[1] tail array; this holds only
  // because PeerGroupingCount is always 0. See SystemSlots.h for the contract.
  //
  TotalSize = TYPE9_BASE_LENGTH + SlotStrLen + 1 + 1;

  SmbiosRecord = AllocateZeroPool (TotalSize);
  if (SmbiosRecord == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  SmbiosRecord->Hdr.Type   = EFI_SMBIOS_TYPE_SYSTEM_SLOTS;
  SmbiosRecord->Hdr.Length = (UINT8)TYPE9_BASE_LENGTH;
  SmbiosRecord->Hdr.Handle = 0;

  SmbiosRecord->SlotDesignation   = 1;
  SmbiosRecord->SlotType          = NumLanesToSlotType (NumLanes);
  SmbiosRecord->SlotDataBusWidth  = NumLanesToSlotDataBusWidth (NumLanes);
  SmbiosRecord->CurrentUsage      = SlotUsageAvailable;
  SmbiosRecord->SlotLength        = SlotLengthOther;
  SmbiosRecord->SlotID            = (UINT16)(SlotIndex + 1);
  SmbiosRecord->SegmentGroupNum   = (UINT16)SlotIndex;
  SmbiosRecord->BusNum            = 0x01;
  SmbiosRecord->DevFuncNum        = 0x00;
  SmbiosRecord->DataBusWidth      = NumLanesToSlotDataBusWidth (NumLanes);
  SmbiosRecord->PeerGroupingCount = 0;

  OptionalStrStart = (CHAR8 *)SmbiosRecord + TYPE9_BASE_LENGTH;
  AsciiStrCpyS (OptionalStrStart, SlotStrLen + 1, SlotDesignation);

  SmbiosHandle = SMBIOS_HANDLE_PI_RESERVED;
  Status       = mSmbios->Add (
                            mSmbios,
                            NULL,
                            &SmbiosHandle,
                            (EFI_SMBIOS_TABLE_HEADER *)SmbiosRecord
                            );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "[Type9] PCIe Slot %d Register Failed! %r\n", SlotIndex, Status));
  }

  FreePool (SmbiosRecord);
  return Status;
}

EFI_STATUS
EFIAPI
SystemSlotEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                  Status;
  UINT8                       EnableMask;
  UINT32                      Index;
  DW_PCIE_CONTROLLER_CONFIGS  *PcieConfig;

  Status = gBS->LocateProtocol (&gEfiSmbiosProtocolGuid, NULL, (VOID **)&mSmbios);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  PcieConfig = (DW_PCIE_CONTROLLER_CONFIGS *)PcdGetPtr (PcdDwPcieControllerConfigTable);
  if ((PcieConfig == NULL) || (PcieConfig->Num == 0)) {
    DEBUG ((DEBUG_ERROR, "[Type9] PcdDwPcieControllerConfigTable is empty\n"));
    return EFI_NOT_FOUND;
  }

  //
  // Only report slots whose PCIe port is enabled (bit SlotIndex of
  // PcdPcieHostEnableMask). Disabled ports are skipped.
  //
  EnableMask = PcdGet8 (PcdPcieHostEnableMask);

  for (Index = 0; Index < PcieConfig->Num; Index++) {
    //
    // Only report Root-Complex (RC) controllers that are enabled;
    // Endpoint (EP) controllers are not host PCIe slots.
    //
    if (  (PcieConfig->Data[Index].ControllerMode != DW_PCIE_CONTROLLER_MODE_RC)
       || ((EnableMask & (1 << Index)) == 0))
    {
      continue;
    }

    Status = SmbiosAddType9Table (Index, PcieConfig->Data[Index].NumLanes);
    if (EFI_ERROR (Status)) {
      return Status;
    }
  }

  return EFI_SUCCESS;
}
