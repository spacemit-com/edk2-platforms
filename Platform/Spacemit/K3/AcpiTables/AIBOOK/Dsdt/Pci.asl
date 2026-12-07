/** @file
  PCI Express devices for the K3 AI-Book (SpacemiT laptop) board.

  Port A (pcie0_rc) carries the M.2 M-Key NVMe SSD, Port E (pcie4_rc) carries
  the WiFi module -- matches PcdPcieHostEnableMask 0x11 (SKU AI_BOOK in
  MUSE-Pico.dsc; EVB uses 0x1F).  EDK2's k3-ai-book.dts only sets model/compatible.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/PciRootBridge.asl")

Scope (_SB)
{
    K3_PCIE_PORT0 ()
    K3_PCIE_PORT4 ()
}
