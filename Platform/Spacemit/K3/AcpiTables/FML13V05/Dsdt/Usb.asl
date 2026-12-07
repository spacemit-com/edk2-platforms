/** @file
  USB controllers for the K3 FML13V05 (DeepComputing) board.

  FML13V05 has all five controllers:
    USB2  - internal USB2 hub (BT/FG/CAM behind FE1.1S hub)
    USBA  - Type-C OTG/DRD, role/orientation switch on FUSB301 (I2C1)
    USBB  - USB3 host port
    USBC  - USB3 host port
    USBD  - USB3 host port

  On-board BT is enabled/reset via GPIO driven from the root-hub port
  PowerResource.  GPIO wiring matches k3-deepcomputing-fml13v05.dts:
    BT: reset=gpio0-30 (RTL8852BE, active low; assert release = pull up).

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/UsbHost.asl")

Scope (\_SB)
{
    // USB2 host @ 0xC0A00000 — internal USB2 hub (BT/FG/CAM)
    K3_USB2 ()

    // USBA @ 0xCAD00000 — Type-C OTG, FUSB301 orientation/role switch on I2C1
    K3_USB3_A_OTG ("\\_SB.I2C1.FUS0.CON0.EP00")

    // USBB @ 0x81400000 — USB3 Type-C host port
    K3_USB3_B_SS ()

    // USBC @ 0x81700000 — USB3 Type-C host port
    K3_USB3_C_SS ()

    // USBD @ 0x81A00000 — USB3 Type-C host port
    K3_USB3_D_SS ()

    // Bluetooth module behind USB2: reset gpio30, active low (pull up to
    // deassert reset before the BT enumerates).
    Scope (\_SB.USB2)
    {
        K3_USB_GPIO_POWER (BTPR, 30, 1)
        K3_USB_ONBOARD_DEV_RH (1, \_SB.USB2.BTPR)
    }
}
