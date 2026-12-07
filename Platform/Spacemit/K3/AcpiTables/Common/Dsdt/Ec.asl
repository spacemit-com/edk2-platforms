/** @file
  Embedded Controller (ACPI EC) device. Child of the eSPI host bridge.

  The EC command/data registers appear as SystemIO ports 0x62 (data) and
  0x66 (command/status). On this RISC-V platform those ports are serviced by
  the eSPI controller's host I/O window; the kernel registers that window as a
  logic_pio range so the standard acpi/ec.c inb/outb path reaches them.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/


Scope (_SB.ESPI)
{
  Device (EC0) {
    Name (_HID, EISAID ("PNP0C09"))
    Name (_UID, 0)

    Name (_CRS, ResourceTemplate () {
      IO (Decode16, 0x0062, 0x0062, 0x01, 0x01)
      IO (Decode16, 0x0066, 0x0066, 0x01, 0x01)
    })

    OperationRegion (ECF2, EmbeddedControl, 0x00, 0x100)
    // Set by _REG when the OS installs the standard EC OpRegion handler.
    // Control-method devices are dependent on EC0 and must not touch the
    // region before this flag is set.
    Name (ECER, Zero)

    Field (ECF2, ByteAcc, NoLock, Preserve) {
      ECVR, 8,
      ECVS, 8,
      Offset (0x10),
      ACPR, 8,
      PSRC, 8,
      // 0x20-0x60 is the legacy battery ABI. The normalized EC snapshot
      // occupies 0x61-0x8E and stays below the legacy temperature bytes.
      Offset (0x61),
      TMP0, 8,
      TMP1, 8,
      TMP2, 8,
      TMP3, 8,
      TVLD, 8,
      TSEQ, 8,
      TSTS, 8,
      FRPM, 16,
      Offset (0x6D),
      FCTL, 8,
      LEDS, 8,
      LIDS, 8,
      PWRB, 8,
      KBST, 8,
      BSTA, 8,
      BCAP, 8,
      BVLT, 16,
      BCUR, 16,
      BDES, 16,
      BFUL, 16,
      BPRS, 8,
      BTMP, 16,
      BREM, 16,
      BTTE, 16,
      BTTF, 16,
      BCYC, 16,
      BCCU, 16,
      BCVV, 16,
      BVDS, 16,
      BSEQ, 8,
      BVAL, 8,
      FCAP, 32,             // Existing PWM1 capability
      FHVR, 8,             // K3 thermal-health ABI, version 2
      FHCH, 8,             // EC-issued, expiring challenge
      FHAK, 8,             // Host response staging byte
      FHST, 8,             // Read: armed/healthy/PWM-capable; write: command
      FHLT, 8              // Remaining 500 ms lease ticks
    }

    // 0x98, 0x9A and 0xA0-0xA1 retain legacy temperature data. 0xC0-0xEF
    // remains reserved for the UCSI CCI, control and message buffers.

    // Region 3 is the EmbeddedControl address space.  ACPICA calls this
    // method after installing/removing the standard ACPI EC handler.
    Method (_REG, 2, NotSerialized) {
      If (LEqual (Arg0, 3)) {
        Store (Arg1, ECER)
      }
    }


    Method (_Q01, 0, NotSerialized) {
      Notify (\_SB.ESPI.EC0, 0x80)
    }


    Method (SLED, 1, Serialized) {
      If (LNotEqual (ECER, Zero)) {
      Store (Arg0, LEDS)
    }
    }

    Method (GLED, 0, NotSerialized) {
      If (LEqual (ECER, Zero)) {
        Return (Zero)
      }

      Return (LEDS)
    }
  }
}
