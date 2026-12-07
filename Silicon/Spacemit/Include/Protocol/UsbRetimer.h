/** @file
  Board USB signal-path preparation, performed before EndOfDxe at
  TPL_APPLICATION. USB controllers consume Status; only Prepare may update it.
  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef SPACEMIT_USB_RETIMER_H_
#define SPACEMIT_USB_RETIMER_H_
#include <Uefi.h>

typedef struct _SPACEMIT_USB_RETIMER_PROTOCOL SPACEMIT_USB_RETIMER_PROTOCOL;

/**
  Prepare the USB SuperSpeed signal path before EndOfDxe.

  This boot-services-only operation must run at TPL_APPLICATION. Repeated calls
  recheck the hardware. USB controller initialization consumes Status after this
  operation returns; it must not call Prepare from its EndOfDxe notification.

  @param[in,out] This  Protocol instance; Status is updated with the result.

  @retval EFI_SUCCESS      The signal path is configured and verified.
  @retval EFI_UNSUPPORTED  The caller is not at TPL_APPLICATION.
  @retval EFI_NOT_FOUND    No supported retimer is available.
  @return                 Error returned by device discovery or configuration.
**/
typedef EFI_STATUS (EFIAPI *SPACEMIT_USB_RETIMER_PREPARE)(
  IN OUT SPACEMIT_USB_RETIMER_PROTOCOL *This
  );
struct _SPACEMIT_USB_RETIMER_PROTOCOL {
  SPACEMIT_USB_RETIMER_PREPARE    Prepare;
  /// EFI_NOT_READY until preparation; thereafter the most recent result.
  EFI_STATUS                      Status;
};

extern EFI_GUID  gSpacemitUsbRetimerProtocolGuid;
#endif
