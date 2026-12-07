/** @file
  Differentiated System Description Table Fields (DSDT)

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB)
{
    // SpacemiT UFS Host Controller
    Device (UFS0)
    {
        Name (_HID, "PRP0001")  // Use "compatible" property in _DSD to match driver
        Name (_UID, "UFS0")
        Name (_CCA, 0)          // K3 UFS DMA is non-coherent, must be explicitly declared

        Name (_DEP, Package () { \_SB.IC00 })   // Depends on the APLIC

        // No _PR3: that keeps D3cold invalid, so D3hot is the deepest state.
        // _OFF still runs, because entering D3hot drops the D0 resource list.

        Method (_PR0, 0, Serialized)
        {
            Return (\_SB.CCU0.CKPR ("UFS0"))
        }

        Name (_CRS, ResourceTemplate ()
        {
            QWordMemory (
                ResourceConsumer,
                PosDecode,
                MinFixed,
                MaxFixed,
                NonCacheable,
                ReadWrite,
                0x0,                  // AddressGranularity, should be 2^n - 1
                0xC0E00000,           // AddressMinimum
                0xC0E3FFFF,           // AddressMaximum
                0x00000000,           // AddressTranslation
                0x40000               // RangeLength
                )
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 135 }
        })

        Method (_STA, 0, NotSerialized)
        {
            Return (0x0F)
        }

        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package (2) { "compatible", "spacemit,k3-ufshcd" },
                Package (2) { "clock-freq", 491520000 },
                Package (2) { "ref-clk-freq", 19200000 },
                Package (2) { "lanes-per-direction", 2 }
            }
        })
    }
}
