/** @file
  PowerVR Rogue GPU ACPI device description.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB)
{
  Device (GPU0) {
    Name (_HID, "SPMT0004")
    Name (_UID, 0)
    Name (_CCA, 0)

    Name (_DEP, Package () { \_SB.IC00 })

    Method (_PR0, 0, Serialized) {
      Return (\_SB.CCU0.CKPR ("GPU0"))
    }

    OperationRegion (GAPM, SystemMemory, 0xD4282800, 0x1000)
    Field (GAPM, DWordAcc, NoLock, Preserve) {
      Offset (0x0CC),
      GCRG, 32,
      Offset (0x0D0),
      GPWR, 32,
      Offset (0x0DC),
      GBTM, 32,
      Offset (0x0F0),
      GPSR, 32
    }

    // Protected parent gates are not switchable CCU resources.
    OperationRegion (GPPG, SystemMemory, 0xD4090104, 0x04)
    Field (GPPG, DWordAcc, NoLock, Preserve) {
      PPGT, 32
    }

    OperationRegion (GPMG, SystemMemory, 0xD4051024, 0x04)
    Field (GPMG, DWordAcc, NoLock, Preserve) {
      PMGT, 32
    }

    Method (GPON, 0, Serialized) {
      Store (0xFFFFFFFF, GBTM)        // GPU power-block timer
      Sleep (2)
      Store (Or (GPWR, 0x12), GPWR)   // bits4/1: hardware mode and de-isolation
      Sleep (2)
      Store (Or (GPWR, 0x01), GPWR)   // bit0: power-on request
      Sleep (2)

      Store (1000, Local0)
      While (Local0) {
        If (And (GPSR, 0x100)) {      // bit8: GPU hardware power status
          Return (Zero)
        }

        Sleep (1)
        Decrement (Local0)
      }

      Return (One)
    }

    Method (GCLK, 0, Serialized) {
      // Match DXE: apply mux and divider through separate FC transactions.
      If (LNotEqual (And (GCRG, 0x001C0000), 0x00100000)) {
        Store (And (GCRG, 0xFFE3FFFF), Local0)
        Store (Or (Local0, 0x00100000), GCRG) // mux=4
        Store (Or (GCRG, 0x00008000), GCRG)   // trigger FC bit15

        Store (1000, Local0)
        While (Local0) {
          If (LEqual (And (GCRG, 0x00008000), Zero)) {
            Break
          }

          Sleep (1)
          Decrement (Local0)
        }

        If (LEqual (Local0, Zero)) {
          Return (One)
        }
      }

      If (LNotEqual (And (GCRG, 0x00007000), 0x00001000)) {
        Store (And (GCRG, 0xFFFF8FFF), Local0)
        Store (Or (Local0, 0x00001000), GCRG) // div=1
        Store (Or (GCRG, 0x00008000), GCRG)   // trigger FC bit15

        Store (1000, Local0)
        While (Local0) {
          If (LEqual (And (GCRG, 0x00008000), Zero)) {
            Break
          }

          Sleep (1)
          Decrement (Local0)
        }

        If (LEqual (Local0, Zero)) {
          Return (One)
        }
      }

      // Retain firmware enablement of the critical parent path; never gate it.
      Store (Or (PPGT, 0x00000002), PPGT)
      Store (Or (PMGT, 0x00010000), PMGT)
      // GPUC has already enabled bit4 before _PS0.
      Sleep (2)
      Store (Or (GCRG, 0x02), GCRG)         // deassert GPU reset bit1
      Sleep (2)
      Return (Zero)
    }

    Method (GPOF, 0, Serialized) {
      Store (And (GPWR, 0xFFFFFFFD), GPWR)  // enable isolation bit1
      Sleep (1)
      Store (And (GCRG, 0xFFFFFFFD), GCRG)  // assert reset; GPUC owns gate bit4
      Store (And (GPWR, 0xFFFFFFEE), GPWR)  // clear power request bit0 and hardware mode bit4
      Sleep (1)

      Store (1000, Local0)
      While (Local0) {
        If (LEqual (And (GPSR, 0x100), Zero)) {
          Return (Zero)
        }

        Sleep (1)
        Decrement (Local0)
      }

      Return (One)
    }

    Method (_PSC, 0, NotSerialized) {
      Acquire (\_SB.CCU0.CKMX, 0xFFFF)
      Store (And (GPSR, 0x100), Local0)
      Store (And (GCRG, 0x12), Local1)
      Store (And (GPWR, 0x03), Local2)
      Release (\_SB.CCU0.CKMX)
      If (LAnd (LAnd (LEqual (Local0, 0x100), LEqual (Local1, 0x12)),
                LEqual (Local2, 0x03))) {
        Return (Zero)
      }

      Return (0x03)
    }

    Method (_PS0, 0, Serialized) {
      // Serialize RMW with CCU gate updates in the same register.
      Acquire (\_SB.CCU0.CKMX, 0xFFFF)
      If (GPON ()) {
        Store ("K3 GPU0: _PS0 power-on timeout", Debug)
        GPOF ()
      } ElseIf (GCLK ()) {
        Store ("K3 GPU0: _PS0 mux FC timeout", Debug)
        GPOF ()
      }

      Release (\_SB.CCU0.CKMX)
    }

    Method (_PS3, 0, Serialized) {
      // GPUC closes the gate only after this power-domain transition.
      Acquire (\_SB.CCU0.CKMX, 0xFFFF)
      If (GPOF ()) {
        Store ("K3 GPU0: _PS3 power request timeout", Debug)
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
        0x0,                // AddressGranularity, should be 2^n - 1
        0xCAC00000,         // AddressMinimum
        0xCAC7FFFF,         // AddressMaximum
        0x00000000,         // AddressTranslation
        0x80000             // RangeLength
      )
      Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 75 }
    })

    Name (_DSD, Package () {
      ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
      Package () {
        Package (2) { "clock-frequency", 1228800000 },
        Package (2) { "dma-mask-bits", 40 },
        Package (2) { "reg-names", "rgxregs" },
        Package (2) { "interrupt-names", "rgxirq" },
        Package (2) { "thermal-zone", "thermal_gpu" },
        Package (2) { "dvfs-config", Package () { 300, 75, 15, 1 } }
      }
    })
  }
}
