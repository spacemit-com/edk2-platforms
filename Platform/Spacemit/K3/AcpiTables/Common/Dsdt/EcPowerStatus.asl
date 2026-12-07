/** @file
  Shared power status snapshot provided by the K3 EC.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB.ESPI.EC0)
{
    // Values cached only after a complete EC snapshot passes the marker and
    // sequence checks.  BAT0 is a built-in battery, so assume it is present
    // until the first valid snapshot is available.  This also keeps _STA
    // from touching the EC OpRegion before the eSPI logic_pio host is ready.
    Name (BTPR, One)
    Name (ACPV, Zero)

    Method (UPST, 0, Serialized) {
      If (LEqual (ECER, Zero)) {
        Return (Zero)
      }

      If (LNotEqual (BVAL, 0xA5)) {
        Return (Zero)
      }

      Store (BSEQ, Local0)
      Store (BPRS, Local1)
      Store (ACPR, Local2)

      If (LOr (LNotEqual (BVAL, 0xA5),
               LNotEqual (BSEQ, Local0))) {
        Return (Zero)
      }

      Store (Local1, BTPR)
      Store (Local2, ACPV)
      Return (One)
    }
}
