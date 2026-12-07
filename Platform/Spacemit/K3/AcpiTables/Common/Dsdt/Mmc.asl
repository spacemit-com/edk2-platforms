/** @file
  K3 MMC/SDHCI controller macro definitions.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

//
// SD Card controller macro (removable, 4-bit SD)
// _STA starts disabled; K3AcpiDsdtMmcStatusLib rewrites it at boot from
// PcdSdCardIsEnabled, so a board that lacks the slot needs no ASL change.
//
// Parameters:
//   CdGpioPin    - GPIO pin number for card detect (0-based)
//   CdActiveLow  - 1 if card detect is active low, 0 if active high
//   TxDelayCode  - TX delay code for tuning (platform-specific)
//
#define K3_MMC_SDC0(CdGpioPin, CdActiveLow, TxDelayCode)                 \
    Device (SDC0)                                                        \
    {                                                                     \
        Name (_HID, "SPMT0009")                                          \
        Name (_UID, 0)                                                   \
        Name (_CCA, 0x0)                                                 \
        Method (_STA, 0, NotSerialized)                                  \
        {                                                                 \
            Return (0x00)                                                \
        }                                                                 \
        Name (_CRS, ResourceTemplate ()                                  \
        {                                                                 \
            Memory32Fixed (ReadWrite, 0xD4280000, 0x200)                \
            Interrupt (ResourceConsumer, Level, ActiveHigh, Shared) { 99 } \
            GpioIo (Exclusive, PullUp, 0, 0, IoRestrictionInputOnly,    \
                    "\\_SB.GPIO", 0, ResourceConsumer, , ) { CdGpioPin } \
        })                                                                \
        Name (_DSD, Package ()                                           \
        {                                                                 \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),             \
            Package ()                                                    \
            {                                                             \
                Package () { "cd-gpios", Package () { ^SDC0, 0, 0, CdActiveLow } }, \
                Package () { "clock-frequency",         204800000 },     \
                Package () { "bus-width",               4 },             \
                Package () { "no-mmc",                  1 },             \
                Package () { "no-sdio",                 1 },             \
                Package () { "wp-inverted",             1 },             \
                Package () { "no-1-8-v",                1 },             \
                Package () { "spacemit,tx_delaycode",   TxDelayCode },   \
            }                                                             \
        })                                                                \
        Method (_PR0, 0, Serialized)                                      \
        {                                                                  \
            Return (\_SB.CCU0.CKPR ("SDC0"))                              \
        }                                                                  \
        Device (SDMM)                                                    \
        {                                                                 \
            Method (_ADR) { Return (0) }                                 \
            Method (_RMV) { Return (1) }                                 \
        }                                                                 \
    }

//
// SDIO controller macro (WiFi/BT, 4-bit, non-removable)
// _STA starts disabled; K3AcpiDsdtMmcStatusLib rewrites it at boot from
// PcdSdioIsEnabled. Board-specific module power sequencing stays on the board.
//
// Parameters:
//   TxDelayCode  - TX delay code for tuning (platform-specific)
//
#define K3_MMC_SDC1(TxDelayCode)                                         \
    Device (SDC1)                                                        \
    {                                                                     \
        Name (_HID, "SPMT0009")                                          \
        Name (_UID, 1)                                                   \
        Name (_CCA, 0x0)                                                 \
        Method (_STA, 0, NotSerialized)                                  \
        {                                                                 \
            Return (0x00)                                                \
        }                                                                 \
        Name (_CRS, ResourceTemplate ()                                  \
        {                                                                 \
            Memory32Fixed (ReadWrite, 0xD4280800, 0x200)                \
            Interrupt (ResourceConsumer, Level, ActiveHigh, Shared) { 100 } \
        })                                                                \
        Name (_DSD, Package ()                                           \
        {                                                                 \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),             \
            Package ()                                                    \
            {                                                             \
                Package () { "clock-frequency",         375000000 },     \
                Package () { "bus-width",               4 },             \
                Package () { "no-mmc",                  1 },             \
                Package () { "no-sd",                   1 },             \
                Package () { "non-removable",           1 },             \
                Package () { "keep-power-in-suspend",   1 },             \
                Package () { "spacemit,tx_delaycode",   TxDelayCode },   \
            }                                                             \
        })                                                                \
        Method (_PR0, 0, Serialized)                                      \
        {                                                                  \
            Return (\_SB.CCU0.CKPR ("SDC1"))                              \
        }                                                                  \
        Device (SDMM)                                                    \
        {                                                                 \
            Method (_ADR) { Return (0) }                                 \
            Method (_RMV) { Return (0) }                                 \
        }                                                                 \
    }

//
// eMMC controller macro (8-bit, HS400ES, non-removable)
// _STA starts disabled; K3AcpiDsdtMmcStatusLib rewrites it at boot from
// PcdEmmcIsEnabled.
//
#define K3_MMC_SDC2()                                                    \
    Device (SDC2)                                                        \
    {                                                                     \
        Name (_HID, "SPMT0009")                                          \
        Name (_UID, 2)                                                   \
        Name (_CCA, 0x0)                                                 \
        Method (_STA, 0, NotSerialized)                                  \
        {                                                                 \
            Return (0x00)                                                \
        }                                                                 \
        Name (_CRS, ResourceTemplate ()                                  \
        {                                                                 \
            Memory32Fixed (ReadWrite, 0xD4281000, 0x200)                \
            Interrupt (ResourceConsumer, Level, ActiveHigh, Shared) { 101 } \
        })                                                                \
        Name (_DSD, Package ()                                           \
        {                                                                 \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),             \
            Package ()                                                    \
            {                                                             \
                Package () { "clock-frequency",         375000000 },     \
                Package () { "bus-width",               8 },             \
                Package () { "no-sd",                   1 },             \
                Package () { "no-sdio",                 1 },             \
                Package () { "non-removable",           1 },             \
                Package () { "mmc-hs400-1_8v",          1 },             \
                Package () { "mmc-hs400-enhanced-strobe", 1 },           \
            }                                                             \
        })                                                                \
        Method (_PR0, 0, Serialized)                                      \
        {                                                                  \
            Return (\_SB.CCU0.CKPR ("SDC2"))                              \
        }                                                                  \
        Device (SDMM)                                                    \
        {                                                                 \
            Method (_ADR) { Return (0) }                                 \
            Method (_RMV) { Return (0) }                                 \
        }                                                                 \
    }
