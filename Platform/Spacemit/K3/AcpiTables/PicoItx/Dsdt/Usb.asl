/** @file
  USB controllers for the K3 Pico-ITX board.

  Pico-ITX board has all five controllers:
    USB2  - internal USB2 hub (FE1.1S)
    USBA  - Type-C OTG/DRD, role/orientation switch on FUSB301 (I2C1)
    USBB  - M.2 B-key WWAN (4G) host port
    USBC  - Bluetooth host port
    USBD  - Type-C USB3/DP host port

  On-board devices (WWAN/BT) are enabled/reset via GPIO driven from the
  root-hub port PowerResource (the kernel GPIO controller is OF-only under
  ACPI).  GPIO wiring matches k3-pico.dtsi:
    WWAN: shutdown=gpio0-18 (MODULE_TURN_ON, active high),
          reset=gpio0-19 (WWAN_RESET#, active high)
    BT:   reset=gpio0-30 (RTL8852BE, active low)

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

include ("../../Common/Dsdt/UsbHost.asl")

Scope (\_SB)
{
    // USB2 host @ 0xC0A00000 — internal USB2 hub
    K3_USB2 ()

    // USBA @ 0xCAD00000 — Type-C OTG, FUSB301 orientation/role switch on I2C1
    K3_USB3_A_OTG ("\\_SB.I2C1.FUS0.CON0.EP00")

    // USBB @ 0x81400000 — M.2 B-key WWAN host port (HS-only, SS PHY off)
    K3_USB3_B_HS ()

    // USBC @ 0x81700000 — Bluetooth host port (HS-only, SS PHY off)
    K3_USB3_C_HS ()

    // USBD @ 0x81A00000 — Type-C USB3/DP host port
    K3_USB3_D_NO_WAKE ("super-speed")

    // M.2 WWAN module behind USBB: shutdown (gpio18) + reset (gpio19),
    // both active high (assert = pull up to turn on / release reset).
    Scope (\_SB.USBB)
    {
        K3_USB_GPIO_POWER2 (WWPR, 18, 1, 19, 1)
        K3_USB_ONBOARD_DEV_RH (1, \_SB.USBB.WWPR)
    }

    // Bluetooth module behind USBC: reset gpio30, active low (pull up to
    // deassert reset / release the chip for enumeration).
    Scope (\_SB.USBC)
    {
        K3_USB_GPIO_POWER (BTPR, 30, 1)
        K3_USB_ONBOARD_DEV_RH (1, \_SB.USBC.BTPR)
    }
}
