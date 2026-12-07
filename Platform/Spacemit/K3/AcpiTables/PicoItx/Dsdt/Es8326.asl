/** @file
  ES8326 audio codec on the Pico I2C3 bus.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB.I2C3)
{
    Device (ES83)
    {
        Name (_HID, "ESSX8326")
        Name (_CRS, ResourceTemplate ()
        {
            I2cSerialBusV2 (
                0x19, ControllerInitiated, K3_I2C_BUS_FREQUENCY,
                AddressingMode7Bit, "\\_SB.I2C3",
                0x00, ResourceConsumer,
                )
            // DTS interrupts = <3 31 IRQ_TYPE_EDGE_RISING>:
            // GPIO bank 3, pin 31 maps to global GPIO 127.
            GpioInt (Edge, ActiveHigh, Exclusive, PullDefault, 0,
                     "\\_SB.GPIO") { 127 }
        })
        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package (2) { "everest,mic1-src", 0x44 },
                Package (2) { "everest,mic2-src", 0x66 },
                Package (2) { "everest,jack-detect-inverted", One },
            }
        })
    }
}
