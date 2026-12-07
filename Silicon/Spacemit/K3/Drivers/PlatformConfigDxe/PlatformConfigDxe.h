/** @file

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __PLATFORM_CONFIG_DXE_H__
#define __PLATFORM_CONFIG_DXE_H__

#include <Base.h>
#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/PcdLib.h>
#include <Library/DebugLib.h>
#include <Library/DevicePathLib.h>
#include <Library/HiiLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Protocol/HiiConfigAccess.h>

#include "PlatformConfigNvData.h"

extern UINT8  PlatformConfigDxeHiiBin[];

#pragma pack (1)
typedef struct {
  VENDOR_DEVICE_PATH          VendorDevicePath;
  EFI_DEVICE_PATH_PROTOCOL    End;
} HII_VENDOR_DEVICE_PATH;
#pragma pack ()

/**
  This function allows the caller to request the current
  configuration for one or more named elements. The resulting
  string is in <ConfigAltResp> format.

  @param[in] This                 Points to the EFI_HII_CONFIG_ACCESS_PROTOCOL.
  @param[in] Request              A null-terminated Unicode string in
                                  <ConfigRequest> format.
  @param[out] Progress            On return, points to a character in the
                                  Request string.  When this interface is not
                                  implemented (EFI_UNSUPPORTED), it is set to
                                  Request so the caller always receives a
                                  valid pointer.
  @param[out] Results             A null-terminated Unicode string in
                                  <ConfigAltResp> format.  When this interface
                                  is not implemented (EFI_UNSUPPORTED), it is
                                  set to NULL.

  @retval EFI_UNSUPPORTED         Not implemented; the browser reads the
                                  efivarstore directly.  Progress is set to
                                  Request and Results to NULL before returning.
**/
EFI_STATUS
EFIAPI
PlatformConfigFormExtractConfig (
  IN  CONST EFI_HII_CONFIG_ACCESS_PROTOCOL  *This,
  IN  CONST EFI_STRING                      Request,
  OUT EFI_STRING                            *Progress,
  OUT EFI_STRING                            *Results
  );

/**
  This function applies changes in a driver's configuration.

  @param[in]  This                Points to the EFI_HII_CONFIG_ACCESS_PROTOCOL.
  @param[in]  Configuration       A null-terminated Unicode string in
                                  <ConfigString> format.
  @param[out] Progress            A pointer to a string filled in with the
                                  offset of the most recent '&'.  When this
                                  interface is not implemented
                                  (EFI_UNSUPPORTED), it is set to Configuration
                                  so the caller always receives a valid pointer.

  @retval EFI_UNSUPPORTED         Not implemented; the browser writes the
                                  efivarstore directly.  Progress is set to
                                  Configuration before returning.
**/
EFI_STATUS
EFIAPI
PlatformConfigFormRouteConfig (
  IN  CONST EFI_HII_CONFIG_ACCESS_PROTOCOL  *This,
  IN  CONST EFI_STRING                      Configuration,
  OUT EFI_STRING                            *Progress
  );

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
  );

#endif // __PLATFORM_CONFIG_DXE_H__
