/** @file
  K3 USB host controller definitions (SoC-level, shared by all boards).

  This file mirrors the PCIe layout (PciRootBridge.asl): a fully parameterized
  generating macro K3_USB_HOST(...) plus per-port selection macros that
  hard-code the SoC-fixed controller base / interrupt / USB2-PHY
  disconnect-clear register for each physical port.  Board Dsdt files only
  pick which ports exist and the max speed (via _HS/_SS suffix macros).

  SoC truth (k3.dtsi):
    USB2  : base 0xC0A00000, irq 105, usb2-phy 0xC0A20000 (HS-only)
    USBA  : base 0xCAD00000, irq 118, usb2-phy 0xCAD20000 (DRD/OTG capable)
    USBB  : base 0x81400000, irq 125, usb2-phy 0x81500000
    USBC  : base 0x81700000, irq 148, usb2-phy 0x81800000
    USBD  : base 0x81A00000, irq 149, usb2-phy 0x81B00000

  Every K3 USB2 PHY latches a "host disconnect" status that must be cleared
  on each HS disconnect (hardware erratum).  Under ACPI the OF-only phy
  framework is inert, so the absolute PHY disconnect-clear register + bit are
  handed to the kernel xhci-plat quirk (XHCI_SPACEMIT_CLEAR_DISC) as _DSD
  properties: "spacemit,usb2-disc-clear-reg" = PHY_base + 0x20, bit 8.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

//
// ═════════════════════════════════════════════════════════════════════════
//  Low-level generating macro: one plain host controller.
//
//  K3_USB_HOST (Name, Uid, Base, Limit, Irq, MaximumSpeed, DiscClrReg)
//
//  Name         - ACPI device name (4 chars, e.g. USBA)
//  Uid          - _UID integer (instance key for xhci-plat)
//  Base/Limit   - controller MMIO window (Base, Base + 0xFFFF)
//  Irq          - DWC3 primary GIC SPI (only one _CRS interrupt: xhci-plat
//                 reads platform_get_irq(pdev, 0); the wakeup GSI is handled
//                 by the per-port GED below, not here)
//  MaximumSpeed - "high-speed" | "super-speed"
//  DiscClrReg   - USB2 PHY disconnect-clear register (PHY base + 0x20)
// ═════════════════════════════════════════════════════════════════════════
#define K3_USB_HOST(UsbName, Uid, Base, Limit, Irq, MaximumSpeed, DiscClrReg) \
    Device (UsbName)                                                        \
    {                                                                       \
        Name (_HID, "808622B7")                                            \
        Name (_UID, Uid)                                                   \
        Name (_CCA, 0)                                                     \
        Name (_CRS, ResourceTemplate ()                                    \
        {                                                                   \
            QWordMemory (                                                   \
                ResourceConsumer, PosDecode, MinFixed, MaxFixed,            \
                NonCacheable, ReadWrite,                                    \
                0x0, Base, Limit, 0x0, 0x10000                             \
                )                                                           \
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive)      \
            {                                                               \
                Irq                                                         \
            }                                                               \
        })                                                                  \
        Method (_STA, 0, NotSerialized)                                    \
        {                                                                   \
            Return (0x0F)                                                   \
        }                                                                   \
        Name (_DSD, Package ()                                             \
        {                                                                   \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),               \
            Package ()                                                      \
            {                                                               \
                Package () { "dr_mode", "host" },                           \
                Package () { "phy_type", "utmi" },                          \
                Package () { "snps,hsphy_interface", "utmi" },              \
                Package () { "snps,dis_enblslpm_quirk", 1 },                \
                Package () { "snps,dis_u2_susphy_quirk", 1 },               \
                Package () { "snps,dis_u3_susphy_quirk", 1 },               \
                Package () { "snps,dis-del-phy-power-chg-quirk", 1 },        \
                Package () { "snps,dis-tx-ipgap-linecheck-quirk", 1 },      \
                Package () { "snps,parkmode-disable-ss-quirk", 1 },          \
                Package () { "maximum-speed", MaximumSpeed },                \
                Package () { "spacemit,usb2-disc-clear-reg", DiscClrReg },   \
                Package () { "spacemit,usb2-disc-clear-bit", 8 },            \
            }                                                                \
        })                                                                   \
    }

//
// ═════════════════════════════════════════════════════════════════════════
//  OTG controller: USB3 Port A in DRD mode with Type-C role-switch OF graph.
//
//  Only Port A is DRD/OTG-capable on K3.  Unlike the plain host controllers,
//  it carries the role-switch properties and the OF graph endpoints that pair
//  its role-switch with the board's FUSB301 Type-C connector.
//
//  K3_USB3_A_OTG (TypeCEndpoint)
//    TypeCEndpoint - the FUSB301 connector endpoint as a string path, e.g.
//                    "\_SB.I2C0.FUS0.CON0.EP00" (COM260) or
//                    "\_SB.I2C1.FUS0.CON0.EP00" (pico-itx/FML13V05)
// ═════════════════════════════════════════════════════════════════════════
#define K3_USB3_A_OTG(TypeCEndpoint)                                         \
    Device (USBA)                                                           \
    {                                                                       \
        Name (_HID, "808622B7")                                            \
        Name (_UID, 1)                                                     \
        Name (_CCA, 0)                                                     \
        Name (_CRS, ResourceTemplate ()                                    \
        {                                                                   \
            QWordMemory (                                                   \
                ResourceConsumer, PosDecode, MinFixed, MaxFixed,            \
                NonCacheable, ReadWrite,                                    \
                0x0, 0xCAD00000, 0xCAD0FFFF, 0x0, 0x10000                 \
                )                                                           \
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive)      \
            {                                                               \
                118                                                         \
            }                                                               \
        })                                                                  \
        Method (_STA, 0, NotSerialized)                                    \
        {                                                                   \
            Return (0x0F)                                                   \
        }                                                                   \
        Name (_DSD, Package ()                                             \
        {                                                                   \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),               \
            Package ()                                                      \
            {                                                               \
                Package () { "dr_mode", "otg" },                            \
                Package () { "phy_type", "utmi" },                          \
                Package () { "snps,hsphy_interface", "utmi" },              \
                Package () { "snps,dis_enblslpm_quirk", 1 },                \
                Package () { "snps,dis_u2_susphy_quirk", 1 },               \
                Package () { "snps,dis_u3_susphy_quirk", 1 },               \
                Package () { "snps,dis-del-phy-power-chg-quirk", 1 },        \
                Package () { "snps,dis-tx-ipgap-linecheck-quirk", 1 },      \
                Package () { "snps,parkmode-disable-ss-quirk", 1 },          \
                Package () { "usb-role-switch", 1 },                         \
                Package () { "role-switch-default-mode", "peripheral" },     \
                Package () { "maximum-speed", "super-speed" },               \
                Package () { "spacemit,usb2-disc-clear-reg", 0xCAD20020 },   \
                Package () { "spacemit,usb2-disc-clear-bit", 8 },            \
            },                                                               \
            ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b"),                \
            Package ()                                                       \
            {                                                                \
                Package (2) { "port@0", "PRT0" },                            \
            }                                                                \
        })                                                                   \
        Name (PRT0, Package ()                                              \
        {                                                                    \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),                \
            Package ()                                                       \
            {                                                                \
                Package (2) { "reg", 0 },                                    \
            },                                                               \
            ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b"),                \
            Package ()                                                       \
            {                                                                \
                Package (2) { "endpoint@0", "EP00" },                        \
            }                                                                \
        })                                                                   \
        Name (EP00, Package ()                                              \
        {                                                                    \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),                \
            Package ()                                                       \
            {                                                                \
                Package (2) { "reg", 0 },                                    \
                Package (2) { "remote-endpoint", TypeCEndpoint },            \
            }                                                                \
        })                                                                   \
    }                                                                        \
    K3_USB3_A_PM ()                                                         \
    K3_USB3_A_WAKE ()

// Type-C orientation switch: SPMT000C / typec-orient-mmio drives PMUA_TYPEC_CTRL.
#define K3_TYPEC_ORIENT(FepPath)                                             \
    Device (TCOR)                                                           \
    {                                                                       \
        Name (_HID, "SPMT000C")                                             \
        Name (_CCA, 0)                                                      \
        Name (_CRS, ResourceTemplate ()                                    \
        {                                                                   \
            QWordMemory (                                                   \
                ResourceConsumer, PosDecode, MinFixed, MaxFixed,            \
                NonCacheable, ReadWrite,                                    \
                0x0, 0xD4282910, 0xD4282913, 0x0, 0x4                     \
                )                                                           \
        })                                                                  \
        Method (_STA, 0, NotSerialized) { Return (0x0F) }                   \
        Name (_DSD, Package ()                                             \
        {                                                                   \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),               \
            Package ()                                                      \
            {                                                               \
                Package () { "orientation-switch", 1 },                     \
                Package () { "mask", 0x18 },                       \
                Package () { "normal", 0x08 },                     \
                Package () { "reverse", 0x18 },                    \
            },                                                              \
            ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b"),                \
            Package ()                                                      \
            {                                                               \
                Package (2) { "port@0", "TPRT" },                           \
            }                                                               \
        })                                                                  \
        Name (TPRT, Package ()                                             \
        {                                                                   \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),               \
            Package ()                                                      \
            {                                                               \
                Package (2) { "reg", 0 },                                   \
            },                                                              \
            ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b"),                \
            Package ()                                                      \
            {                                                               \
                Package (2) { "endpoint@0", "EP00" },                       \
            }                                                               \
        })                                                                  \
        Name (EP00, Package ()                                             \
        {                                                                   \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),               \
            Package ()                                                      \
            {                                                               \
                Package (2) { "reg", 0 },                                   \
                Package (2) { "remote-endpoint", FepPath },                 \
            }                                                               \
        })                                                                  \
    }

//
// ═════════════════════════════════════════════════════════════════════════
//  Board-selection macros.
//
//  SoC-fixed values (base / limit / irq / usb2-phy disc-clear reg) are
//  hard-coded here.  Three layers:
//
//    K3_USB_HOST(...)       — fully parameterized generating macro (above)
//    K3_USB3_B(Speed)       — per-port macro, only the max speed is board
//                             dependent (WWAN/BT boards leave the SS PHY off)
//    K3_USB3_B_HS/_SS()     — zero-arg convenience suffix macros
//
//  Every board uses the SAME device name and _UID for a given physical port:
//    usb2 → USB2 (_UID 0)   high-speed (HS-only hardware)
//    porta → USBA (_UID 1)  OTG/DRD (Type-C role switch, super-speed)
//    portb → USBB (_UID 2)  _HS or _SS (board-dependent)
//    portc → USBC (_UID 3)  _HS or _SS (board-dependent)
//    portd → USBD (_UID 4)  _HS or _SS (board-dependent)
// ═════════════════════════════════════════════════════════════════════════
#define K3_USB2() \
    K3_USB_HOST (USB2, 0, 0xC0A00000, 0xC0A0FFFF, 105, "high-speed", 0xC0A20020) \
    K3_USB2_PM () \
    K3_USB2_WAKE ()

#define K3_USB3_B(Speed) \
    K3_USB_HOST (USBB, 2, 0x81400000, 0x8140FFFF, 125, Speed, 0x81500020) \
    K3_USB3_B_PM () \
    K3_USB3_B_WAKE ()

#define K3_USB3_C(Speed) \
    K3_USB_HOST (USBC, 3, 0x81700000, 0x8170FFFF, 148, Speed, 0x81800020) \
    K3_USB3_C_PM () \
    K3_USB3_C_WAKE ()

#define K3_USB3_D(Speed) \
    K3_USB_HOST (USBD, 4, 0x81A00000, 0x81A0FFFF, 149, Speed, 0x81B00020) \
    K3_USB3_D_PM () \
    K3_USB3_D_WAKE ()

#define K3_USB3_D_NO_WAKE(Speed) \
    K3_USB_HOST (USBD, 4, 0x81A00000, 0x81A0FFFF, 149, Speed, 0x81B00020) \
    K3_USB_HOST_PM_BASE (USBD, UDGD, "USBD", WKOF) \
    K3_USB3_D_WAKE ()

#define K3_USB3_B_HS()  K3_USB3_B ("high-speed")
#define K3_USB3_B_SS()  K3_USB3_B ("super-speed")
#define K3_USB3_C_HS()  K3_USB3_C ("high-speed")
#define K3_USB3_C_SS()  K3_USB3_C ("super-speed")
#define K3_USB3_D_HS()  K3_USB3_D ("high-speed")
#define K3_USB3_D_SS()  K3_USB3_D ("super-speed")

//
// ═════════════════════════════════════════════════════════════════════════
//  USB runtime-PM wakeup — per-port Generic Event Device (GED).
//
//  K3's USB wake is a per-controller platform interrupt, not a PCI PME or an
//  x86 _GPE.  Under ACPI the only native IRQ → AML bridge is the Generic Event
//  Device (ACPI 5.0+, _HID "ACPI0013"): the wake GSI is declared in the GED's
//  _CRS, and when it fires the ACPI core calls the GED's _EVT, which must
//  Notify its own controller with ACPI_NOTIFY_DEVICE_WAKE (0x02).  That lands
//  in acpi_pm_notify_handler → pm_request_resume, i.e. the standard ACPI
//  runtime-PM wake path.
//
//  Each SoC port owns a dedicated wakeup GSI and a dedicated APMU wake-control
//  register (apmu base 0xD4282800 + offset):
//
//    usb2  → GSI 155, wake reg 0xD428287C  (offset 0x7c)
//    porta → GSI 156, wake reg 0xD4282BC4  (offset 0x3c4)
//    portb → GSI 157, wake reg 0xD4282BC8  (offset 0x3c8)
//    portc → GSI 158, wake reg 0xD4282BCC  (offset 0x3cc)
//    portd → GSI 159, wake reg 0xD4282BD0  (offset 0x3d0)
//
//  Wake register bit layout (dwc3-generic-plat.c spacemit_k1_*):
//    BIT8..13  wake-enable mask (LINS0/LINS1/VBUS/ID/CDWS/LFPS)
//    BIT14     LFPS clear        BIT15 wakeup-int mask
//    BIT16..20 wake-status clear (LINS0/LINS1/VBUS/ID/CDWS)
//    BIT24..28 wake status
//
//  Board Dsdt only instantiates the GED(s) for the ports it enables.
// ═════════════════════════════════════════════════════════════════════════
#define K3_USB_GED(GedName, Controller, WakeGsi, WakeReg) \
    Device (GedName)                                                       \
    {                                                                       \
        Name (_HID, "ACPI0013")                                            \
        Name (_UID, WakeGsi)                                               \
        Name (_CRS, ResourceTemplate () {                                  \
            Interrupt (ResourceConsumer, Level, ActiveHigh, Shared)        \
            {                                                               \
                WakeGsi                                                    \
            }                                                               \
        })                                                                  \
        Method (_STA, 0, NotSerialized) { Return (0x0F) }                  \
        OperationRegion (WREG, SystemMemory, WakeReg, 0x04)                \
        Field (WREG, DWordAcc, NoLock, Preserve) {                         \
            Offset (0x1),                                                  \
            WKEN, 6,        /* BIT8..13  wake-enable mask */               \
            WLFC, 1,        /* BIT14     LFPS clear */                     \
            WINT, 1,        /* BIT15     wakeup-int mask */                \
            WCLR, 5         /* BIT16..20 wake-status clear */              \
        }                                                                   \
        /* Arm: clear lingering status, then enable the wake mask bits. */ \
        Method (WKON, 0, Serialized) {                                      \
            Store (One, WLFC)                                               \
            Store (0x1F, WCLR)                                              \
            Store (Zero, WLFC)                                              \
            Store (Zero, WCLR)                                              \
            Store (0x23, WKEN)      /* LINS0|LINS1|LFPS */                  \
        }                                                                   \
        /* Disarm: disable mask, then clear status. */                     \
        Method (WKOF, 0, Serialized) {                                      \
            Store (Zero, WKEN)                                              \
            Store (One, WLFC)                                               \
            Store (0x1F, WCLR)                                              \
            Store (Zero, WLFC)                                              \
            Store (Zero, WCLR)                                              \
        }                                                                   \
        /* Wake IRQ handler: disarm first to stop the level interrupt, */  \
        /* then ack, then Notify the controller (ACPI_NOTIFY_DEVICE_WAKE). */ \
        Method (_EVT, 1, Serialized) {                                      \
            WKOF ()                                                         \
            Notify (\_SB.Controller, 0x02)                                  \
        }                                                                   \
    }

