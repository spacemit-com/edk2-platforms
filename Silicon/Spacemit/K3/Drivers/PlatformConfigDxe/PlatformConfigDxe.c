/** @file

  Platform configuration menu driver.

  Installs the "Platform Configuration" HII formset shown on the UEFI Front
  Page.  The ACPI / Device Tree preference it edits is stored in the
  AcpiConfigNvData variable, which AcpiConfigDxe consumes at boot to decide
  which hardware-description protocol to install.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include "PlatformConfigDxe.h"

STATIC EFI_HANDLE      mDriverHandle = NULL;
STATIC EFI_HII_HANDLE  mHiiHandle    = NULL;

STATIC CONST HII_VENDOR_DEVICE_PATH  mPlatformConfigHiiVendorDevicePath = {
  {
    {
      HARDWARE_DEVICE_PATH,
      HW_VENDOR_DP,
      {
        (UINT8)(sizeof (VENDOR_DEVICE_PATH)),
        (UINT8)((sizeof (VENDOR_DEVICE_PATH)) >> 8)
      }
    },
    // Vendor device path GUID uses this driver's own GUID (EFI_CALLER_ID_GUID,
    // a compile-time constant from AutoGen.h); it does not need to match the
    // formset GUID.
    EFI_CALLER_ID_GUID
  },
  {
    END_DEVICE_PATH_TYPE,
    END_ENTIRE_DEVICE_PATH_SUBTYPE,
    {
      (UINT8)(END_DEVICE_PATH_LENGTH),
      (UINT8)((END_DEVICE_PATH_LENGTH) >> 8)
    }
  }
};

STATIC CONST EFI_HII_CONFIG_ACCESS_PROTOCOL  mPlatformConfigConfigAccess = {
  PlatformConfigFormExtractConfig,
  PlatformConfigFormRouteConfig,
  PlatformConfigFormCallback
};

/**
  This function allows the caller to request the current
  configuration for one or more named elements.

  @param[in] This                 Points to the EFI_HII_CONFIG_ACCESS_PROTOCOL.
  @param[in] Request              A null-terminated Unicode string in
                                  <ConfigRequest> format.
  @param[out] Progress            On return, points to a character in the
                                  Request string.  Set to Request when returning
                                  EFI_UNSUPPORTED.
  @param[out] Results             A null-terminated Unicode string in
                                  <ConfigAltResp> format.  Set to NULL when
                                  returning EFI_UNSUPPORTED.

  @retval EFI_UNSUPPORTED         Not implemented; the browser reads the
                                  efivarstore directly.
**/
EFI_STATUS
EFIAPI
PlatformConfigFormExtractConfig (
  IN  CONST EFI_HII_CONFIG_ACCESS_PROTOCOL  *This,
  IN  CONST EFI_STRING                      Request,
  OUT EFI_STRING                            *Progress,
  OUT EFI_STRING                            *Results
  )
{
  if ((This == NULL) || (Progress == NULL) || (Results == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  //
  // This driver exposes no configuration through the config access protocol:
  // the browser reads the efivarstore directly.  Still honor the UEFI spec by
  // writing the out parameters before returning, so the caller never observes
  // uninitialized pointers.
  //
  *Progress = (EFI_STRING)Request;
  *Results  = NULL;

  return EFI_UNSUPPORTED;
}

/**
  This function applies changes in a driver's configuration.

  @param[in]  This                Points to the EFI_HII_CONFIG_ACCESS_PROTOCOL.
  @param[in]  Configuration       A null-terminated Unicode string in
                                  <ConfigString> format.
  @param[out] Progress            A pointer to a string filled in with the
                                  offset of the most recent '&'.  Set to
                                  Configuration when returning EFI_UNSUPPORTED.

  @retval EFI_UNSUPPORTED         Not implemented; the browser writes the
                                  efivarstore directly.
**/
EFI_STATUS
EFIAPI
PlatformConfigFormRouteConfig (
  IN  CONST EFI_HII_CONFIG_ACCESS_PROTOCOL  *This,
  IN  CONST EFI_STRING                      Configuration,
  OUT EFI_STRING                            *Progress
  )
{
  if ((This == NULL) || (Configuration == NULL) || (Progress == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  //
  // This driver applies no configuration through the config access protocol:
  // the browser writes the efivarstore directly.  Still honor the UEFI spec by
  // pointing Progress at the (unprocessed) Configuration before returning, so
  // the caller never observes an uninitialized pointer.
  //
  *Progress = (EFI_STRING)Configuration;

  return EFI_UNSUPPORTED;
}

/**
  This function is called to provide results data to the driver.

  @param[in]  This                Points to the EFI_HII_CONFIG_ACCESS_PROTOCOL.
  @param[in]  Action              Specifies the type of action taken by the browser.
  @param[in]  QuestionId          A unique value which is sent to the original
                                  exporting driver so that it can identify the type
                                  of data to expect.
  @param[in]  Type                The type of value for the question.
  @param[in]  Value               A pointer to the data being sent to the original
                                  exporting driver.
  @param[out] ActionRequest       On return, points to the action requested by the
                                  callback function.

  @retval EFI_SUCCESS             The callback successfully handled the action.
  @retval EFI_UNSUPPORTED         The specified Action is not supported.
**/
EFI_STATUS
EFIAPI
PlatformConfigFormCallback (
  IN  CONST EFI_HII_CONFIG_ACCESS_PROTOCOL  *This,
  IN  EFI_BROWSER_ACTION                    Action,
  IN  EFI_QUESTION_ID                       QuestionId,
  IN  UINT8                                 Type,
  IN  EFI_IFR_TYPE_VALUE                    *Value,
  OUT EFI_BROWSER_ACTION_REQUEST            *ActionRequest
  )
{
  if ((This == NULL) || (Value == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  if ((Action == EFI_BROWSER_ACTION_SUBMITTED) &&
      (QuestionId == KEY_VALUE_ACPIPREF))
  {
    //
    // The AcpiPref value is persisted through the efivarstore.  The reset
    // requested by the question's RESET_REQUIRED flags re-runs AcpiConfigDxe,
    // which then installs the matching gEdkiiPlatformHasAcpiGuid or
    // gEdkiiPlatformHasDeviceTreeGuid protocol.  Nothing else to do here.
    //
    return EFI_SUCCESS;
  }

  return EFI_UNSUPPORTED;
}

/**
  Installs the HII formset for platform configuration.

  @retval EFI_SUCCESS       The operation completed successfully.
  @retval Others            The operation failed.

**/
STATIC
EFI_STATUS
InstallPlatformConfigForm (
  VOID
  )
{
  EFI_STATUS  Status;

  Status = gBS->InstallMultipleProtocolInterfaces (
                  &mDriverHandle,
                  &gEfiDevicePathProtocolGuid,
                  &mPlatformConfigHiiVendorDevicePath,
                  &gEfiHiiConfigAccessProtocolGuid,
                  &mPlatformConfigConfigAccess,
                  NULL
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  mHiiHandle = HiiAddPackages (
                 &gSpacemitPlatformConfigFormsetGuid,
                 mDriverHandle,
                 STRING_ARRAY_NAME,
                 PlatformConfigDxeHiiBin,
                 NULL
                 );
  if (mHiiHandle == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  return EFI_SUCCESS;
}

/**
  Uninstalls the HII formset for platform configuration.

**/
STATIC
VOID
UninstallPlatformConfigFormset (
  VOID
  )
{
  if (mHiiHandle) {
    HiiRemovePackages (mHiiHandle);
    mHiiHandle = NULL;
  }

  if (mDriverHandle) {
    gBS->UninstallMultipleProtocolInterfaces (
           mDriverHandle,
           &gEfiDevicePathProtocolGuid,
           &mPlatformConfigHiiVendorDevicePath,
           &gEfiHiiConfigAccessProtocolGuid,
           &mPlatformConfigConfigAccess,
           NULL
           );
    mDriverHandle = NULL;
  }

  return;
}

/**
  The entry point for the platform configuration driver.

  @param[in] ImageHandle    The image handle of the driver.
  @param[in] SystemTable    The system table.

  @retval EFI_SUCCESS       The operation completed successfully.
  @retval Others            The operation failed.

**/
EFI_STATUS
EFIAPI
PlatformConfigDxeEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  return InstallPlatformConfigForm ();
}

/**
  Unload function for this image.

  @param[in]  ImageHandle   Handle for the image of this driver.

  @retval EFI_SUCCESS       Driver unloaded successfully.
  @retval other             Driver can not unloaded.

**/
EFI_STATUS
EFIAPI
PlatformConfigDxeUnloadImage (
  IN EFI_HANDLE  ImageHandle
  )
{
  UninstallPlatformConfigFormset ();

  return EFI_SUCCESS;
}
