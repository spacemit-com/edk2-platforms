/** @file
  PCI Express devices for the K3 Pico-ITX board.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/PciRootBridge.asl")

Scope (_SB)
{
    K3_PCIE_PORT0 ()
    K3_PCIE_PORT1 ()
    K3_PCIE_PORT2 ()
    K3_PCIE_PORT4 ()
}
