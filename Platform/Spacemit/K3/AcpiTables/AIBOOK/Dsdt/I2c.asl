/** @file
  I2C controllers and slave devices for the K3 AI-Book (SpacemiT laptop) board.

  AI-Book exposes I2C1/2 with the board EEPROM on I2C2.  The Type-C ports are
  driven by the on-board EC, so there is no FUSB301 on this board.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/I2cController.asl")

Scope (_SB)
{
    K3_I2C1 ()
    K3_I2C2 ()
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
