/** @file
  Differentiated System Description Table Fields (DSDT)

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB)
{
  Device (QSPI) {
    Name (_HID, "SPMT0015")
    Name (_UID, 0)

    Name (_DEP, Package () { \_SB.IC00 })

    Name (_CRS, ResourceTemplate () {
      QWordMemory (
        ResourceConsumer,
        PosDecode,
        MinFixed,
        MaxFixed,
        NonCacheable,
        ReadWrite,
        0x0,
        0xD420C000,
        0xD420CFFF,
        0x00000000000,
        0x1000
      )
      QWordMemory (
        ResourceConsumer,
        PosDecode,
        MinFixed,
        MaxFixed,
        NonCacheable,
        ReadWrite,
        0x0,
        0xB8000000,
        0xB8BFFFFF,
        0x00000000000,
        0xC00000
      )
      Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 117 }
    })

    Name (_DSD, Package () {
      ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
      Package () {
      }
    })

    Method (_PR0, 0, Serialized)
    {
        Return (\_SB.CCU0.CKPR ("QSPI"))
    }

    Device (NOR0) {
      Name (_HID, "PRP0001")
      Name (_UID, "QSPI-NOR0")

      Name (_CRS, ResourceTemplate () {
        SPISerialBusV2 (
          0,
          PolarityLow,
          FourWireMode,
          8,
          ControllerInitiated,
          30625000,
          ClockPolarityLow,
          ClockPhaseFirst,
          "\\_SB.QSPI",
          0,
          ResourceConsumer
        )
      })

      Name (_DSD, Package () {
        ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
        Package () {
          Package (2) { "compatible", "jedec,spi-nor" },
          Package (2) { "m25p,fast-read", 1 },
          Package (2) { "broken-flash-reset", 1 }
        }
      })
    }
  }
}
