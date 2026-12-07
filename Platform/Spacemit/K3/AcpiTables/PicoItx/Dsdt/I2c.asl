/** @file
  I2C controllers and slave devices for the K3 Pico-ITX board (MUSE-Pico).

  Pico-ITX exposes I2C1/2 with an EEPROM on I2C2.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/I2cController.asl")
include ("../../Common/Dsdt/Fusb301.asl")

Scope (_SB)
{
    K3_I2C1 ()
    K3_I2C2 ()
    K3_I2C3 ()
}

// FUSB301 USB Type-C DRP port controller — I2C1 bus address 0x25,
// interrupt on pinctrl GPIO85 (falling edge, wakeup capable).
Scope (_SB.I2C1)
{
    K3_FUSB301 ("\\_SB.I2C1", "\\_SB.I2C1.FUS0.CON0.EP00", 0x25, 85, "sink")
    K3_FUSB301_ROLE_SWITCH (I2C1, "\\_SB.USBA.EP00")
}

Scope (_SB.I2C2)
{
    Device (EEP0)
    {
        Name (_HID, "PRP0001")
        Name (_CRS, ResourceTemplate ()
        {
            I2cSerialBusV2 (
                0x50, ControllerInitiated, K3_I2C_BUS_FREQUENCY,
                AddressingMode7Bit, "\\_SB.I2C2",
                0x00, ResourceConsumer,
                )
        })
        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package (2) { "compatible", "atmel,24c02" },
            }
        })
    }
}
