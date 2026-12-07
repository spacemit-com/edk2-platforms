/** @file
  MMC/SDHCI devices for the K3 FML13V05 board.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/Mmc.asl")

Scope (_SB)
{
    // SD card: cd-gpios = <&gpio 2 24 GPIO_ACTIVE_LOW> -> pin 88, active LOW
    // From k3-deepcomputing-fml13v05.dts
    K3_MMC_SDC0 (88, 1, 0x1F)
}
