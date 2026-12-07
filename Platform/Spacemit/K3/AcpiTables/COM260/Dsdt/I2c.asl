/** @file
  I2C controllers and slave devices for the COM260 K3 board.

  COM260 exposes I2C0/1/2/6 with an EEPROM on I2C2 and a CTF2301
  temperature sensor on I2C6.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/I2cController.asl")
include ("../../Common/Dsdt/Fusb301.asl")

Scope (_SB)
{
    K3_I2C0 ()
    K3_I2C1 ()
    K3_I2C2 ()
    K3_I2C6 ()
}

// FUSB301 Type-C controller on I2C0@0x25, irq GPIO58
Scope (_SB.I2C0)
{
    K3_FUSB301 ("\\_SB.I2C0", "\\_SB.I2C0.FUS0.CON0.EP00", 0x25, 58, "sink")
    K3_FUSB301_ROLE_SWITCH (I2C0, "\\_SB.USBA.EP00")
    K3_FUSB301_MUX (I2C0, "\\_SB.TCOR.EP00")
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

Scope (_SB.I2C6)
{
    Device (CTF0)
    {
        Name (_HID, "PRP0001")
        Name (_CRS, ResourceTemplate ()
        {
            I2cSerialBusV2 (
                0x4C, ControllerInitiated, K3_I2C_BUS_FREQUENCY,
                AddressingMode7Bit, "\\_SB.I2C6",
                0x00, ResourceConsumer,
                )
        })
        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package (2) { "compatible", "sensylink,ctf2301" },
            }
        })
    }
}
