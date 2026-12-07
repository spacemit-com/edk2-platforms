/** @file
  Standard ACPI fan; the EC executes board levels and independent fail-safe.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB.TSEN)
{
    // Fan percent for a temperature in tenths of a kelvin, from the board's
    // FBND table of {threshold, percent} pairs ordered hottest first.  Each
    // board's ThermalPolicy.asl transcribes the thresholds and levels of its
    // cooling map, so the fan settles where the device tree puts it.
    Method (BNDX, 1, NotSerialized)
    {
        Store (Zero, Local0)
        While (LLess (Local0, SizeOf (FBND))) {
            Store (DerefOf (Index (FBND, Local0)), Local1)
            Store (DerefOf (Index (FBND, Add (Local0, One))), Local2)
            // Hysteresis applies only to a band already reached, never to rising trips.
            If (LGreaterEqual (FLEV, Local2)) {
                Divide (Local0, 2, Local3, Local4)
                Subtract (Local1, DerefOf (Index (FHYS, Local4)), Local1)
            }
            If (LGreaterEqual (Arg0, Local1)) { Return (Local2) }
            Add (Local0, 2, Local0)
        }
        Return (Zero)
    }

    // Current fan percent, latched with each band's FHYS hysteresis: a band is
    // released once the temperature has fallen that far below the threshold
    // that engaged it, so the fan does not hunt at a boundary.
    // 0xFFFFFFFF means the sampler has no valid sample.
    // PWM capability is additive to health ABI v2; older ECs retain RPM mode.
    Method (FENC, 1, NotSerialized)
    {
        If (LAnd (FPWM, And (\_SB.ESPI.EC0.FHST, 4))) {
            Return (Or (Arg0, 0x80))
        }
        Return (Add (Arg0, 6))
    }

    Name (FLEV, Zero)
    Method (FCLR, 0, Serialized)
    {
        Store (\_SB.TSEN.RDTM (4), Local0)
        If (LEqual (Local0, 0xFFFFFFFF)) { Return (0xFFFFFFFF) }
        Store (BNDX (Local0), Local1)
        Store (Local1, FLEV)
        Return (FLEV)
    }
}

Scope (\_SB.TSEN.TZON)
{
    Device (FAN0)
    {
        Name (_HID, EISAID ("PNP0C0B"))
        Name (_UID, Zero)
        Name (_DEP, Package () { \_SB.ESPI.EC0, \_SB.TSEN })

        Method (_FIF, 0, NotSerialized)
        {
            Return (Package () { Zero, One, 9, Zero })
        }

        Method (_FPS, 0, NotSerialized) { Return (\_SB.TSEN.FPS0) }

        Name (FSTP, Package () { Zero, Zero, Zero })

        Method (_FST, 0, Serialized)
        {
            // OSPM only calls _FSL when the state it computes changes, and that
            // state is the control value divided by the _FIF step size, so bands
            // that share a state (39 and 42 percent, 73 and 78) would never
            // reach the EC.  Refresh the level here instead: the thermal
            // governor polls _FST once per _TZP for every trip, which is what
            // keeps the fan following the temperature down as well as up.  The
            // EC is written only when the level changes, so its own fail-safe
            // still owns the fan if the host stops polling.
            Store (\_SB.TSEN.FCLR (), Local2)
            If (LAnd (\_SB.TSEN.RDY0, LLessEqual (Local2, 100))) {
                Store (\_SB.TSEN.FENC (Local2), Local2)
                If (LNotEqual (\_SB.ESPI.EC0.FCTL, Local2)) {
                    Store (Local2, \_SB.ESPI.EC0.FCTL)
                }
            }
            Store (\_SB.ESPI.EC0.FCTL, Local0)
            Store (\_SB.ESPI.EC0.FRPM, Local1)
            If (LAnd (LGreaterEqual (Local0, 6), LLessEqual (Local0, 106))) {
                Subtract (Local0, 6, Local0)
            } ElseIf (LAnd (LGreaterEqual (Local0, 0x80), LLessEqual (Local0, 0xE4))) {
                And (Local0, 0x7F, Local0)
            } Else {
                Store (100, Local0)
            }

            // Only a NEW complete sample cohort may renew a healthy policy.
            Acquire (\_SB.TSEN.HLCK, 0xFFFF)
            If (LAnd (\_SB.TSEN.RDY0, LAnd (\_SB.TSEN.HPND, And (\_SB.ESPI.EC0.FHST, 2)))) {
                If (LAnd (LEqual (\_SB.TSEN.HCH0, \_SB.ESPI.EC0.FHCH),
                          LLess (Subtract (Timer (), \_SB.TSEN.HAGE), 20000000))) {
                    Store (\_SB.TSEN.HCH0, \_SB.ESPI.EC0.FHAK)
                    Store (0xA2, \_SB.ESPI.EC0.FHST)
                }
                Store (Zero, \_SB.TSEN.HPND)
            }
            Release (\_SB.TSEN.HLCK)
            Store (Local0, Index (FSTP, One))
            Store (Local1, Index (FSTP, 2))
            Return (FSTP)
        }

        Method (_FSL, 1, Serialized)
        {
            // The level comes from the measured temperature, not from Arg0.
            // ACPI gives the kernel no state range per trip, so every _ALx
            // binding gets lower=0/upper=max_state, all trips become equivalent
            // and step_wise walks the shared fan to full speed for as long as
            // any trip is exceeded, releasing it only below the lowest trip.
            // Reading the band makes the request idempotent and lets it follow
            // the temperature down.  0xFFFFFFFF means there is no valid sample;
            // it fails the range check below and leaves the EC as it is.
            Store (\_SB.TSEN.FCLR (), Local0)
            If (LLessEqual (Local0, 100)) {
                Acquire (\_SB.TSEN.HLCK, 0xFFFF)
                If (\_SB.TSEN.RDY0) {
                    Store (\_SB.TSEN.FENC (Local0), \_SB.ESPI.EC0.FCTL)
                    If (\_SB.TSEN.HPND) {
                        If (LAnd (LEqual (\_SB.TSEN.HCH0, \_SB.ESPI.EC0.FHCH),
                                  LLess (Subtract (Timer (), \_SB.TSEN.HAGE), 20000000))) {
                            Store (\_SB.TSEN.HCH0, \_SB.ESPI.EC0.FHAK)
                            Store (0xA1, \_SB.ESPI.EC0.FHST)
                        }
                        Store (Zero, \_SB.TSEN.HPND)
                    }
                }
                Release (\_SB.TSEN.HLCK)
            }
        }
    }
}
