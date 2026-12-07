/** @file
  SpacemiT K3 DPU1 and DisplayPort devices

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB)
{
  // Both display islands are enabled by DXE. Manage their lifetime together
  // until ACPI exposes independent DPU0 consumers. Either island left on
  // prevents SoC D2 entry and the EC Power-button wake sequence.
  // Order zero puts power before clocks on resume and after clocks on suspend.
  PowerResource (DPWR, 0, 0) {
    OperationRegion (L0RG, SystemMemory, 0xD4282B80, 4)
    Field (L0RG, DWordAcc, NoLock, Preserve) { L0PW, 32 }
    OperationRegion (L1RG, SystemMemory, 0xD4282BF4, 4)
    Field (L1RG, DWordAcc, NoLock, Preserve) { L1PW, 32 }
    OperationRegion (STRG, SystemMemory, 0xD42828F0, 4)
    Field (STRG, DWordAcc, NoLock, Preserve) { PWST, 32 }

    Method (_STA, 0, Serialized) {
      If (LEqual (And (PWST, 0x9000), 0x9000)) { Return (One) }
      Return (Zero)
    }

    Method (_ON, 0, Serialized) {
      Or (L0PW, 0x11, L0PW)
      Or (L1PW, 0x11, L1PW)
      Stall (100)
      Stall (100)
      Stall (100)
      Stall (10)
      Store (10000, Local0)
      While (Local0) {
        // Break rather than Return (): these methods must not return a value.
        If (LEqual (And (PWST, 0x9000), 0x9000)) { Break }
        Stall (4)
        Decrement (Local0)
      }
      If (LEqual (Local0, Zero)) { Store ("K3 display power-on timeout", Debug) }
    }

    Method (_OFF, 0, Serialized) {
      And (L1PW, 0xFFFFFFEE, L1PW)
      And (L0PW, 0xFFFFFFEE, L0PW)
      Stall (100)
      Stall (100)
      Stall (90)
      Store (10000, Local0)
      While (Local0) {
        // Break rather than Return (): these methods must not return a value.
        If (LEqual (And (PWST, 0x9000), Zero)) { Break }
        Stall (4)
        Decrement (Local0)
      }
      If (LEqual (Local0, Zero)) { Store ("K3 display power-off timeout", Debug) }
    }
  }

  // DPU1 display master: spacemit,saturn-edp
  Device (DRM1) {
    Name (_HID, "SPMT0013")
    Name (_UID, 0)
    Name (_CCA, 0)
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
        0xC0440000,
        0xC0493FFF,
        0x0,
        0x54000
        )
    })

    Name (_DSD, Package () {
      ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
      Package () {
        Package (2) { "hw_ver", 2 },
        Package (2) { "hw-type", 7 },
        Package (2) { "dpu-id", 1 },
        Package (2) { "has-dp-connector", 1 }
      }
    })

    Method (_STA, 0, NotSerialized) {
      Return (0x0F)
    }
  }

  // DPU1 CRTC used by the COM260 DP1 path.
  Device (DPU1) {
    Name (_HID, "SPMT0005")
    Name (_UID, 0)
    Name (_CCA, 0)
    Name (_DEP, Package () { \_SB.IC00 })

    Name (_CRS, ResourceTemplate () {
      Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 139, 138 }
    })

    Method (_PR0, 0, Serialized) {
        Return (\_SB.CCU0.CKPR("DPU1"))
    }

    Name (_DSD, Package () {
      ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
      Package () {
        Package (2) {
          "interrupt-names",
          Package () { "ONLINE_IRQ", "OFFLINE_IRQ" }
        },
        Package (2) { "pipeline-id", 1 },
        Package (2) { "dpu-id", 1 },
        Package (2) { "is_edp", 1 },
        Package (2) { "ip", "spacemit-saturn" },
        Package (2) { "spacemit-dpu-min-mclk", 40960000 }
      }
    })

    Method (_STA, 0, NotSerialized) {
      Return (0x0F)
    }
  }

  // External DisplayPort controller connected to DPU1.
  Device (DP01) {
    Name (_HID, "SPMT0012")
    Name (_UID, 0)
    Name (_CCA, 0)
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
        0xCAC88000,
        0xCAC8BFFF,
        0x0,
        0x4000
        )
      Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 140 }
    })

    Method (_PR0, 0, Serialized) {
        Return (\_SB.CCU0.CKPR("DP01"))
    }

    Name (_DSD, Package () {
      ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
      Package () {
        Package (2) { "dp-id", 1 },
        Package (2) { "dpu-id", 1 }
      }
    })

    Method (_STA, 0, NotSerialized) {
      Return (0x0F)
    }
  }
}
