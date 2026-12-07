/** @file
  Lid switch device provided by the K3 EC.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB.ESPI.EC0)
{
    //
    // Lid switch.  The EC publishes a debounced state and raises Q04 only
    // when that state changes.
    //
    Device (LID0) {
      Name (_HID, EISAID ("PNP0C0D"))
      Name (_UID, 0)
      Name (_DEP, Package () { \_SB.ESPI.EC0 })

      Method (_LID, 0, Serialized) {
        If (LEqual (ECER, Zero)) {
          Return (One)
        }

        Return (LIDS)
      }
    }

    Method (_Q04, 0, NotSerialized) {
      Notify (LID0, 0x80)
    }
}
