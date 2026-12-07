/** @file
  SpacemiT K3 COM260 GMAC configuration overrides.

  This file provides board-specific GMAC settings for the COM260 board.
  The common GMAC ACPI implementation is defined in:
    ../../Common/Dsdt/Gmac.asl

  The COM260 board enables GMAC1 only. Parameters that differ from the
  common GMAC defaults are overridden below before including the common
  GMAC description.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

//
// COM260 GMAC overrides.
//
#define K3_GMAC1_STA                  0x0F
#define K3_GMAC1_PHY_ADDR             0x1
#define K3_GMAC1_PHY_RESET_GPIO       37
#define K3_GMAC1_RX_PHASE             47
#define K3_GMAC1_TX_PHASE             53

//
// Include the common GMAC ACPI description.
//
Include ("../../Common/Dsdt/Gmac.asl")
