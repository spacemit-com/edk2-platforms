/** @file
  Control-method power button provided by the K3 EC.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB.ESPI.EC0)
{
  // The EC raises Q06 for a short press while the system is running;
  // sleep and off-state presses use the ONKEY path.
  Device (PBTN) {
    Name (_HID, EISAID ("PNP0C0C"))
    Name (_UID, 0)
    Name (_DEP, Package () { \_SB.ESPI.EC0 })
  }

  Method (_Q06, 0, NotSerialized) {
    Notify (PBTN, 0x80)
  }
}
