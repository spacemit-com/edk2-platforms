/** @file
  I2C6 and TLV EEPROM resources for K3 EVB.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB)
{
    Device (IC06)
    {
        Name (_HID, "SPMT0002")
        Name (_UID, 6)
        Name (_DEP, Package () { \_SB.IC00 })
        Name (_CRS, ResourceTemplate ()
        {
            QWordMemory (
                ResourceProducer, PosDecode, MinFixed, MaxFixed,
                NonCacheable, ReadWrite,
                0x0, 0xD4018800, 0xD4018837, 0x0, 0x38
            )
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 70 }
        })
        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package (2) { "clock-frequency", 100000 },
                Package (2) { "spacemit,func-clock-frequency", 31507692 }
            }
        })
        Method (_PR0, 0, Serialized)
        {
            Return (\_SB.CCU0.CKPR ("IC06"))
        }

        Device (EEP0)
        {
            Name (_HID, "PRP0001")
            Name (_CRS, ResourceTemplate ()
            {
                I2cSerialBusV2 (
                    0x50, ControllerInitiated, 100000,
                    AddressingMode7Bit, "\\_SB.IC06",
                    0x00, ResourceConsumer,
                )
            })
            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package () { Package (2) { "compatible", "atmel,24c02" } }
            })
        }
    }
}