#define K3_USB2_WAKE()  \
    K3_USB_GED (U2GD, USB2,  155, 0xD428287C)

#define K3_USB3_A_WAKE()  \
    K3_USB_GED (UAGD, USBA,  156, 0xD4282BC4)

#define K3_USB3_B_WAKE()  \
    K3_USB_GED (UBGD, USBB,  157, 0xD4282BC8)

#define K3_USB3_C_WAKE()  \
    K3_USB_GED (UCGD, USBC,  158, 0xD4282BCC)

#define K3_USB3_D_WAKE()  \
    K3_USB_GED (UDGD, USBD,  159, 0xD4282BD0)

//
// ═════════════════════════════════════════════════════════════════════════
//  USB runtime-PM power resource (clock gate) + D-state methods.
//
//  Injected into the controller Device via Scope (not inlined in
//  K3_USB_HOST) so it can be modified/removed independently.  The clock gate
//  lives in the PowerResource (_ON/_OFF); the wake arm/disarm lives in
//  _PS3/_PS0.  D3 entry order: _PS3 (arm wake) before PowerResource._OFF
//  (gate clock); D0 entry: PowerResource._ON before _PS0 (disarm wake).
//
//  K3_USB_HOST_PM (UsbName, PrName, StName, ByteOff, BitOff, GedName, Tag)
//    UsbName - controller device name (USBD ...)
//    PrName  - PowerResource name (PDPR ...)
//    StName  - shadow state variable (PDST ...)
//    ByteOff - clock gate byte offset in USB_CLK_RES_CTRL (0/1/2)
//    BitOff  - clock gate bit offset within that byte
//    GedName - GED device name providing WKON/WKOF
//    Tag     - debug tag string (e.g. "USBD")
// ═════════════════════════════════════════════════════════════════════════
#define K3_USB_HOST_PM_BASE(UsbName, GedName, Tag, D3WakeMethod) \
    Scope (\_SB.UsbName)                                                     \
    {                                                                        \
        Method (_PR0, 0, Serialized) {                                       \
            Return (\_SB.CCU0.CKPR(Tag))                                     \
        }                                                                    \
        Method (_PS0, 0, Serialized)                                         \
        {                                                                    \
            Store (Concatenate (Tag, " _PS0"), Debug)                        \
            \_SB.GedName.WKOF ()                                             \
        }                                                                    \
        Method (_PS3, 0, Serialized)                                         \
        {                                                                    \
            Store (Concatenate (Tag, " _PS3"), Debug)                        \
            \_SB.GedName.D3WakeMethod ()                                     \
        }                                                                    \
    }

