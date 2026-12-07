/** @file
  8042-compatible PS/2 keyboard controller provided by the EC over eSPI.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

//
// Keep KBC0 independent of the reservation-only eSPI namespace.  Firmware
// exposes standard PNP resources, so the OS can bind its generic i8042/atkbd
// stack without a vendor eSPI bus or keyboard driver.
//
Scope (\_SB)
{
  Device (KBC0) {
    Name (_HID, EISAID ("PNP0303"))   // Standard 101/102-Key Keyboard
    Name (_UID, 0)

    Name (_CRS, ResourceTemplate () {
      IO (Decode16, 0x0060, 0x0060, 0x01, 0x01)
      IO (Decode16, 0x0064, 0x0064, 0x01, 0x01)
      Interrupt (ResourceConsumer, Level, ActiveHigh, Shared) { 152 }
    })
  }
}
