/** @file
  Smart battery device provided by the K3 EC.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB.ESPI.EC0)
{
    //
    // Smart battery data exported by the EC. The EC reports capacity in
    // mAh and current in mA, so _BIX uses the current-based power unit.
    //
    Device (BAT0) {
      Name (_HID, EISAID ("PNP0C0A"))
      Name (_UID, 0)
      Name (_DEP, Package () { \_SB.ESPI.EC0 })
      Name (_PCL, Package () { \_SB })

      Name (BIXP, Package (0x15) {
        One,                   // Revision (ACPI 6.x _BIX revision 1)
        One,                   // Power unit: mA and mAh
        Zero,                  // Design capacity
        Zero,                  // Last full charge capacity
        One,                   // Rechargeable
        0xFFFFFFFF,            // Design voltage
        Zero,                  // Warning capacity
        Zero,                  // Low capacity
        0xFFFFFFFF,            // Cycle count
        0xFFFFFFFF,            // Measurement accuracy
        0xFFFFFFFF,            // Maximum sampling time
        0xFFFFFFFF,            // Minimum sampling time
        0xFFFFFFFF,            // Maximum averaging interval
        0xFFFFFFFF,            // Minimum averaging interval
        One,                   // Capacity granularity 1
        One,                   // Capacity granularity 2
        "K3 Book Battery",     // Model number
        "Unknown",             // Serial number
        "LION",                // Battery type
        "SpacemiT",            // OEM information
        Zero                    // Battery swapping capability: non-swappable
      })

      Name (BSTP, Package (0x04) {
        Zero,                  // Battery state
        Zero,                  // Present rate (mA)
        Zero,                  // Remaining capacity (mAh)
        Zero                   // Present voltage (mV)
      })

      Method (_STA, 0, Serialized) {
        // Do not access the EC OpRegion here.  ACPICA evaluates _STA before
        // the eSPI host has registered its logic_pio range.  UPST refreshes
        // BTPR from valid snapshots before battery SCI notifications.
        If (LNotEqual (BTPR, Zero)) {
          Return (0x1F)
        }

        Return (0x0F)
      }

      Method (_BIX, 0, Serialized) {
        // BIXP is a namespace object shared by all _BIX evaluations. Restore
        // every field populated from the EC before validating a new
        // snapshot, so an invalid or removed battery cannot expose values
        // left by the preceding successful evaluation.
        Store (Zero, Index (BIXP, 0x02))
        Store (Zero, Index (BIXP, 0x03))
        Store (0xFFFFFFFF, Index (BIXP, 0x05))
        Store (Zero, Index (BIXP, 0x06))
        Store (Zero, Index (BIXP, 0x07))
        Store (0xFFFFFFFF, Index (BIXP, 0x08))

        If (LEqual (UPST (), Zero)) {
          Return (BIXP)
        }

        If (LNotEqual (BVAL, 0xA5)) {
          Return (BIXP)
        }

        Store (BSEQ, Local0)
        Store (BDES, Local1)
        Store (BFUL, Local2)
        Store (BVDS, Local3)
        Store (BCYC, Local4)
        Store (BPRS, Local5)

        If (LOr (LOr (LNotEqual (BVAL, 0xA5),
                      LNotEqual (BSEQ, Local0)),
                 LEqual (Local5, Zero))) {
          Return (BIXP)
        }

        // Reject a snapshot that changed while the package was assembled.
        If (LOr (LNotEqual (BVAL, 0xA5),
                 LNotEqual (BSEQ, Local0))) {
          Return (BIXP)
        }

        Store (Local1, Index (BIXP, 0x02))
        Store (Local2, Index (BIXP, 0x03))
        Store (Local3, Index (BIXP, 0x05))
        Store (Local4, Index (BIXP, 0x08))
        Return (BIXP)
      }

      Method (_BST, 0, Serialized) {
        // As with BIXP, clear the shared result before any early return.
        Store (Zero, Index (BSTP, Zero))
        Store (Zero, Index (BSTP, One))
        Store (Zero, Index (BSTP, 0x02))
        Store (Zero, Index (BSTP, 0x03))

        If (LEqual (UPST (), Zero)) {
          Return (BSTP)
        }

        If (LNotEqual (BVAL, 0xA5)) {
          Return (BSTP)
        }

        // Snapshot the EC fields before calculating the returned package.
        Store (BSEQ, Local7)
        Store (BSTA, Local0)
        Store (BCUR, Local2)
        Store (BREM, Local3)
        Store (BVLT, Local4)
        Store (BPRS, Local5)

        If (LOr (LNotEqual (BVAL, 0xA5),
                 LNotEqual (BSEQ, Local7))) {
          Return (BSTP)
        }

        If (LEqual (Local5, Zero)) {
          Return (BSTP)
        }

        // EC bit 2 means "full", while ACPI bit 2 means "critical".  The
        // snapshot has no ACPI critical-capacity threshold, so do not invent
        // one from the remaining-capacity value.
        And (Local0, 0x03, Local0)

        // BCUR is a signed 16-bit SBS current. _BST requires magnitude.
        And (Local2, 0x8000, Local6)
        If (LNotEqual (Local6, Zero)) {
          Subtract (0x10000, Local2, Local2)
        }

        // Reject a snapshot that changed while the package was assembled.
        If (LOr (LNotEqual (BVAL, 0xA5),
                 LNotEqual (BSEQ, Local7))) {
          Return (BSTP)
        }

        Store (Local0, Index (BSTP, Zero))
        Store (Local2, Index (BSTP, One))
        Store (Local3, Index (BSTP, 0x02))
        Store (Local4, Index (BSTP, 0x03))
        Return (BSTP)
      }

    }

    Method (_Q03, 0, NotSerialized) {
      If (LNotEqual (UPST (), Zero)) {
        Notify (BAT0, 0x80)
      }
    }

    Method (_Q07, 0, NotSerialized) {
      If (LNotEqual (UPST (), Zero)) {
        Notify (BAT0, 0x81)
      }
    }
}