#define K3_USB_HOST_PM(UsbName, PrName, StName, ByteOff, BitOff, GedName, Tag) \
    K3_USB_HOST_PM_BASE (UsbName, GedName, Tag, WKON)                         \
    Scope (\_SB.UsbName)                                                     \
    {                                                                        \
        Method (_S0W, 0, NotSerialized) { Return (3) }                       \
    }

#define K3_USB2_PM()   K3_USB_HOST_PM (USB2, P2PR, P2ST, 0, 1, U2GD, "USB2")
#define K3_USB3_A_PM() K3_USB_HOST_PM (USBA, PAPR, PAST, 0, 4, UAGD, "USBA")
#define K3_USB3_B_PM() K3_USB_HOST_PM (USBB, PBPR, PBST, 1, 0, UBGD, "USBB")
#define K3_USB3_C_PM() K3_USB_HOST_PM (USBC, PCPR, PCST, 1, 4, UCGD, "USBC")
#define K3_USB3_D_PM() K3_USB_HOST_PM (USBD, PDPR, PDST, 2, 0, UDGD, "USBD")

//
// ═════════════════════════════════════════════════════════════════════════
//  Board-level on-board USB device power — GPIO enable/reset.
//
//  On-board modules (WWAN, BT) behind a host port are enabled/reset via GPIO.
//  The kernel GPIO controller is OF-only under ACPI, so these pins are driven
//  directly from ASL.  The actual register access is centralized in the global
//  helper \_SB.GPWT(Pin, Value) defined in Common/Dsdt/Gpio.asl; the macros
//  below only express the intent (assert / deassert) and call it.
//
//  Pin MUX is NOT touched here — firmware (BoardPinctrlMapLib / PinCtrlDxe)
//  has already routed the pin to GPIO function.
//
//  K3_USB_GPIO_POWER (PrName, GpioNum, ActiveHigh)
//    PrName     - PowerResource name (e.g. WWPR / BTPR)
//    GpioNum    - global GPIO number 0..127 (bank = GpioNum/32)
//    ActiveHigh - 1 = assert = drive high, 0 = assert = drive low
//
//  Example:  WWAN reset on gpio0-19 (active high):  K3_USB_GPIO_POWER(WWPR, 19, 1)
//            BT   reset on gpio1-25 (active high):  K3_USB_GPIO_POWER(BTPR, 57, 1)
//            BT   reset on gpio0-30 (active low):   K3_USB_GPIO_POWER(BTPR, 30, 0)
// ═════════════════════════════════════════════════════════════════════════
#define K3_USB_GPIO_POWER(PrName, GpioNum, ActiveHigh)                       \
    PowerResource (PrName, 0, 0) {                                            \
        Name (ONST, 0)                                                        \
        Method (_STA, 0, NotSerialized) { Return (ONST) }                     \
        Method (_ON, 0, Serialized) {                                         \
            If (LEqual (ActiveHigh, 1)) {                                     \
                \_SB.GPWT (GpioNum, 1)                                        \
            } Else {                                                          \
                \_SB.GPWT (GpioNum, 0)                                        \
            }                                                                 \
            Store (1, ONST)                                                   \
        }                                                                     \
        Method (_OFF, 0, Serialized) {                                        \
            If (LEqual (ActiveHigh, 1)) {                                     \
                \_SB.GPWT (GpioNum, 0)                                        \
            } Else {                                                          \
                \_SB.GPWT (GpioNum, 1)                                        \
            }                                                                 \
            Store (0, ONST)                                                   \
        }                                                                     \
    }

