/** @file
  K3 TSEN resources. Linux owns calibration selection and temperature sampling.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB)
{
    Device (TSEN)
    {
        Name (_HID, "PRP0001")
        Name (_UID, "TSEN")
        Name (_STA, 0x0F)

        // APBC_TSEN_CLK_RST holds the reset in bit 2.  ClockManager models the
        // bus and function gates (bits 0 and 1) as the TSNB and TSNF power
        // resources and the clock framework turns them on by itself, so this
        // only releases the reset, which nothing else drives: the block reads
        // back as zeros while it is held and every temperature read fails.
        // _INI runs before the driver probes, so the first sample already sees
        // the block out of reset; use ClockManager's register and mutex rather
        // than declaring the register a second time.
        Method (_INI, 0, Serialized)
        {
            Acquire (\_SB.CCU0.CKMX, 0xFFFF)
            And (\_SB.CCU0.APBC.REGS.R00R, 0xFFFFFFFB, \_SB.CCU0.APBC.REGS.R00R)
            Sleep (1)
            Release (\_SB.CCU0.CKMX)
        }

        Name (_CRS, ResourceTemplate ()
        {
            Memory32Fixed (ReadWrite, 0xD4018000, 0x100)
        })
        Method (_PR0, 0, Serialized) {
            Return (\_SB.CCU0.CKPR("TSEN"))
        }
        Name (_PR3, Package () {})

        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package () { "compatible", "spacemit,k3-tsensor" },
                Package () { "spacemit,thermal-zone-mask", 0x78 },
                Package () { "sensor_range", Package () { Zero, 7 } },
                Package () { "tsensor_map", Package () { 1, 0, 1, 1, 1, 1, 1, 1 } },
                Package () { "temperature_offset", 274 },
                Package () { "spacemit,trim-primary", Package () { \_SB.EFU7 } },
                Package () { "spacemit,trim-fallback", Package () { \_SB.EFU0 } }
            }
        })

        // K3-private read-only temperature ABI, implemented by k3-thermal.c.
        OperationRegion (TSIO, 0x80, Zero, 0x48)
        Field (TSIO, DWordAcc, NoLock, Preserve) { ABIV, 32 }
        Field (TSIO, QWordAcc, NoLock, Preserve)
        {
            Offset (0x20),
            TM03, 64,
            TM04, 64,
            TM05, 64,
            TM06, 64
        }
        Name (OPAV, Zero)
        Name (RDY0, Zero)
        Name (GEN0, Zero)
        Name (HPND, Zero)
        Name (HCH0, Zero)
        Name (HAGE, Zero)
        Mutex (HLCK, Zero)

        Method (_REG, 2, NotSerialized)
        {
            If (LEqual (Arg0, 0x80)) { Store (Arg1, OPAV) }
        }

        // Called outside the address-space callback and sensor lock: 0=pending, 1=ready, 2=unsupported.
        Method (TRDY, 1, Serialized)
        {
            If (LEqual (Arg0, Zero)) {
                Acquire (HLCK, 0xFFFF)
                Store (Zero, RDY0)
                Store (Zero, HPND)
                Store (Zero, GEN0)
                If (\_SB.ESPI.EC0.ECER) { Store (0xA3, \_SB.ESPI.EC0.FHST) }
                Release (HLCK)
                Return (Zero)
            }
            If (LNot (LAnd (OPAV, \_SB.ESPI.EC0.ECER))) { Return (Zero) }
            If (LNotEqual (\_SB.ESPI.EC0.FHVR, 2)) { Return (2) }
            If (LEqual (RDY0, Zero)) {
                Acquire (HLCK, 0xFFFF)
                Store (Zero, HPND)
                Store (Zero, GEN0)
                Store (0xA0, \_SB.ESPI.EC0.FHST)
                Store (One, RDY0)
                Release (HLCK)
            }
            Return (One)
        }

        Method (RDTM, 1, Serialized)
        {
            If (LNot (OPAV)) { Return (0xFFFFFFFF) }
            If (LNotEqual (ABIV, One)) { Return (0xFFFFFFFF) }
            Switch (ToInteger (Arg0)) {
                Case (3) { Store (TM03, Local0) }
                Case (4) { Store (TM04, Local0) }
                Case (5) { Store (TM05, Local0) }
                Case (6) { Store (TM06, Local0) }
                Default { Return (0xFFFFFFFF) }
            }
            ShiftRight (Local0, 32, Local1)
            If (LAnd (RDY0, LAnd (Local1, LNotEqual (Local1, GEN0)))) {
                Acquire (HLCK, 0xFFFF)
                Store (Local1, GEN0)
                Store (\_SB.ESPI.EC0.FHCH, HCH0)
                Store (Timer (), HAGE)
                Store (One, HPND)
                Release (HLCK)
            }
            Return (And (Local0, 0xFFFFFFFF))
        }

        // A standard container gates fan and zones as one sampling lifetime.
        Device (TZON)
        {
            Name (_HID, "ACPI0004")
            Name (_UID, "K3 thermal")
            Method (_STA, 0, NotSerialized)
            {
                If (LAnd (RDY0, OPAV)) { Return (0x0F) }
                Return (Zero)
            }
        }
    }
}
