/** @file
  K3 AP I2S controller templates.

  Clocks are programmed once by ClockDxe at boot; the OS uses the resulting
  fixed 48 kHz family.  Devices expose power/reset gates only.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#define K3_I2S1_CONTROLLER(I2sName, Uid, MmioBase, ApbcOffset, ApbcAddr, DmaRx, DmaTx) \
    Device (I2sName) \
    { \
        OperationRegion (ABRG, SystemMemory, ApbcAddr, 0x04) \
        Field (ABRG, DWordAcc, NoLock, Preserve) { APB1, 32 } \
 \
        Name (_HID, "SPMT0017") \
        Name (_UID, Uid) \
        Name (_CCA, 0) \
 \
        Name (_CRS, ResourceTemplate () \
        { \
            Memory32Fixed (ReadWrite, MmioBase, 0x30) \
            FixedDMA (DmaRx, DmaRx, Width32Bit, ) \
            FixedDMA (DmaTx, DmaTx, Width32Bit, ) \
        }) \
 \
        Name (_DSD, Package () \
        { \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"), \
            Package () \
            { \
                Package (2) { "dma-names", Package () { "rx", "tx" } }, \
                Package (2) { "spacemit,fixed-sample-rate", 48000 }, \
            } \
        }) \
 \
        /* APBC handoff: match ClockDxe AP-side sequencing. */ \
        Method (_ON, 0, Serialized) \
        { \
            APB1 |= 0x0000000B \
            APB1 &= ~0x00000004 \
            APB1 |= 0x00000008 \
        } \
 \
        Method (_OFF, 0, Serialized) \
        { \
            APB1 &= ~0x00000003 \
            APB1 |= 0x00000004 \
        } \
 \
        Method (_PS0, 0, Serialized) { _ON () } \
        Method (_PS3, 0, Serialized) { _OFF () } \
    }

#define K3_I2S_CONTROLLER(I2sName, Uid, MmioBase, ApbcOffset, ApbcAddr, DmaRx, DmaTx) \
    Device (I2sName) \
    { \
        OperationRegion (ABRG, SystemMemory, ApbcAddr, 0x04) \
        Field (ABRG, DWordAcc, NoLock, Preserve) { APB1, 32 } \
 \
        Name (_HID, "SPMT0017") \
        Name (_UID, Uid) \
        Name (_CCA, 0) \
 \
        Name (_CRS, ResourceTemplate () \
        { \
            Memory32Fixed (ReadWrite, MmioBase, 0x30) \
            FixedDMA (DmaRx, DmaRx, Width32Bit, ) \
            FixedDMA (DmaTx, DmaTx, Width32Bit, ) \
        }) \
 \
        Name (_DSD, Package () \
        { \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"), \
            Package () \
            { \
                Package (2) { "dma-names", Package () { "rx", "tx" } }, \
                Package (2) { "spacemit,fixed-sample-rate", 48000 }, \
            } \
        }) \
 \
        /* APBC handoff: match ClockDxe AP-side sequencing. */ \
        Method (_ON, 0, Serialized) \
        { \
            APB1 |= 0x0000000B \
            APB1 &= ~0x00000004 \
            APB1 |= 0x00000008 \
        } \
        Method (_OFF, 0, Serialized) \
        { \
            APB1 &= ~0x00000003 \
            APB1 |= 0x00000004 \
        } \
        Method (_PS0, 0, Serialized) { _ON () } \
        Method (_PS3, 0, Serialized) { _OFF () } \
    }

/*
 * K3_RI2S_CONTROLLER - RCPU I2S (ri2s) controller ACPI device macro.
 *
 * Clocks and resets are programmed once by ClockDxe (ApplyRi2sBootConfig):
 * SYS_CLK_CTRL mux=pll1_aud_24p5, div=0, gate on, reset released;
 * TX_RX_CLK_CTRL div=7 (3.072 MHz), func/bus gates on, reset released.
 * This fixed state serves 48 kHz, 2ch, 32-bit slots.
 *
 * Parameters:
 *   I2sName        - ASL Device name, 4 chars (NameSeg limit), e.g. RIS3
 *   Uid            - _UID value
 *   MmioBase       - controller register base (0x300 bytes)
 *   BufBase        - DMA buffer base (0x4000 bytes)
 *   DmaTx          - FixedDMA tx request line (absolute ACPI request line)
 *   DmaRx          - FixedDMA rx request line (absolute ACPI request line)
 *
 * DmaTx/DmaRx are absolute request lines, and must fall inside the range
 * declared for the serving ADMA controller in the CSRT table.  Outside that
 * range acpi_dma_request_slave_chan_by_index() matches no controller and
 * returns -EPROBE_DEFER.  The ADMA range is allocated per instance:
 *   ADMA0 64..65 | ADMA1 66..67 | ADMA2 68..69 | ADMA3 70..71
 * so ri2sN uses (2*N+64, 2*N+65) for tx/rx (N = 0..3).  acpi-dma.c
 * subtracts the controller base before calling the driver xlate, so the
 * values the driver sees remain 0/1, as in the DT path.
 */
#define K3_RI2S_CONTROLLER(I2sName, Uid, MmioBase, BufBase, DmaTx, DmaRx) \
    Device (I2sName) \
    { \
        Name (_HID, "SPMT001A") \
        Name (_UID, Uid) \
        Name (_CCA, 0) \
 \
        Name (_CRS, ResourceTemplate () \
        { \
            Memory32Fixed (ReadWrite, MmioBase, 0x300) \
            Memory32Fixed (ReadWrite, BufBase, 0x4000) \
            FixedDMA (DmaTx, DmaTx, Width32Bit, ) \
            FixedDMA (DmaRx, DmaRx, Width32Bit, ) \
        }) \
 \
        Name (_DSD, Package () \
        { \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"), \
            Package () \
            { \
                Package (2) { "dma-names", Package () { "tx", "rx" } }, \
                Package (2) { "spacemit,fixed-sample-rate", 48000 }, \
            } \
        }) \
    }

/*
 * Instance convenience macros.
 *
 * i2s1: AP I2S1 on the PDMA controller.
 * ri2s0..ri2s3: RCPU I2S controllers on the ADMA controllers.
 *
 * I2S0/2/3/4/5 have a per-instance I2S_SYSCLK_CTRL selector and DDN, and
 * also consume the shared ISCCR1 clock, so multiple live instances require
 * shared-clock ownership arbitration.  They are not defined here.
 */
#define K3_I2S1() \
    K3_I2S1_CONTROLLER (I2S1, 0, 0xD4026800, 0, 0xD4015084, 24, 23)

#define K3_RI2S0() \
    K3_RI2S_CONTROLLER (RIS0, 0, 0xC0883100, 0xC08D0400, 64, 65)

#define K3_RI2S1() \
    K3_RI2S_CONTROLLER (RIS1, 1, 0xC0883500, 0xC08D4400, 66, 67)

/* ri2s2: reserved for DP0, not instantiated. */
#define K3_RI2S2() \
    K3_RI2S_CONTROLLER (RIS2, 2, 0xC0883900, 0xC08D8400, 68, 69)

/* ri2s3: reserved for DP1, instantiated. */
#define K3_RI2S3() \
    K3_RI2S_CONTROLLER (RIS3, 3, 0xC0883D00, 0xC08DC400, 70, 71)
