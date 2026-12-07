/** @file
  Generic Event Device bridge for the eSPI virtual-wire SCI.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB)
{
  Device (GED0) {
    Name (_HID, "ACPI0013")
    Name (_UID, 0)

    // Linux must have both the APLIC and the standard EC OpRegion handler
    // ready before evged evaluates _EVT.
    Name (_DEP, Package () { \_SB.IC00, \_SB.ESPI.EC0 })

    Name (_CRS, ResourceTemplate () {
      Interrupt (ResourceConsumer, Level, ActiveHigh, Shared) { 152 }
    })

    OperationRegion (EREG, SystemMemory, 0xCAC8C000, 0x100)
    Field (EREG, DWordAcc, NoLock, Preserve) {
      Offset (0x70),
      ISTS, 32,                    // SLAVE0_INT_STS, write-one-to-clear
      Offset (0x98),
      VSTS, 32,                    // SLAVE0_RXVW_STS, write-one-to-clear
      VLVL, 32                     // SLAVE0_RXVW, current virtual-wire levels
    }

    OperationRegion (ECST, SystemIO, 0x66, 0x01)
    Field (ECST, ByteAcc, NoLock, Preserve) {
      ESTS, 8                      // Raw EC status; bit 5 is SCI_EVT
    }

    Method (_EVT, 1, Serialized) {
      // Acknowledge the controller latches before stimulating the EC.  A
      // subsequent virtual-wire transition can then re-arm IRQ 152 while
      // the current event is being drained.
      Store (VSTS, Local0)
      If (LNotEqual (Local0, Zero)) {
        Store (Local0, VSTS)
      }

      And (ISTS, 0x2F000000, Local1)
      If (LNotEqual (Local1, Zero)) {
        Store (Local1, ISTS)
      }

      // Inspect the status port without starting an EC transaction.  An
      // unconditional EmbeddedControl read makes this EC generate a fresh
      // virtual-wire pulse for every GED dispatch and feeds IRQ 152 back into
      // itself.  Enter upstream ec.c only when the EC actually advertises a
      // queued SCI event; its transaction engine then issues QR_EC (0x84) and
      // evaluates the corresponding _Qxx method under the EC driver's lock.
      Store (ESTS, Local2)
      And (Local2, 0x20, Local3)
      If (LNotEqual (Local3, Zero)) {
        If (LNotEqual (\_SB.ESPI.EC0.ECER, Zero)) {
          Store (\_SB.ESPI.EC0.ECVR, Local4)
        }
      }
    }
  }
}
