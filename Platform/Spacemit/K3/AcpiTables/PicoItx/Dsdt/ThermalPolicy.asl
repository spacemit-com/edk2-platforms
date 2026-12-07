/** @file
  EC board thresholds from the kernel DTB; the fan follows FBND.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB.TSEN)
{
    // Select direct PWM only on boards whose DT cooling map uses duty.
    Name (FPWM, One)

    // PWM controls do not imply a calibrated RPM; actual speed is in _FST.
    Name (FPS0, Package ()
    {
        Zero,
        Package () { 0, 0xFFFFFFFF, 0, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 100, 0, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 78, 1, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 73, 2, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 73, 3, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 55, 4, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 55, 5, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 42, 6, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 39, 7, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF }
    })

    // Fan percent by temperature in tenths of a kelvin, hottest band first:
    // the cooling map in the board description, read at each trip's upper
    // state.  Trips 55 C 39 percent (PWM 99), 60 C 42 (107), 65/68 C 55 (141),
    // 72/73 C 73 (185), 74 C 78 (200), 75 C 100 (255).
    // Below the first trip the map keeps the fan running at state 0, PWM 80, to
    // avoid unreliable low-duty restarts, so that is the floor rather than off.
    Name (FBND, Package ()
    {
        3482, 100,
        3472, 78,
        3452, 73,
        3382, 55,
        3332, 42,
        3282, 39,
        Zero, 31
    })

    // Per-band hysteresis, hottest first: DT first/last trips use 3 C, others 5 C.
    Name (FHYS, Package () { 30, 50, 50, 50, 50, 30, Zero })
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
        Name (_AC0, 3482)
        Name (_AL0, Package () { FAN0 })
        Name (_AC1, 3472)
        Name (_AL1, Package () { FAN0 })
        Name (_AC2, 3462)
        Name (_AL2, Package () { FAN0 })
        Name (_AC3, 3452)
        Name (_AL3, Package () { FAN0 })
        Name (_AC4, 3412)
        Name (_AL4, Package () { FAN0 })
        Name (_AC5, 3382)
        Name (_AL5, Package () { FAN0 })
        Name (_AC6, 3332)
        Name (_AL6, Package () { FAN0 })
        Name (_AC7, 3282)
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
