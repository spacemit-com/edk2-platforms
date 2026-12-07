/** @file
  MMC/SDHCI devices for the K3 EVB board.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/Mmc.asl")

Scope (_SB)
{
    // SD card: cd-gpios = <&gpio 2 22 GPIO_ACTIVE_LOW> -> pin 86, active LOW
    // From k3_evb.dts
    K3_MMC_SDC0 (86, 1, 0x1F)

    // SDIO: RTL8852BS WiFi/BT module (SDIO interface)
    // tx_delaycode: 0x7F (from EVB hardware tuning)
    K3_MMC_SDC1 (0x7F)

    K3_MMC_SDC2 ()

    //
    // SDIO power sequencing for RTL8852BS (GPIO 100: reset, GPIO 102: VMMC)
    // UEFI SdhciDxe initializes these when PCDs are configured; this is fallback only.
    //
    Name (GPOK, 0)

    Method (_REG, 2, NotSerialized)
    {
      If (LAnd (LEqual (Arg0, 0), LEqual (Arg1, 1)))
      {
        If (LAnd (LEqual (GPOK, 0), LNotEqual (\_SB.SDC1._STA (), 0)))
        {
          \_SB.GPWT (100, 0)   // Assert reset
          \_SB.GPWT (102, 1)   // Enable VMMC
          Sleep (10)
          \_SB.GPWT (100, 1)   // Release reset
          Sleep (150)          // Wait for module boot (~100-150ms)
          Store (1, GPOK)
        }
      }
    }
}
