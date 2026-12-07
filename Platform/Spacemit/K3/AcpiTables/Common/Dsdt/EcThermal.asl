/** @file
  Optional thermal zone provided by the K3 EC.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

// Keep the thermal namespace hidden until the board has a real temperature
// source.  The EC OpRegion ABI below is always present, so enabling the zone
// later does not change the firmware/OS interface layout.
#ifndef K3_ACPI_THERMAL_ENABLED
#define K3_ACPI_THERMAL_ENABLED 0
#endif

Scope (\_SB.ESPI.EC0)
{
#if K3_ACPI_THERMAL_ENABLED
    //
    // Optional EC-backed thermal zone.  Do not enable this namespace until
    // TVLD bit 0 is backed by a real sensor and board trip limits are known.
    //
    ThermalZone (TZ0) {
      Name (_DEP, Package () { \_SB.ESPI.EC0 })
      Name (_TZP, 10)       // Poll every second (unit: 0.1 second)
      Name (TC0, 0xFFFFFFFF)

      Method (_TMP, 0, Serialized) {
        If (LEqual (ECER, Zero)) {
          Return (TC0)
        }

        Store (TSEQ, Local0)
        Store (TVLD, Local1)
        If (LEqual (And (Local1, One), Zero)) {
          Return (TC0)
        }

        Store (TMP0, Local2)
        If (LOr (LNotEqual (TSEQ, Local0),
                 LEqual (And (TVLD, One), Zero))) {
          Return (TC0)
        }

        // EC temperature is integer Celsius; ACPI uses 0.1 Kelvin.
        Store (Add (Multiply (Local2, 10), 2732), TC0)
        Return (TC0)
      }
    }
#endif

#if K3_ACPI_THERMAL_ENABLED
    Method (_Q05, 0, NotSerialized) {
      Notify (TZ0, 0x80)
    }
#endif
}
