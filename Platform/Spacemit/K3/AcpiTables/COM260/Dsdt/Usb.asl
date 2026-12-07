/** @file
  USB controllers for the K3 COM260 board.

  COM260 has three USB controllers:
    USB2  - internal USB2 hub (M.2 BT module behind it)
    USBA  - Type-C OTG/DRD, role/orientation switch on FUSB301 (I2C0)
    USBB  - USB3 host port (M.2 with VL817 hub)

  On-board BT is enabled/reset via GPIO driven from the root-hub port
  PowerResource.  GPIO wiring matches k3_com260.dtsi:
    BT: reset=gpio1-25 (RTL8852BE, active high; deassert = pull low).

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/UsbHost.asl")

Scope (\_SB)
{
    // USB2 host @ 0xC0A00000 — internal hub, M.2 BT behind it
    K3_USB2 ()

    // USBA @ 0xCAD00000 — Type-C OTG, FUSB301 orientation/role switch on I2C0
    K3_USB3_A_OTG ("\\_SB.I2C0.FUS0.CON0.EP00")

    // USBB @ 0x81400000 — USB3 host port (VL817 hub)
    K3_USB3_B_SS ()

    // SuperSpeed orientation switch (SPMT000C), paired with CON0 port@1
    K3_TYPEC_ORIENT ("\\_SB.I2C0.FUS0.CON0.EP01")

    // M.2 BT module behind USB2: reset gpio1-25, active high (pull low to
    // deassert reset before the BT enumerates).
    Scope (\_SB.USB2)
    {
        K3_USB_GPIO_POWER (BTPR, 57, 0)
        K3_USB_ONBOARD_DEV_RH (1, \_SB.USB2.BTPR)
    }
}