//
// ═════════════════════════════════════════════════════════════════════════
//  Board-level on-board USB device power — two GPIOs (enable + reset).
//
//  Some modules (e.g. the M.2 WWAN) need two GPIOs: a shutdown/enable line
//  and a separate reset line, both asserted to bring the module up.
//
//  K3_USB_GPIO_POWER2 (PrName, Gpio1, Active1, Gpio2, Active2)
//    PrName  - PowerResource name (e.g. WWPR)
//    Gpio1   - primary GPIO (e.g. module turn-on / shutdown), global number
//    Active1 - 1 = Gpio1 assert = set (active-high), 0 = clear (active-low)
//    Gpio2   - secondary GPIO (e.g. reset), global number
//    Active2 - 1 = Gpio2 assert = set (active-high), 0 = clear (active-low)
//
//  Example (WWAN on pico-itx): shutdown=gpio0-18, reset=gpio0-19, both
//  active-high (assert = pull up to turn on / release reset):
//    K3_USB_GPIO_POWER2 (WWPR, 18, 1, 19, 1)
// ═════════════════════════════════════════════════════════════════════════
#define K3_USB_GPIO_POWER2(PrName, Gpio1, Active1, Gpio2, Active2)          \
    PowerResource (PrName, 0, 0) {                                           \
        Name (ONST, 0)                                                       \
        Method (_STA, 0, NotSerialized) { Return (ONST) }                    \
        Method (_ON, 0, Serialized) {                                        \
            If (LEqual (Active1, 1)) {                                       \
                \_SB.GPWT (Gpio1, 1)                                         \
            } Else {                                                         \
                \_SB.GPWT (Gpio1, 0)                                         \
            }                                                                \
            If (LEqual (Active2, 1)) {                                       \
                \_SB.GPWT (Gpio2, 1)                                         \
            } Else {                                                         \
                \_SB.GPWT (Gpio2, 0)                                         \
            }                                                                \
            Store (1, ONST)                                                  \
        }                                                                    \
        Method (_OFF, 0, Serialized) {                                       \
            If (LEqual (Active1, 1)) {                                       \
                \_SB.GPWT (Gpio1, 0)                                         \
            } Else {                                                         \
                \_SB.GPWT (Gpio1, 1)                                         \
            }                                                                \
            If (LEqual (Active2, 1)) {                                       \
                \_SB.GPWT (Gpio2, 0)                                         \
            } Else {                                                         \
                \_SB.GPWT (Gpio2, 1)                                         \
            }                                                                \
            Store (0, ONST)                                                  \
        }                                                                    \
    }

