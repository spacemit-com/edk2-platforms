/** @file
  FUSB301 USB Type-C Port Controller - Register Definitions

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef __FUSB301_DXE_H__
#define __FUSB301_DXE_H__

#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/PcdLib.h>
#include <Library/TimerLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Pi/PiI2c.h>
#include <Protocol/I2cIo.h>
#include <Protocol/DriverBinding.h>
#include <Protocol/TypeCOrientation.h>

//
// Driver-private context, allocated per bound I2C device handle.
//
#define FUSB301_SIGNATURE             SIGNATURE_32 ('F', 'U', 'S', 'B')

typedef struct {
  UINT32                                Signature;
  EFI_HANDLE                            ControllerHandle;
  EFI_I2C_IO_PROTOCOL                   *I2cIo;
  SPACEMIT_TYPEC_ORIENTATION_PROTOCOL   TypeCProtocol;
} FUSB301_CONTEXT;

#define FUSB301_CONTEXT_FROM_PROTOCOL(a) \
  CR (a, FUSB301_CONTEXT, TypeCProtocol, FUSB301_SIGNATURE)

//
// Register Map
//
#define FUSB301_REG_DEVICEID          0x01
#define FUSB301_REG_MODES             0x02
#define FUSB301_REG_CONTROL           0x03
#define FUSB301_REG_MANUAL            0x04
#define FUSB301_REG_RESET             0x05
#define FUSB301_REG_MASK              0x10
#define FUSB301_REG_STATUS            0x11
#define FUSB301_REG_TYPE              0x12
#define FUSB301_REG_INTERRUPT         0x13

//
// MODES register (0x02)
//
#define FUSB301_MODES_DRP_ACC         BIT5
#define FUSB301_MODES_DRP             BIT4
#define FUSB301_MODES_SNK_ACC         BIT3
#define FUSB301_MODES_SNK             BIT2
#define FUSB301_MODES_SRC_ACC         BIT1
#define FUSB301_MODES_SRC             BIT0

//
// CONTROL register (0x03)
//
#define FUSB301_CONTROL_TGL_SHIFT     4
#define FUSB301_CONTROL_TGL_35MS      (0 << FUSB301_CONTROL_TGL_SHIFT)
#define FUSB301_CONTROL_HOST_CUR_SHIFT 1
#define FUSB301_CONTROL_HOST_1500MA   (2 << FUSB301_CONTROL_HOST_CUR_SHIFT)
#define FUSB301_CONTROL_INT_MASK      BIT0

//
// MANUAL register (0x04)
//
#define FUSB301_MANUAL_ERR_RECOVERY   BIT0
#define FUSB301_MANUAL_DISABLED       BIT1

//
// RESET register (0x05)
//
#define FUSB301_RESET_SW_RES          BIT0

//
// STATUS register (0x11)
//
#define FUSB301_STATUS_ORIENT_SHIFT   4
#define FUSB301_STATUS_ORIENT_MASK    (0x3 << FUSB301_STATUS_ORIENT_SHIFT)
#define FUSB301_STATUS_ORIENT_NO_CONN 0
#define FUSB301_STATUS_ORIENT_CC1     1  // Normal orientation
#define FUSB301_STATUS_ORIENT_CC2     2  // Flipped orientation
#define FUSB301_STATUS_ORIENT_FAULT   3
#define FUSB301_STATUS_VBUS_OK        BIT3
#define FUSB301_STATUS_ATTACH         BIT0

//
// TYPE register (0x12)
//
#define FUSB301_TYPE_SNK              BIT4
#define FUSB301_TYPE_SRC              BIT3

//
// Mux control modes (PCD configuration)
//
#define FUSB301_MUX_MODE_HARDWARE     0  // SS_SW pin directly connected to SoC mux
#define FUSB301_MUX_MODE_GPIO         1  // Software controls mux via GPIO
#define FUSB301_MUX_MODE_REGISTER     2  // Software writes SoC internal mux register

//
// Timeout values
//
#define FUSB301_RESET_DELAY_US        25000   // 25ms after SW reset

//
// Device ID (0x01) revision values, matching the Linux fusb301 driver.
// The full register byte is compared against this allow-list.
//
#define FUSB301_REV10                 0x10
#define FUSB301_REV11                 0x11
#define FUSB301_REV12                 0x12

#endif // __FUSB301_DXE_H__
