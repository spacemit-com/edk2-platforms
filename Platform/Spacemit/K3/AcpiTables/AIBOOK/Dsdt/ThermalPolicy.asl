/** @file
  EC board thresholds from the kernel DTB; the fan follows FBND.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB.TSEN)
{
    // Select direct PWM only on boards whose DT cooling map uses duty.
    Name (FPWM, Zero)

    // Fan percent by temperature in tenths of a kelvin, hottest band first:
    // the cooling map in the board description, read at each trip's upper
    // state.  Trips 45 C 12 percent (PWM 30), 55 C 35 (90), 65/75 C 47 (120),
    // 78 C 55 (140), 82 C 70 (179), 85 C 80 (204), 88 C 95 (242).
    Name (FBND, Package ()
    {
        3612, 95,
        3582, 80,
        3552, 70,
        3512, 55,
        3382, 47,
        3282, 35,
        3182, 12
    })

    // Hysteresis in tenths of a kelvin: the cooling map uses 2 C.
    Name (FHYS, Package () { 20, 20, 20, 20, 20, 20, 20 })

    // Nominal RPM targets, not a linear PWM-to-RPM estimate. EC maximum: 6000.
    Name (FPS0, Package ()
    {
        Zero,
        Package () { 0, 0xFFFFFFFF, 0, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 100, 0, 6000, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 80, 1, 4800, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 70, 2, 4200, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 55, 3, 3300, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 47, 4, 2820, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 47, 5, 2820, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 35, 6, 2100, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 12, 7, 1000, 0xFFFFFFFF, 0xFFFFFFFF }
    })
}

Scope (\_SB.TSEN.TZON)
{
    ThermalZone (TZ03)
    {
        Name (_TZP, 10)
        Method (_TMP, 0, NotSerialized) { Return (\_SB.TSEN.RDTM (3)) }
        Name (_CRT, 3882)
    }
    ThermalZone (TZ04)
    {
        Name (_TZP, 10)
        Method (_TMP, 0, NotSerialized) { Return (\_SB.TSEN.RDTM (4)) }
        Name (_AC0, 3612)
        Name (_AL0, Package () { FAN0 })
        Name (_AC1, 3582)
        Name (_AL1, Package () { FAN0 })
        Name (_AC2, 3552)
        Name (_AL2, Package () { FAN0 })
        Name (_AC3, 3512)
        Name (_AL3, Package () { FAN0 })
        Name (_AC4, 3482)
        Name (_AL4, Package () { FAN0 })
        Name (_AC5, 3382)
        Name (_AL5, Package () { FAN0 })
        Name (_AC6, 3282)
        Name (_AL6, Package () { FAN0 })
        Name (_AC7, 3182)
        Name (_AL7, Package () { FAN0 })
    }
    ThermalZone (TZ05)
    {
        Name (_TZP, 10)
        Method (_TMP, 0, NotSerialized) { Return (\_SB.TSEN.RDTM (5)) }
        Name (_CRT, 3882)
    }
    ThermalZone (TZ06)
    {
        Name (_TZP, 10)
        Method (_TMP, 0, NotSerialized) { Return (\_SB.TSEN.RDTM (6)) }
        Name (_CRT, 3882)
    }
}
