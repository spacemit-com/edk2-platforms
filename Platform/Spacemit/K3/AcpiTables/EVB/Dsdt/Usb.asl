/** @file
  USB controllers for the K3 EVB board.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/UsbHost.asl")

Scope (\_SB)
{
    // USB2 host @ 0xC0A00000
    K3_USB2 ()
}
