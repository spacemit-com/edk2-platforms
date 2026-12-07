/** @file
  eSPI host controller bridge (parent scope for the Embedded Controller).

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB)
{
  Device (ESPI) {
    Name (_HID, "SPMT001B")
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
        0xCAC8C000,
        0xCAC8CFFF,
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
        0x86000000,
        0x87FFFFFF,
        0x00000000000,
        0x2000000
      )
      Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 153 }
    })

    Method (_PR0, 0, Serialized) {
        Return (\_SB.CCU0.CKPR("ESPI"))
    }

    Name (_DSD, Package () {
      ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
      Package () {
        Package (2) { "pr-mem-base-shm", 0x84000000 },
        Package (2) { "pr-mem-size-shm", 0x00000400 },
        Package (2) { "pr-mem-base-io", 0x86000000 },
        Package (2) { "pr-mem-size-io", 0x02000000 },
        Package (2) { "operating-frequency", 20 },
        Package (2) { "watchdog-timeout", 0xFFFF },
        Package (2) { "io-mode", "single" },
        Package (2) { "alert-mode", "io1" },
        Package (2) { "alert-type", "open-drain" },
        Package (2) { "crc-enable", 1 },
        Package (2) { "auto-gating-enable", 1 },
        Package (2) { "peripheral-channel-enable", 1 },
        Package (2) { "vwire-channel-enable", 1 },
        Package (2) { "oob-channel-enable", 1 },
        Package (2) { "flash-channel-enable", 1 },
        // PCI0 owns the standard 0x60-0x66 logic-PIO translation and GED0
        // owns SCI IRQ 152.  A vendor lifecycle driver must not duplicate them.
        Package (2) { "spacemit,native-acpi-io", 1 }
      }
    })
  }
}
