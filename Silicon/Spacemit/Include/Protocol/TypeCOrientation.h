/** @file
  SpacemiT USB Type-C Orientation Protocol.

  A controller-agnostic interface for querying the CC (cable) orientation of
  a USB Type-C port. It is published by whichever Type-C port-controller
  driver is present (e.g. FUSB301), so consumers such as the USB host driver
  can route the SuperSpeed lanes for the detected plug direction without
  depending on a specific controller model.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef __SPACEMIT_TYPEC_ORIENTATION_PROTOCOL_H__
#define __SPACEMIT_TYPEC_ORIENTATION_PROTOCOL_H__

#define SPACEMIT_TYPEC_ORIENTATION_PROTOCOL_GUID \
  { 0x2d9f21a4, 0x6b3c, 0x4e58, { 0x9a, 0x1d, 0x7c, 0x4b, 0x2e, 0x88, 0x30, 0x11 } }

typedef struct _SPACEMIT_TYPEC_ORIENTATION_PROTOCOL SPACEMIT_TYPEC_ORIENTATION_PROTOCOL;

///
/// CC orientation of the Type-C port.
///
typedef enum {
  TypeCOrientationNone = 0,   ///< No cable attached (or fault)
  TypeCOrientationNormal,     ///< CC1 - normal plug orientation
  TypeCOrientationReverse     ///< CC2 - flipped plug orientation
} TYPEC_ORIENTATION;

/**
  Read the current CC orientation of the Type-C port.

  This performs a live query of the port controller, so the value reflects
  the plug state at call time (attach/detach are picked up on the next call).

  @param[in]  This         Pointer to the protocol instance.
  @param[out] Orientation  Receives the detected orientation.

  @retval EFI_SUCCESS            Orientation was read successfully.
  @retval EFI_INVALID_PARAMETER  Orientation is NULL.
  @retval EFI_DEVICE_ERROR       The port controller access failed.
**/
typedef
EFI_STATUS
(EFIAPI *SPACEMIT_TYPEC_GET_ORIENTATION)(
  IN  SPACEMIT_TYPEC_ORIENTATION_PROTOCOL  *This,
  OUT TYPEC_ORIENTATION                    *Orientation
  );

struct _SPACEMIT_TYPEC_ORIENTATION_PROTOCOL {
  SPACEMIT_TYPEC_GET_ORIENTATION    GetOrientation;
};

extern EFI_GUID  gSpacemitTypeCOrientationProtocolGuid;

#endif // __SPACEMIT_TYPEC_ORIENTATION_PROTOCOL_H__
