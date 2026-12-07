/** @file
  SBI RPMI mailbox, PMIC Power key and RTC devices.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
Scope (\_SB)
{
  Device (MBOX) {
    Name (_HID, "RSCV0005")
    Name (_UID, Zero)
    Name (_DSD, Package () {
      ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
      Package () { Package () { "#mbox-cells", 2 } }
    })
  }
  Device (PWK0) {
    Name (_HID, "PRP0001")
    Name (_UID, Zero)
    Name (_DEP, Package () { MBOX })
    Name (_CRS, ResourceTemplate () {
      Interrupt (ResourceConsumer, Level, ActiveHigh, SharedAndWake) { 64 }
    })
    Name (_DSD, Package () {
      ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
      Package () {
        Package () { "compatible", "riscv,rpmi-pwrkey" },
        Package () { "mboxes", Package () { MBOX, 15, 0 } },
        Package () { "interrupt-names", "rpmi pwrkey" }
      }
    })
  }
  Device (RTC0) {
    Name (_HID, "PRP0001")
    Name (_UID, One)
    Name (_DEP, Package () { MBOX })
    Name (_CRS, ResourceTemplate () {
      Interrupt (ResourceConsumer, Level, ActiveHigh, SharedAndWake) { 64 }
    })
    Name (_DSD, Package () {
      ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
      Package () {
        Package () { "compatible", "riscv,rpmi-rtc" },
        Package () { "mboxes", Package () { MBOX, 14, 0 } },
        Package () { "interrupt-names", "rpmi rtc" }
      }
    })
  }
}
