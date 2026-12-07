/** @file
  SpacemiT K3 Pico-ITX GMAC configuration overrides.

  This file provides board-specific GMAC settings for the Pico-ITX board.
  The common GMAC ACPI implementation is defined in:
    ../../Common/Dsdt/Gmac.asl

  The Pico-ITX board enables GMAC0 only. Only parameters that differ from
  the common GMAC defaults are overridden here.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#define K3_GMAC0_STA                  0x0F
#define K3_GMAC0_PHY_ADDR             0x1
#define K3_GMAC0_PHY_RESET_GPIO       15
#define K3_GMAC0_RX_PHASE             50
#define K3_GMAC0_TX_PHASE             65

//
// Include the common GMAC ACPI description.
//
Include ("../../Common/Dsdt/Gmac.asl")
