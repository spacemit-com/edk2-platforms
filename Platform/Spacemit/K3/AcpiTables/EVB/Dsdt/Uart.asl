/** @file
  UART controllers for the K3 EVB board.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB)
{
    Device (COM2)
    {
        Name (_HID, "RSCV0003")
        Name (_UID, 2)
        Name (_DEP, Package () { \_SB.IC00 })
        // ------------------------------------------------------------------
        // UART2 (COM2) pinmux.  In the ACPI/UEFI path BoardPinctrlMapLib has no
        // UART2 entry and PinCtrlDxe only configures PCIe/GMAC/USB/DP, so the
        // four UART2 pads keep their boot default (SD-card/GPIO function).  We
        // route them to UART2 here by writing the MFPR (pin mux) registers
        // directly, mirroring the uart2_0_cfg "uart2-0-pins" group in
        // k3-pinctrl.dtsi:
        //
        //   MFPR base 0xD401E000, 32-bit per pad (reg = base + (pad + 2) * 4)
        //   uart2_txd -> MMC1_DAT1 = pad 134 -> 0xD401E220
        //   uart2_rxd -> MMC1_DAT0 = pad 135 -> 0xD401E224
        //   uart2_cts -> MMC1_CMD  = pad 136 -> 0xD401E228
        //   uart2_rts -> MMC1_CLK  = pad 137 -> 0xD401E22C
        //
        //   Value 0xC842 = MUX_MODE2 | EDGE_NONE | PAD_DS4 | PULL_UP, the same
        //   encoding WritePinConfig() in PinCtrlDxe produces.
        //
        //   NOTE: these four pads are shared with the SD-card (mmc1_grp), so
        //   enabling UART2 sacrifices the SD-card slot.
        //
        OperationRegion (MFPR, SystemMemory, 0xD401E000, 0x400)
        Field (MFPR, DWordAcc, NoLock, Preserve)
        {
            Offset (0x220),
            U2TX, 32,   // uart2_txd (pad 134, reg 0xD401E220)
            U2RX, 32,   // uart2_rxd (pad 135, reg 0xD401E224)
            U2CT, 32,   // uart2_cts (pad 136, reg 0xD401E228)
            U2RT, 32    // uart2_rts (pad 137, reg 0xD401E22C)
        }

        //
        // UART2 functional/bus clock gate + reset + source mux live in
        // APBC_UART2_CLK_RST (APB clock base 0xD4015000 + 0x04).  In the
        // ACPI path nothing enables UART2's clock (only UART0 is kept on for
        // the console), so the 8250 autoconfig fails to detect the port and
        // the serdev/h5 Bluetooth stack never binds.  Mirror what the CCU
        // clock driver (ccu-k3.c) does for uart2_clk / uart2_bus_clk:
        //
        //   BIT0  uart2_bus_clk gate         1 = enable
        //   BIT1  uart2_clk gate             1 = enable
        //   BIT2  UART2 reset                0 = deassert (1 = assert)
        //   [6:4] uart2_clk mux              0 = pll1_m3d128_57p6 (57.6 MHz)
        //                                   1 = slow_uart1_14p74  (~14.74 MHz)
        //                                   2 = slow_uart2_48     (48 MHz)
        //
        // The RTL8852BS config (rtl8852bs_config.bin) requests a 1.5 Mbps
        // device baud rate; hci_h5 applies that as the host UART baud
        // (btrtl_convert_baudrate() maps 0x04928002 -> 1500000).  A 14.74 MHz
        // clock tops out at 921875 baud, so the 46KB firmware download (HCI
        // 0xfc20) overruns the RX FIFO and times out.  Select mux=2 (48 MHz)
        // so 1.5 Mbps is reachable exactly (48 MHz / 32).
        //
        // Final value 0x23 = BIT0 | BIT1 | BIT5 (mux=2).
        //
        OperationRegion (APBC, SystemMemory, 0xD4015000, 0x10)
        Field (APBC, DWordAcc, NoLock, Preserve)
        {
            Offset (0x04),
            U2CR, 32    // APBC_UART2_CLK_RST
        }

        // MPMU (Media Power Management Unit) clock dividers/gates for the
        // slow UART clock sources.  Base matches k3.dtsi MPMU reg.
        OperationRegion (MPMU, SystemMemory, 0xD4050000, 0x2000)
        Field (MPMU, DWordAcc, NoLock, Preserve)
        {
            Offset (0x1024),
            MACG, 32,   // MPMU_ACGR: PLL1 derived clock gates
            Offset (0x10B0),
            SUC1, 32    // MPMU_SUCCR_1: slow_uart2_48 DDN (num[28:16] den[12:0])
        }

        Method (U2MX, 0, NotSerialized)
        {
            Store (0xC842, U2TX)
            Store (0xC842, U2RX)
            Store (0xC842, U2CT)
            Store (0xC842, U2RT)
        }

        Method (U2CL, 0, NotSerialized)
        {
            // Enable pll1_d4_614p4 (BIT15) so slow_uart2_48 has a source.
            Local0 = MACG
            Or (Local0, 0x00008000, Local0)
            MACG = Local0
            // Program slow_uart2_48 divider: 614.4 MHz * 960 / 6144 / 2 = 48 MHz.
            Store (0x180003C0, SUC1)
            // Switch UART2 mux to slow_uart2_48 (48 MHz) and enable both gates.
            Local0 = U2CR
            And (Local0, 0xFFFFFF80, Local0)   // clear bits [6:0]
            Or (Local0, 0x00000023, Local0)    // bus clk + func clk + reset deassert + mux=2 (48 MHz)
            U2CR = Local0
        }

        Method (_INI, 0, NotSerialized)
        {
            U2MX ()
            U2CL ()
        }

        Name (_CRS, ResourceTemplate ()
        {
            QWordMemory (
                ResourceProducer,
                PosDecode,
                MinFixed,
                MaxFixed,
                NonCacheable,
                ReadWrite,
                0x0,                  // AddressGranularity
                0xD4017100,           // AddressMinimum
                0xD40171FF,           // AddressMaximum
                0x00000000000,        // AddressTranslation
                0x100                 // RangeLength
                )
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 44 }
        })
        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package (2) { "clock-frequency", 48000000 },
                Package (2) { "reg-shift", 2 },
                Package (2) { "reg-io-width", 4 }
            }
        })

        //
        // RTL8852BS Bluetooth over H5/UART.
        // HID "OBDA8852" is matched by h5_acpi_match[] in hci_h5.c, which
        // takes the ACPI branch and calls devm_acpi_dev_add_driver_gpios()
        // with acpi_btrtl_gpios[].  The _CRS GpioIo order must match that
        // table: index 0 = device-wake, 1 = enable, 2 = host-wake.
        //
        Device (BTH0)
        {
            Name (_HID, "OBDA8852")
            Name (_DDN, "Realtek RTL8852BS Bluetooth")
            Method (_STA, 0, NotSerialized) { Return (0x0F) }
            Name (_CRS, ResourceTemplate ()
            {
                // UARTSerialBusV2: tells the serdev framework which UART
                // controller this device lives on.  ResourceSource must be
                // the full ACPI path to the parent UART device so that
                // acpi_serdev_check_resources() can match ctrl->host.
                UARTSerialBus (
                    115200,             // InitialBaudRate (unused by serdev; h5 uses 115200 then 1.5M)
                    ,                   // BitsPerByte: default 8
                    ,                   // StopBits: default 1
                    0x03,               // LinesInUse: bit0 RTS + bit1 CTS
                    ,                   // IsBigEndian: default LittleEndian
                    ,                   // Parity: default none
                    FlowControlHardware, // FlowControl: HW RTS/CTS (serdev ignores; h5 sets from cfg)
                    16,                 // ReceiveBufferSize
                    16,                 // TransmitBufferSize
                    "\\_SB.COM2",       // ResourceSource: parent UART
                    ,, , )
                // index 0: device-wake-gpios (gpio1-31 = 63, active HIGH)
                GpioIo (Exclusive, PullDefault, 0, 0, IoRestrictionOutputOnly,
                        "\\_SB.GPIO", 0, ResourceConsumer, , ) { 63 }
                // index 1: enable-gpios (gpio2-29 = 93, active HIGH)
                GpioIo (Exclusive, PullDefault, 0, 0, IoRestrictionOutputOnly,
                        "\\_SB.GPIO", 0, ResourceConsumer, , ) { 93 }
                // index 2: host-wake-gpios (gpio1-30 = 62, input)
                GpioIo (Shared, PullDefault, 0, 0, IoRestrictionInputOnly,
                        "\\_SB.GPIO", 0, ResourceConsumer, , ) { 62 }
            })
        }
    }
}
