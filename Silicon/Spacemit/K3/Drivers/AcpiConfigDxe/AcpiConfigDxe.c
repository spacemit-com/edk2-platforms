/** @file

  Runtime ACPI / Device Tree selection driver.

  Reads the persisted AcpiPref preference and installs gEdkiiPlatformHasAcpiGuid
  or gEdkiiPlatformHasDeviceTreeGuid to gate dispatch of the ACPI and Device
  Tree producers for this boot.  The preference is edited through the
  PlatformConfigDxe menu.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include "AcpiConfigDxe.h"

STATIC EFI_EVENT  mNotifyEvent = NULL;
STATIC EFI_HANDLE mMarkerProtocolHandle = NULL;
STATIC EFI_GUID   *mMarkerProtocolGuid = NULL;

/**
  Initialize ACPI configurations when variable services are installed.

  Reads (or creates) the AcpiConfigNvData variable, then installs the protocol
  that gates dispatch of the ACPI and Device Tree producers for this boot.

  @param[in]  Event         Event whose notification function is being invoked.
  @param[in]  Context       Pointer to the notification function's context.

**/
STATIC
VOID
EFIAPI
InitializeAcpiConfigVariables (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  EFI_STATUS           Status;
  UINTN                ConfigSize;
  ACPI_CONFIG_NV_DATA  Config;
  VOID                 *Protocol;

  ConfigSize = sizeof (ACPI_CONFIG_NV_DATA);

  ZeroMem (&Config, ConfigSize);

  Status = gBS->LocateProtocol (&gEfiVariableWriteArchProtocolGuid, NULL, (VOID **)&Protocol);
  if (EFI_ERROR (Status)) {
    return;
  }

  gBS->CloseEvent (Event);
  mNotifyEvent = NULL;

  Status = gRT->GetVariable (
                  ACPI_CONFIG_NV_DATA_VARIABLE_NAME,
                  &gSpacemitProductVariableGuid,
                  NULL,
                  &ConfigSize,
                  &Config
                  );
  if (EFI_ERROR (Status) || (ConfigSize != sizeof (ACPI_CONFIG_NV_DATA))) {
    //
    // Build default values.
    //
    Config.AcpiPref = ACPI_CONFIG_ACPI_PREF_DEFAULT;

    Status = gRT->SetVariable (
                    ACPI_CONFIG_NV_DATA_VARIABLE_NAME,
                    &gSpacemitProductVariableGuid,
                    ACPI_CONFIG_NV_DATA_VARIABLE_ATTRIBUTE,
                    sizeof (ACPI_CONFIG_NV_DATA),
                    &Config
                    );
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "%a() SetVariable %s %r.\n", __func__, ACPI_CONFIG_NV_DATA_VARIABLE_NAME, Status));
    }
  }

  if (Config.AcpiPref == ACPI_PREF_ACPI) {
    mMarkerProtocolGuid = &gEdkiiPlatformHasAcpiGuid;
  } else {
    mMarkerProtocolGuid = &gEdkiiPlatformHasDeviceTreeGuid;
  }

  Status = gBS->InstallProtocolInterface (
                  &mMarkerProtocolHandle,
                  mMarkerProtocolGuid,
                  EFI_NATIVE_INTERFACE,
                  NULL
                  );

  if (EFI_ERROR (Status)) {
    //
    // Neither ACPI nor DT marker could be installed: the producers stay
    // depex-gated and this boot has no usable hardware description.  Fail
    // loudly instead of booting into an undefined state.
    //
    ASSERT_EFI_ERROR (Status);
  }

  return;
}

/**
  Unregister the variable write-arch protocol notify event.

  Closes the notify event registered for gEfiVariableWriteArchProtocolGuid,
  which also unregisters the protocol notification.  Called when this driver
  image is unloaded before the protocol became available, so the notify
  callback does not fire into freed image memory.
**/
STATIC
VOID
UninstallVariableWriteArchNotify (
  VOID
  )
{
  if (mNotifyEvent != NULL) {
    gBS->CloseEvent (mNotifyEvent);
    mNotifyEvent = NULL;
  }
}

/**
  The entry point for ACPI configuration driver.

  @param[in] ImageHandle    The image handle of the driver.
  @param[in] SystemTable    The system table.

  @retval EFI_SUCCESS       The operation completed successfully.
  @retval Others            The operation completed failed.

**/
EFI_STATUS
EFIAPI
AcpiConfigDxeEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;
  VOID        *Registration;

  Status = gBS->CreateEvent (
                  EVT_NOTIFY_SIGNAL,
                  TPL_CALLBACK,
                  InitializeAcpiConfigVariables,
                  NULL,
                  &mNotifyEvent
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = gBS->RegisterProtocolNotify (
                  &gEfiVariableWriteArchProtocolGuid,
                  mNotifyEvent,
                  &Registration
                  );
  if (EFI_ERROR (Status)) {
    gBS->CloseEvent (mNotifyEvent);
    mNotifyEvent = NULL;
    return Status;
  }

  return EFI_SUCCESS;
}

/**
  Unload function for this image.

  @param[in]  ImageHandle   Handle for the image of this driver.

  @retval EFI_SUCCESS       Driver unloaded successfully.
  @retval other             Driver can not unloaded.

**/
EFI_STATUS
EFIAPI
AcpiConfigDxeUnloadImage (
  IN EFI_HANDLE  ImageHandle
  )
{
  UninstallVariableWriteArchNotify ();

  if (mMarkerProtocolHandle != NULL) {
    gBS->UninstallProtocolInterface (mMarkerProtocolHandle, mMarkerProtocolGuid, NULL);
    mMarkerProtocolHandle = NULL;
    mMarkerProtocolGuid   = NULL;
  }

  return EFI_SUCCESS;
}
