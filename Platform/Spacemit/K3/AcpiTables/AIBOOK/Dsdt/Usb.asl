/** @file
  USB controllers for the K3 AI-Book (SpacemiT laptop) board.

  AI-Book exposes all five controllers:
    USB2  - internal USB2 hub (BT/FG/CAM behind FE1.1S hub)
    USBA  - Type-C USB3 host port
    USBB  - Type-C USB3 host port
    USBC  - TypeA USB3 host port
    USBD  - TypeA USB3 host port

  Both Type-C ports are switched by the ANX7447 on the EC side, so there is no
  FUSB301 role-switch endpoint on this board and USBA is modelled as a plain
  host.  GPIO wiring matches k3-ai-book.dts:
    hub: reset=gpio0-4  (FE1.1S, active low)
    BT:  reset=gpio0-30 (RTL8852BE, active low)

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/UsbHost.asl")

Scope (\_SB)
{
    // USB2 host @ 0xC0A00000 - internal USB2 hub (BT/FG/CAM)
    K3_USB2 ()

    // USBA @ 0xCAD00000 - Type-C USB3 host (role switch handled by ANX7447)
    K3_USB_HOST (USBA, 1, 0xCAD00000, 0xCAD0FFFF, 118, "super-speed", 0xCAD20020)
    K3_USB3_A_PM ()
    K3_USB3_A_WAKE ()

    // USBB @ 0x81400000 - Type-C USB3 host port
    K3_USB3_B_SS ()

    // USBC @ 0x81700000 - TypeA USB3 host port
    K3_USB3_C_SS ()

    // USBD @ 0x81A00000 - TypeA USB3 host port
    K3_USB3_D_SS ()

    Scope (\_SB.USB2)
    {
        // Hub reset (gpio4) and BT reset (gpio30) are both active low.
        K3_USB_GPIO_POWER2 (U2PR, 4, 1, 30, 1)
        K3_USB_ONBOARD_DEV_RH (1, \_SB.USB2.U2PR)
    }
}