//
// ═════════════════════════════════════════════════════════════════════════
//  Root-hub port for a hard-wired on-board device (WWAN/BT).
//
//  Generates the RHUB + PRT{PortNum} structure that Linux xHCI uses to power
//  a hard-wired (non user-visible) root-hub port.  The port's _PR0 references
//  the PowerResource that drives the module's GPIO enable/reset.
//
//  RHUB has empty _PS0/_PS3 so the OS treats it as power-manageable and
//  starts it in D0; otherwise it inherits a stale D3hot from the controller
//  and the port's _PR0 is never turned on.
//
//  K3_USB_ONBOARD_DEV_RH (PortNum, PrPath)
//    PortNum - root-hub port number (1-based, e.g. 1)
//    PrPath  - full ACPI path of the PowerResource to power the port,
//              e.g. "\\_SB.USBB.WWPR"
// ═════════════════════════════════════════════════════════════════════════
#define K3_USB_ONBOARD_DEV_RH(PortNum, PrPath)                              \
    Device (RHUB)                                                           \
    {                                                                       \
        Name (_ADR, 0)                                                      \
        Method (_PS0, 0, Serialized) { }                                    \
        Method (_PS3, 0, Serialized) { }                                    \
        Device (PRT##PortNum)                                               \
        {                                                                   \
            Name (_ADR, PortNum)                                            \
            Name (_UPC, Package () {                                        \
                0xFF,             /* connectable */                         \
                0xFF,             /* proprietary connector */               \
                0x00, 0x00                                                   \
            })                                                              \
            Name (_PLD, Package () {                                        \
                Buffer () {                                                 \
                    0x82, 0x00, 0x00, 0x00, /* revision 2 */                \
                    0x00, 0x00, 0x00, 0x00, /* not user-visible */          \
                    0x00, 0x00, 0x00, 0x00,                                 \
                    0x00, 0x00, 0x00, 0x00,                                 \
                    0x00, 0x00, 0x00, 0x00                                  \
                }                                                           \
            })                                                              \
            Name (_PR0, Package () { PrPath })                              \
        }                                                                   \
    }
