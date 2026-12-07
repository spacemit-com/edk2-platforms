/** @file
  Differentiated System Description Table Fields (DSDT)

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB)
{
    Device (WLAN)
    {
        Name (_HID, "SPMC8852")
        Name (_UID, One)

        OperationRegion (WLMP, SystemMemory, 0xD401E08C, 0x4)
        Field (WLMP, DWordAcc, NoLock, Preserve)
        {
            W35M, 32
        }

        Method (_INI, 0, NotSerialized)
        {
            Store (0x0000DE08, W35M)
            \_SB.GPWT (35, One)
        }
    }
}