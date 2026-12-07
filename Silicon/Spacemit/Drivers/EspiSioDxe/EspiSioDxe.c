/** @file
 *  SpacemiT eSPI Super-I/O bridge DXE driver.
 *
 *  Installs EFI_SIO_PROTOCOL and a PNP0303 ACPI device path on a new
 *  handle so that the upstream Ps2KeyboardDxe driver binding can locate
 *  and attach to the KBC exposed through the eSPI I/O window.
 *
 *  The SIO protocol methods are stubs: Ps2KeyboardDxe only uses the
 *  protocol as a binding token and never calls RegisterAccess or
 *  GetResources.  Port addresses (0x60/0x64) are hardcoded in
 *  Ps2KeyboardDxe itself.
 *
 *  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 **/

#include <Uefi.h>
#include <Guid/ConsoleInDevice.h>
#include <IndustryStandard/Acpi.h>
#include <Library/DebugLib.h>
#include <Library/DevicePathLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/DevicePath.h>
#include <Protocol/SuperIo.h>

//
// Minimal ACPI device path for a standard PS/2 keyboard controller
// (PNP0303, UID 0).  Ps2KeyboardDxe::Supported() walks the device
// path on the controller handle and checks for exactly this node.
//
#pragma pack (1)
typedef struct {
  ACPI_HID_DEVICE_PATH        Kbc;
  EFI_DEVICE_PATH_PROTOCOL    End;
} KBC_DEVICE_PATH;
#pragma pack()

STATIC KBC_DEVICE_PATH  mKbcDevicePath = {
  {
    {
      ACPI_DEVICE_PATH,
      ACPI_DP,
      { sizeof (ACPI_HID_DEVICE_PATH),     0 }
    },
    EISA_PNP_ID (0x303), // PNP0303 standard 8042 PS/2 KBC
    0                    // UID 0
  },
  {
    END_DEVICE_PATH_TYPE,
    END_ENTIRE_DEVICE_PATH_SUBTYPE,
    { sizeof (EFI_DEVICE_PATH_PROTOCOL), 0 }
  }
};

STATIC
EFI_STATUS
EFIAPI
SioRegisterAccess (
  IN CONST EFI_SIO_PROTOCOL  *This,
  IN       BOOLEAN           Write,
  IN       BOOLEAN           ExitCfgMode,
  IN       UINT8             Register,
  IN OUT   UINT8             *Value
  )
{
  return EFI_UNSUPPORTED;
}

STATIC
EFI_STATUS
EFIAPI
SioGetResources (
  IN  CONST EFI_SIO_PROTOCOL          *This,
  OUT       ACPI_RESOURCE_HEADER_PTR  *Resources
  )
{
  return EFI_UNSUPPORTED;
}

STATIC
EFI_STATUS
EFIAPI
SioSetResources (
  IN CONST EFI_SIO_PROTOCOL          *This,
  IN       ACPI_RESOURCE_HEADER_PTR  Resources
  )
{
  return EFI_UNSUPPORTED;
}

STATIC
EFI_STATUS
EFIAPI
SioPossibleResources (
  IN  CONST EFI_SIO_PROTOCOL          *This,
  OUT       ACPI_RESOURCE_HEADER_PTR  *ResourceList
  )
{
  return EFI_UNSUPPORTED;
}

STATIC
EFI_STATUS
EFIAPI
SioModify (
  IN CONST EFI_SIO_PROTOCOL         *This,
  IN CONST EFI_SIO_REGISTER_MODIFY  *Command,
  IN       UINTN                    Count
  )
{
  return EFI_UNSUPPORTED;
}

STATIC EFI_SIO_PROTOCOL  mSioProtocol = {
  SioRegisterAccess,
  SioGetResources,
  SioSetResources,
  SioPossibleResources,
  SioModify
};

EFI_STATUS
EFIAPI
EspiSioDxeEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;
  EFI_HANDLE  Handle;

  if (!PcdGetBool (PcdEspiKbcEnable)) {
    DEBUG ((DEBUG_INFO, "%a: eSPI KBC disabled for this SKU\n", __func__));
    return EFI_UNSUPPORTED;
  }

  Handle = NULL;
  Status = gBS->InstallMultipleProtocolInterfaces (
                  &Handle,
                  &gEfiSioProtocolGuid,
                  &mSioProtocol,
                  &gEfiDevicePathProtocolGuid,
                  &mKbcDevicePath,
                  &gEfiConsoleInDeviceGuid,
                  NULL,
                  NULL
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: InstallMultipleProtocolInterfaces failed: %r\n",
      __func__,
      Status
      ));
  }

  return Status;
}
