/** @file
  MMC/SDHCI devices for the K3 COM260 board.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/Mmc.asl")

Scope (_SB)
{
    // SD card: cd-gpios = <&gpio 0 4 GPIO_ACTIVE_HIGH> -> pin 4, active HIGH
    // From k3_com260.dtsi
    K3_MMC_SDC0 (4, 0, 0x1F)
}
