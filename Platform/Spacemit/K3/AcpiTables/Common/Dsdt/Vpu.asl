/** @file
  SpacemiT K3 VPU ACPI device and runtime power management.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB)
{
  Device (VPU0) {
    Name (_HID, "SPMT0014")
    Name (_UID, Zero)
    Name (_CCA, Zero)
    Name (_DEP, Package () { \_SB.IC00 })

    Method (_PR0, 0, Serialized) {
      Return (\_SB.CCU0.CKPR ("VPU0"))
    }

    // VPU clock/reset and power-domain controls in APMU.
    OperationRegion (VAPM, SystemMemory, 0xD4282800, 0x1000)
    Field (VAPM, DWordAcc, NoLock, Preserve) {
      Offset (0x0A4),
      VPCR, 32,        // Clock and Reset Register
      Offset (0x0A8),
      VPWR, 32,        // Power Register
      Offset (0x0F0),
      VPST, 32         // Power State Register
    }

    // Protected pll2_d3 (1 GHz), selected by VPU clock mux index 5.
    OperationRegion (VPL2, SystemMemory, 0xD409011C, 0x04)
    Field (VPL2, DWordAcc, NoLock, Preserve) {
      PLG2, 32
    }

    Method (VPON, 0, Serialized) {
      // DXE hands over hardware mode with SLEEP1/SLEEP2 clear. Never
      // modify those software switches during an active HW sequence.
      If (And (VPWR, 0x0C)) {
        If (VPOF ()) {
          Return (One)
        }
      }

      // Match VpuInitDxe: mode/de-isolation first, then power request.
      Store (Or (VPWR, 0x12), VPWR)
      Sleep (2)
      Store (Or (VPWR, 0x01), VPWR)
      Sleep (2)

      Store (10000, Local0)
      While (Local0) {
        If (And (VPST, 0x02)) {
          Return (Zero)
        }

        Stall (5)
        Decrement (Local0)
      }

      Return (One)
    }

    Method (VCON, 0, Serialized) {
      // Retain firmware enablement of the critical parent; never gate it.
      Store (Or (PLG2, 0x04), PLG2)

      Store (And (VPCR, 0xFFDFFFFF), VPCR)  // Clear a stale request left
      // VPUC has already enabled bit3 before _PS0.
      Stall (10)
      Store (Or (VPCR, 0x01), VPCR)         // Deassert VPU reset.
      Stall (10)

      // Update mux and divider in separate frequency-change transactions.
      If (LNotEqual (And (VPCR, 0x00001C00), 0x00001400)) {
        Store (And (VPCR, 0xFFFFE3FF), Local0)  // Clear mux
        Store (Or (Local0, 0x00001400), VPCR)   // Select mux=5
        Store (Or (VPCR, 0x00200000), VPCR)     // Trigger FC

        Store (10000, Local0)
        While (Local0) {
          If (LEqual (And (VPCR, 0x00200000), Zero)) {
            Break
          }

          Stall (5)
          Decrement (Local0)
        }

        If (LEqual (Local0, Zero)) {
          Return (One)
        }
      }

      If (LNotEqual (And (VPCR, 0x0000E000), Zero)) {
        Store (And (VPCR, 0xFFFF1FFF), VPCR)  // Set 1GHz
        Store (Or (VPCR, 0x00200000), VPCR)   // Trigger FC

        Store (10000, Local0)
        While (Local0) {
          If (LEqual (And (VPCR, 0x00200000), Zero)) {
            Break
          }

          Stall (5)
          Decrement (Local0)
        }

        If (LEqual (Local0, Zero)) {
          Return (One)
        }
      }

      Return (Zero)
    }

    Method (VPOF, 0, Serialized) {
      // Assert reset before removing power; VPUC owns gate bit3.
      Store (And (VPCR, 0xFFFFFFFE), VPCR)
      Stall (10)
      Store (And (VPWR, 0xFFFFFFEE), VPWR)  // Clear AUTO_PWR_ON/HW_MODE
      Sleep (2)
      Store (And (VPWR, 0xFFFFFFFD), VPWR)  // Enable isolation
      Stall (15)
      Store (And (VPWR, 0xFFFFFFF3), VPWR)  // Power off
      Stall (15)

      Store (10000, Local0)
      While (Local0) {
        If (LEqual (And (VPST, 0x02), Zero)) {
          Return (Zero)
        }

        Stall (5)
        Decrement (Local0)
      }

      Return (One)
    }

    Method (_PSC, 0, NotSerialized) {
      Acquire (\_SB.CCU0.CKMX, 0xFFFF)
      Store (And (VPST, 0x02), Local0)
      Store (And (VPCR, 0x09), Local1)
      Release (\_SB.CCU0.CKMX)
      // D0 requires power, clock and reset release.
      If (LAnd (LEqual (Local0, 0x02), LEqual (Local1, 0x09))) {
        Return (Zero)
      }

      Return (0x03)
    }

    Method (_PS0, 0, Serialized) {
      // Serialize RMW with CCU gate updates in the same register.
      Acquire (\_SB.CCU0.CKMX, 0xFFFF)
      // _PS0 must not return a value: no Return here, let the method fall through.
      If (VPON ()) {
        Store ("K3 VPU0: _PS0 power-on timeout", Debug)
        VPOF ()
      } ElseIf (VCON ()) {
        Store ("K3 VPU0: _PS0 mux/divider FC timeout", Debug)
        VPOF ()
      }

      Release (\_SB.CCU0.CKMX)
    }

    Method (_PS3, 0, Serialized) {
      // VPUC closes the gate only after this power-domain transition.
      Acquire (\_SB.CCU0.CKMX, 0xFFFF)
      If (VPOF ()) {
        Store ("K3 VPU0: _PS3 power-off timeout", Debug)
      }

      Release (\_SB.CCU0.CKMX)
    }

    Method (_STA, 0, NotSerialized) {
      Return (0x0F)
    }

    Name (_CRS, ResourceTemplate () {
      QWordMemory (
        ResourceConsumer,
        PosDecode,
        MinFixed,
        MaxFixed,
        NonCacheable,
        ReadWrite,
        0x0,
        0xC0500000,
        0xC06FFFFF,
        0x0,
        0x200000
      )
      Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 74 }
    })

    Name (_DSD, Package () {
      ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
      Package () {
        Package (2) { "clock-frequency", 1000000000 }
      }
    })
  }
}
