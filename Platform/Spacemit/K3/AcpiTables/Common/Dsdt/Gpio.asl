/** @file
  K3 GPIO controller definition and write helper (SoC-level, shared by all
  boards).

  HID SPMT0011 matches the spacemit,k1-gpio kernel driver ACPI table entry.
  Needed so that GpioInt resources (e.g. FUSB301 Type-C interrupt) can be
  resolved to a controller.

  GPWT() is a global AML helper that any PowerResource / PowerState method in
  the DSDT (USB, PCIe, GMAC, ...) can call to drive a GPIO line without
  touching the controller registers itself.  Pin MUX is NOT handled here —
  firmware (BoardPinctrlMapLib / PinCtrlDxe) already routed the pin to GPIO
  function.  The K3 GPIO controller has 4 banks of 32 pins at 0xD4019000
   (bank offsets 0x0/0x40/0x80/0x100); direction is set via GSDR (0x1C),
  level via GPSR (0x08) / GPCR (0x0C).

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB)
{
    // GPIO regs: 4 banks of 32 pins, GPSR@+0x08 set / GPCR@+0x0C clear / GSDR@+0x1C dir-set, bank stride 0x40
    OperationRegion (GPWR, SystemMemory, 0xD4019000, 0x200)
    Field (GPWR, DWordAcc, NoLock, Preserve)
    {
        // bank 0
        Offset (0x08), GP0S, 32,
        Offset (0x0C), GP0C, 32,
        Offset (0x1C), GP0D, 32,
        // bank 1
        Offset (0x48), GP1S, 32,
        Offset (0x4C), GP1C, 32,
        Offset (0x5C), GP1D, 32,
        // bank 2
        Offset (0x88), GP2S, 32,
        Offset (0x8C), GP2C, 32,
        Offset (0x9C), GP2D, 32,
        // bank 3
        Offset (0x108), GP3S, 32,
        Offset (0x10C), GP3C, 32,
        Offset (0x11C), GP3D, 32
    }

    // Drive a GPIO (0..127) high (Arg1=1) or low (0), direction forced to output
    Method (GPWT, 2, Serialized)
    {
        // Pin mask inside its 32-pin bank
        Local0 = ShiftLeft (1, Arg0 - (Arg0 / 32) * 32)

        // Per-bank register dispatch
        Switch (Arg0 / 32)
        {
            Case (0)
            {
                // dir = output
                Store (Local0, GP0D)
                If (LEqual (Arg1, 1))
                {
                    Store (Local0, GP0S)
                }
                Else
                {
                    Store (Local0, GP0C)
                }
            }
            Case (1)
            {
                Store (Local0, GP1D)
                If (LEqual (Arg1, 1))
                {
                    Store (Local0, GP1S)
                }
                Else
                {
                    Store (Local0, GP1C)
                }
            }
            Case (2)
            {
                Store (Local0, GP2D)
                If (LEqual (Arg1, 1))
                {
                    Store (Local0, GP2S)
                }
                Else
                {
                    Store (Local0, GP2C)
                }
            }
            Case (3)
            {
                Store (Local0, GP3D)
                If (LEqual (Arg1, 1))
                {
                    Store (Local0, GP3S)
                }
                Else
                {
                    Store (Local0, GP3C)
                }
            }
        }
    }

    Device (GPIO)
    {
        Name (_HID, "SPMT0011")
        Name (_UID, 0)
        Name (_CCA, 0)

        Name (_CRS, ResourceTemplate ()
        {
            Memory32Fixed (ReadWrite, 0xD4019000, 0x800)  // GPIO regs
            Memory32Fixed (ReadWrite, 0xD4019800, 0x10)   // GPIO edge regs
#if K3_GPIO_WAKE_ENABLE
            Memory32Fixed (ReadWrite, 0xD401E000, 0x200)  // MFPR pad regs (GPIO 0..127)
#endif
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 58 }
#if K3_GPIO_WAKE_ENABLE
            Interrupt (ResourceConsumer, Level, ActiveHigh, ExclusiveAndWake) { 60 }
#endif
        })

        Method (_STA, 0, NotSerialized) {
            Return (0x0F)
        }

        Method (_PR0, 0, Serialized) {
            Return (\_SB.CCU0.CKPR("GPIO"))
        }
    }
}
