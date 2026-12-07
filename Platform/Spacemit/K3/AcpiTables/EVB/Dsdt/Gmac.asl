/** @file
  SpacemiT K3 EVB GMAC configuration overrides.

  This file provides board-specific GMAC settings for the EVB.
  The common GMAC ACPI implementation is defined in:
    ../../Common/Dsdt/Gmac.asl

  The EVB enables all four GMAC instances. Only parameters that differ
  from the common GMAC defaults are overridden here.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#define K3_GMAC0_STA                  0x0F
#define K3_GMAC0_PHY_ADDR             0x1
#define K3_GMAC0_PHY_RESET_GPIO       15
#define K3_GMAC0_RX_PHASE             50
#define K3_GMAC0_TX_PHASE             65

#define K3_GMAC1_STA                  0x0F
#define K3_GMAC1_PHY_ADDR             0x1
#define K3_GMAC1_PHY_RESET_GPIO       37
#define K3_GMAC1_RX_PHASE             70
#define K3_GMAC1_TX_PHASE             58

#define K3_GMAC2_STA                  0x0F
#define K3_GMAC2_PHY_ADDR             0x1
#define K3_GMAC2_PHY_RESET_GPIO       58
#define K3_GMAC2_RX_PHASE             52
#define K3_GMAC2_TX_PHASE             53

#define K3_GMAC3_STA                  0x0F
#define K3_GMAC3_PHY_ADDR             0x1
#define K3_GMAC3_PHY_RESET_GPIO       75
#define K3_GMAC3_RX_PHASE             54
#define K3_GMAC3_TX_PHASE             51

Include ("../../Common/Dsdt/Gmac.asl")
