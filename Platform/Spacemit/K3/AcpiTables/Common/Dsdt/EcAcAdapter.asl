/** @file
  AC adapter device provided by the K3 EC.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB.ESPI.EC0)
{
    //
    // AC adapter. ACPR is the EC's normalized present/not-present value.
    //
    Device (ADP1) {
      Name (_HID, "ACPI0003")
      Name (_UID, 0)
      Name (_PCL, Package () { \_SB })
      Name (_DEP, Package () { \_SB.ESPI.EC0 })

      Method (_STA, 0, Serialized) {
        // Keep the adapter device enumerable even before the first EC
        // snapshot is published.  _PSR carries the online state.
        Return (0x0F)
      }

      Method (_PSR, 0, Serialized) {
        If (LEqual (ECER, Zero)) {
          Return (Zero)
        }

        If (LNotEqual (UPST (), Zero)) {
          Return (ACPV)
        }

        Return (Zero)
      }
    }

    Method (_Q02, 0, NotSerialized) {
      If (LNotEqual (UPST (), Zero)) {
        Notify (ADP1, 0x80)
      }
    }
}
