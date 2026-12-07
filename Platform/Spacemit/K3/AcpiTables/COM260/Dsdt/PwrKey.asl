/** @file
  GPIO power key monitor for COM260.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB)
{
    Device (PWRK)
    {
        Name (_HID, "PRP0001")
        Name (_UID, Zero)

        OperationRegion (MFPR, SystemMemory, 0xD401E150, 0x4)
        Field (MFPR, DWordAcc, NoLock, Preserve)
        {
            PM84, 32 // multi-function pin register 84
        }

        Method (_INI, 0, Serialized)
        {
            // GPIO mode 0, strong pull-up and DS8 (25 mA at 3.3 V), edge detect cleared.
            PM84 = (PM84 & 0xFFFF0180) | 0xD048
        }

        Name (_CRS, ResourceTemplate ()
        {
            GpioInt (Edge, ActiveBoth, ExclusiveAndWake, PullUp, 0,
                     "\\_SB.GPIO") { 84 }
        })

        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package () { "compatible", "spacemit,k3-pwrkey-monitor" },
                Package () { "monitor-gpios", Package () { ^PWRK, 0, 0, 0 } },
            }
        })
    }
}
