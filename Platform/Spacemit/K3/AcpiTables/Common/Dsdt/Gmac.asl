/** @file
  SpacemiT K3 GMAC ACPI description.

  Defines the common ACPI configuration for the four K3 GMAC instances
  (GMAC0-GMAC3). All instances use _HID "SPMT0008" and are identified by
  a unique _UID.

  This file is intended to be included from a DSDT DefinitionBlock.
  A GMAC instance is enabled by setting K3_GMACx_STA to 0x0F.

  A scheme-specific DSDT may override the following per-GMAC parameters
  before including this file:

    K3_GMACx_STA
    K3_GMACx_PHY_SELECT
    K3_GMACx_PHY_ADDR
    K3_GMACx_PHY_RESET_GPIO
    K3_GMACx_PHY_RESET_ACTIVE_LOW
    K3_GMACx_PHY_RESET_PRE_DELAY_MS
    K3_GMACx_PHY_RESET_ASSERT_DELAY_MS
    K3_GMACx_PHY_RESET_POST_DELAY_MS
    K3_GMACx_MAX_SPEED
    K3_GMACx_TX_FIFO_SIZE
    K3_GMACx_TX_CLK_FROM_SOC
    K3_GMACx_LPI_IRQ_ENABLE
    K3_GMACx_WAKE_IRQ_ENABLE
    K3_GMACx_PHY_CLK_DISABLE
    K3_GMACx_PTP_CLK_FROM_PLL
    K3_GMACx_RX_PHASE
    K3_GMACx_TX_PHASE

  All other platform and Synopsys MTL/AXI/DMA settings are fixed.
  If different fixed settings are required, provide a complete
  scheme-specific GMAC ASL implementation instead of overriding this file.

  Default configuration:
    STA               = 0x00
    PHY_SELECT        = RGMII
    PHY_ADDR          = 0x0
    PHY_RESET_GPIO    = not configured
    PHY_RESET_ACTIVE_LOW = 1
    PHY_RESET_DELAY   = 0 / 20 / 100 ms
    MAX_SPEED         = 1000
    TX_FIFO_SIZE      = 8192 (GMAC0-GMAC2), 4096 (GMAC3)
    TX_CLK_FROM_SOC   = 0
    LPI_IRQ_ENABLE    = 0
    WAKE_IRQ_ENABLE   = 0
    PHY_CLK_DISABLE   = 1
    PTP_CLK_FROM_PLL  = 0
    RX_PHASE          = 0
    TX_PHASE          = 0

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

//
// Common ACPI identifiers and K3 GMAC platform constants
//
#define K3_GMAC_HID                              "SPMT0008"
#define K3_GMAC_DEVICE_PROPERTIES_UUID           "daffd814-6eba-4d8c-8a91-bc9bbf4aa301"
#define K3_GMAC_BUFFER_PROPERTIES_UUID           "edb12dd0-363d-4085-a3d2-49522ca160c4"
#define K3_GMAC_HIERARCHICAL_DATA_UUID           "dbb8e3e6-5886-4ba6-8795-1319f52a966b"

#define K3_GMAC_MANAGED_MODE                     "auto"
#define K3_GMAC_CORE_COMPATIBLE                  "snps,dwmac-5.10a"
#define K3_GMAC_MAIN_CLK_RATE                    307200000
#define K3_GMAC_PTP_CLK_RATE                     24000000
#define K3_GMAC_AXI_WR_OSR_LIMIT                 0x0F
#define K3_GMAC_AXI_RD_OSR_LIMIT                 0x0F
#define K3_GMAC_MMIO_SIZE                        0x00002000
#define K3_GMAC_PLATFORM_REG_SIZE                0x00000008

//
// External PHY reset.
//
#define K3_GMAC_PHY_RESET_GPIO_INVALID            0xFFFFFFFF

#define K3_GMAC_ACPI_D0                          0
#define K3_GMAC_WOL_DSTATE                       K3_GMAC_ACPI_D0
#define K3_GMAC_S3_SHALLOWEST_DSTATE             K3_GMAC_ACPI_D0


#define K3_GMAC_FIELD_PREP(Value, Mask, Shift)    (((Value) & (Mask)) << (Shift))
//
// CTRL register (offset 0x0)
//
/*
 * Bit     Field                       Description
 * 0       BUS_CLK_ENABLE              1: enable GMAC bus clock
 * 1       RESET_RELEASE               1: release GMAC reset
 * 4:3     PHY_SELECT                  PHY interface mode
 *                                       0: RMII
 *                                       1: RGMII
 *                                       3: MII
 * 6       RMII_REFCLK_PHASE_SELECT    RMII reference clock phase select
 * 7       RX_REFCLK_PHASE_SELECT      RX reference clock phase select
 * 8       TX_CLK_FROM_SOC             TX clock source select
 * 9       LPI_IRQ_ENABLE              LPI interrupt enable
 * 12      WAKE_IRQ_ENABLE             Wake interrupt enable
 * 14      PHY_CLK_DISABLE             1: disable PHY clock
 * 15      PTP_CLK_FROM_PLL            PTP clock source select
 */
#define K3_GMAC_CTRL_BUS_CLK_ENABLE_SHIFT         0
#define K3_GMAC_CTRL_BUS_CLK_ENABLE_MASK          0x1
#define K3_GMAC_CTRL_RESET_RELEASE_SHIFT          1
#define K3_GMAC_CTRL_RESET_RELEASE_MASK           0x1
#define K3_GMAC_CTRL_PHY_SELECT_SHIFT             3
#define K3_GMAC_CTRL_PHY_SELECT_MASK              0x3
#define K3_GMAC_CTRL_RMII_REFCLK_PHASE_SHIFT      6
#define K3_GMAC_CTRL_RMII_REFCLK_PHASE_MASK       0x1
#define K3_GMAC_CTRL_RX_REFCLK_PHASE_SHIFT        7
#define K3_GMAC_CTRL_RX_REFCLK_PHASE_MASK         0x1
#define K3_GMAC_CTRL_TX_CLK_FROM_SOC_SHIFT        8
#define K3_GMAC_CTRL_TX_CLK_FROM_SOC_MASK         0x1
#define K3_GMAC_CTRL_LPI_IRQ_ENABLE_SHIFT         9
#define K3_GMAC_CTRL_LPI_IRQ_ENABLE_MASK          0x1
#define K3_GMAC_CTRL_WAKE_IRQ_ENABLE_SHIFT        12
#define K3_GMAC_CTRL_WAKE_IRQ_ENABLE_MASK         0x1
#define K3_GMAC_CTRL_PHY_CLK_DISABLE_SHIFT        14
#define K3_GMAC_CTRL_PHY_CLK_DISABLE_MASK         0x1
#define K3_GMAC_CTRL_PTP_CLK_FROM_PLL_SHIFT       15
#define K3_GMAC_CTRL_PTP_CLK_FROM_PLL_MASK        0x1
//
// DLINE register (offset 0x4)
//
/*
 * Bit     Field
 * 0       RX_ENABLE                   RX delay line enable
 * 5:4     RX_STEP                     RX delay step
 * 15:8    RX_PHASE                    RX delay phase
 * 16      TX_ENABLE                   TX delay line enable
 * 21:20   TX_STEP                     TX delay step
 * 31:24   TX_PHASE                    TX delay phase
 */
#define K3_GMAC_DLINE_RX_ENABLE_SHIFT             0
#define K3_GMAC_DLINE_RX_ENABLE_MASK              0x1
#define K3_GMAC_DLINE_RX_STEP_SHIFT               4
#define K3_GMAC_DLINE_RX_STEP_MASK                0x3
#define K3_GMAC_DLINE_RX_PHASE_SHIFT              8
#define K3_GMAC_DLINE_RX_PHASE_MASK               0xFF
#define K3_GMAC_DLINE_TX_ENABLE_SHIFT             16
#define K3_GMAC_DLINE_TX_ENABLE_MASK              0x1
#define K3_GMAC_DLINE_TX_STEP_SHIFT               20
#define K3_GMAC_DLINE_TX_STEP_MASK                0x3
#define K3_GMAC_DLINE_TX_PHASE_SHIFT              24
#define K3_GMAC_DLINE_TX_PHASE_MASK               0xFF

#define K3_GMAC_CTRL_BUS_CLK_ENABLE               \
    K3_GMAC_FIELD_PREP (                          \
        1,                                        \
        K3_GMAC_CTRL_BUS_CLK_ENABLE_MASK,         \
        K3_GMAC_CTRL_BUS_CLK_ENABLE_SHIFT         \
        )

#define K3_GMAC_CTRL_RESET_RELEASE                \
    K3_GMAC_FIELD_PREP (                          \
        1,                                        \
        K3_GMAC_CTRL_RESET_RELEASE_MASK,          \
        K3_GMAC_CTRL_RESET_RELEASE_SHIFT          \
        )

#define K3_GMAC_CTRL_TX_CLK_FROM_SOC              \
    K3_GMAC_FIELD_PREP (                          \
        1,                                        \
        K3_GMAC_CTRL_TX_CLK_FROM_SOC_MASK,        \
        K3_GMAC_CTRL_TX_CLK_FROM_SOC_SHIFT        \
        )

#define K3_GMAC_CTRL_PHY_CLK_DISABLE              \
    K3_GMAC_FIELD_PREP (                          \
        1,                                        \
        K3_GMAC_CTRL_PHY_CLK_DISABLE_MASK,        \
        K3_GMAC_CTRL_PHY_CLK_DISABLE_SHIFT        \
        )

#define K3_GMAC_BUILD_CTRL(                       \
    PhySelect,                                    \
    RmiiRefclkPhaseSelect,                        \
    RxRefclkPhaseSelect,                          \
    TxClkFromSoc,                                 \
    LpiIrqEnable,                                 \
    WakeIrqEnable,                                \
    PhyClkDisable,                                \
    PtpClkFromPll                                 \
    )                                             \
  (K3_GMAC_CTRL_BUS_CLK_ENABLE                    \
   | K3_GMAC_CTRL_RESET_RELEASE                   \
   | K3_GMAC_FIELD_PREP (                         \
       PhySelect,                                 \
       K3_GMAC_CTRL_PHY_SELECT_MASK,              \
       K3_GMAC_CTRL_PHY_SELECT_SHIFT              \
       )                                          \
   | K3_GMAC_FIELD_PREP (                         \
       RmiiRefclkPhaseSelect,                     \
       K3_GMAC_CTRL_RMII_REFCLK_PHASE_MASK,       \
       K3_GMAC_CTRL_RMII_REFCLK_PHASE_SHIFT       \
       )                                          \
   | K3_GMAC_FIELD_PREP (                         \
       RxRefclkPhaseSelect,                       \
       K3_GMAC_CTRL_RX_REFCLK_PHASE_MASK,         \
       K3_GMAC_CTRL_RX_REFCLK_PHASE_SHIFT         \
       )                                          \
   | K3_GMAC_FIELD_PREP (                         \
       TxClkFromSoc,                              \
       K3_GMAC_CTRL_TX_CLK_FROM_SOC_MASK,         \
       K3_GMAC_CTRL_TX_CLK_FROM_SOC_SHIFT         \
       )                                          \
   | K3_GMAC_FIELD_PREP (                         \
       LpiIrqEnable,                              \
       K3_GMAC_CTRL_LPI_IRQ_ENABLE_MASK,          \
       K3_GMAC_CTRL_LPI_IRQ_ENABLE_SHIFT          \
       )                                          \
   | K3_GMAC_FIELD_PREP (                         \
       WakeIrqEnable,                             \
       K3_GMAC_CTRL_WAKE_IRQ_ENABLE_MASK,         \
       K3_GMAC_CTRL_WAKE_IRQ_ENABLE_SHIFT         \
       )                                          \
   | K3_GMAC_FIELD_PREP (                         \
       PhyClkDisable,                             \
       K3_GMAC_CTRL_PHY_CLK_DISABLE_MASK,         \
       K3_GMAC_CTRL_PHY_CLK_DISABLE_SHIFT         \
       )                                          \
   | K3_GMAC_FIELD_PREP (                         \
       PtpClkFromPll,                             \
       K3_GMAC_CTRL_PTP_CLK_FROM_PLL_MASK,        \
       K3_GMAC_CTRL_PTP_CLK_FROM_PLL_SHIFT        \
       ))

#define K3_GMAC_BUILD_DLINE(                      \
    RxEnable,                                     \
    RxStep,                                       \
    RxPhase,                                      \
    TxEnable,                                     \
    TxStep,                                       \
    TxPhase                                       \
    )                                             \
  (K3_GMAC_FIELD_PREP (                           \
       RxEnable,                                  \
       K3_GMAC_DLINE_RX_ENABLE_MASK,              \
       K3_GMAC_DLINE_RX_ENABLE_SHIFT              \
       )                                          \
   | K3_GMAC_FIELD_PREP (                         \
       RxStep,                                    \
       K3_GMAC_DLINE_RX_STEP_MASK,                \
       K3_GMAC_DLINE_RX_STEP_SHIFT                \
       )                                          \
   | K3_GMAC_FIELD_PREP (                         \
       RxPhase,                                   \
       K3_GMAC_DLINE_RX_PHASE_MASK,               \
       K3_GMAC_DLINE_RX_PHASE_SHIFT               \
       )                                          \
   | K3_GMAC_FIELD_PREP (                         \
       TxEnable,                                  \
       K3_GMAC_DLINE_TX_ENABLE_MASK,              \
       K3_GMAC_DLINE_TX_ENABLE_SHIFT              \
       )                                          \
   | K3_GMAC_FIELD_PREP (                         \
       TxStep,                                    \
       K3_GMAC_DLINE_TX_STEP_MASK,                \
       K3_GMAC_DLINE_TX_STEP_SHIFT                \
       )                                          \
   | K3_GMAC_FIELD_PREP (                         \
       TxPhase,                                   \
       K3_GMAC_DLINE_TX_PHASE_MASK,               \
       K3_GMAC_DLINE_TX_PHASE_SHIFT               \
       ))

//
// PHY interface encodings.
//
#define K3_GMAC_IF_RMII                           0x0
#define K3_GMAC_IF_RGMII                          0x1
#define K3_GMAC_IF_MII                            0x3

//
// GMAC0 configuration
//
#ifndef K3_GMAC0_STA
#define K3_GMAC0_STA                            0x00
#endif
#define K3_GMAC0_MMIO_BASE                      0xCAC80000
#define K3_GMAC0_MAIN_IRQ                       131
#define K3_GMAC0_WAKE_IRQ                       276
#define K3_GMAC0_PLATFORM_REG_BASE              0xD4282BE4

#ifndef K3_GMAC0_PHY_SELECT
#define K3_GMAC0_PHY_SELECT                     K3_GMAC_IF_RGMII
#endif
#ifndef K3_GMAC0_PHY_ADDR
#define K3_GMAC0_PHY_ADDR                       0x0
#endif
#ifndef K3_GMAC0_PHY_RESET_GPIO
#define K3_GMAC0_PHY_RESET_GPIO                 K3_GMAC_PHY_RESET_GPIO_INVALID
#endif
#ifndef K3_GMAC0_PHY_RESET_ACTIVE_LOW
#define K3_GMAC0_PHY_RESET_ACTIVE_LOW           1
#endif
#ifndef K3_GMAC0_PHY_RESET_PRE_DELAY_MS
#define K3_GMAC0_PHY_RESET_PRE_DELAY_MS         0
#endif
#ifndef K3_GMAC0_PHY_RESET_ASSERT_DELAY_MS
#define K3_GMAC0_PHY_RESET_ASSERT_DELAY_MS      20
#endif
#ifndef K3_GMAC0_PHY_RESET_POST_DELAY_MS
#define K3_GMAC0_PHY_RESET_POST_DELAY_MS        100
#endif

#if K3_GMAC0_PHY_RESET_ACTIVE_LOW
#define K3_GMAC0_PHY_RESET_ASSERT_LEVEL         0
#define K3_GMAC0_PHY_RESET_DEASSERT_LEVEL       1
#else
#define K3_GMAC0_PHY_RESET_ASSERT_LEVEL         1
#define K3_GMAC0_PHY_RESET_DEASSERT_LEVEL       0
#endif
#ifndef K3_GMAC0_MAX_SPEED
#define K3_GMAC0_MAX_SPEED                      1000
#endif
#ifndef K3_GMAC0_TX_FIFO_SIZE
#define K3_GMAC0_TX_FIFO_SIZE                   8192
#endif
#define K3_GMAC0_RX_FIFO_SIZE                   8192
#define K3_GMAC0_MTL_QUEUES                     2

#if K3_GMAC0_PHY_SELECT == K3_GMAC_IF_RMII
#define K3_GMAC0_PHY_MODE                       "rmii"
#elif K3_GMAC0_PHY_SELECT == K3_GMAC_IF_RGMII
#define K3_GMAC0_PHY_MODE                       "rgmii"
#elif K3_GMAC0_PHY_SELECT == K3_GMAC_IF_MII
#define K3_GMAC0_PHY_MODE                       "mii"
#else
#error Unsupported K3_GMAC0_PHY_SELECT value
#endif

#define K3_GMAC0_RMII_REFCLK_PHASE_SELECT       0
#define K3_GMAC0_RX_REFCLK_PHASE_SELECT         0
#ifndef K3_GMAC0_TX_CLK_FROM_SOC
#define K3_GMAC0_TX_CLK_FROM_SOC                0
#endif
#ifndef K3_GMAC0_LPI_IRQ_ENABLE
#define K3_GMAC0_LPI_IRQ_ENABLE                 0
#endif
#ifndef K3_GMAC0_WAKE_IRQ_ENABLE
#define K3_GMAC0_WAKE_IRQ_ENABLE                0
#endif
#ifndef K3_GMAC0_PHY_CLK_DISABLE
#define K3_GMAC0_PHY_CLK_DISABLE                1
#endif
#ifndef K3_GMAC0_PTP_CLK_FROM_PLL
#define K3_GMAC0_PTP_CLK_FROM_PLL               0
#endif

#define K3_GMAC0_RX_DLINE_ENABLE                1
#define K3_GMAC0_RX_DLINE_STEP                  0
#ifndef K3_GMAC0_RX_PHASE
#define K3_GMAC0_RX_PHASE                       0
#endif
#define K3_GMAC0_TX_DLINE_ENABLE                1
#define K3_GMAC0_TX_DLINE_STEP                  0
#ifndef K3_GMAC0_TX_PHASE
#define K3_GMAC0_TX_PHASE                       0
#endif

#define K3_GMAC0_CTRL_VALUE                     \
  K3_GMAC_BUILD_CTRL (                          \
    K3_GMAC0_PHY_SELECT,                        \
    K3_GMAC0_RMII_REFCLK_PHASE_SELECT,          \
    K3_GMAC0_RX_REFCLK_PHASE_SELECT,            \
    K3_GMAC0_TX_CLK_FROM_SOC,                   \
    K3_GMAC0_LPI_IRQ_ENABLE,                    \
    K3_GMAC0_WAKE_IRQ_ENABLE,                   \
    K3_GMAC0_PHY_CLK_DISABLE,                   \
    K3_GMAC0_PTP_CLK_FROM_PLL                   \
    )

#define K3_GMAC0_DLINE_VALUE                    \
  K3_GMAC_BUILD_DLINE (                         \
    K3_GMAC0_RX_DLINE_ENABLE,                   \
    K3_GMAC0_RX_DLINE_STEP,                     \
    K3_GMAC0_RX_PHASE,                          \
    K3_GMAC0_TX_DLINE_ENABLE,                   \
    K3_GMAC0_TX_DLINE_STEP,                     \
    K3_GMAC0_TX_PHASE                           \
    )

//
// GMAC1 configuration
//
#ifndef K3_GMAC1_STA
#define K3_GMAC1_STA                            0x00
#endif
#define K3_GMAC1_MMIO_BASE                      0xCAC82000
#define K3_GMAC1_MAIN_IRQ                       133
#define K3_GMAC1_WAKE_IRQ                       277
#define K3_GMAC1_PLATFORM_REG_BASE              0xD4282BEC

#ifndef K3_GMAC1_PHY_SELECT
#define K3_GMAC1_PHY_SELECT                     K3_GMAC_IF_RGMII
#endif
#ifndef K3_GMAC1_PHY_ADDR
#define K3_GMAC1_PHY_ADDR                       0x0
#endif
#ifndef K3_GMAC1_PHY_RESET_GPIO
#define K3_GMAC1_PHY_RESET_GPIO                 K3_GMAC_PHY_RESET_GPIO_INVALID
#endif
#ifndef K3_GMAC1_PHY_RESET_ACTIVE_LOW
#define K3_GMAC1_PHY_RESET_ACTIVE_LOW           1
#endif
#ifndef K3_GMAC1_PHY_RESET_PRE_DELAY_MS
#define K3_GMAC1_PHY_RESET_PRE_DELAY_MS         0
#endif
#ifndef K3_GMAC1_PHY_RESET_ASSERT_DELAY_MS
#define K3_GMAC1_PHY_RESET_ASSERT_DELAY_MS      20
#endif
#ifndef K3_GMAC1_PHY_RESET_POST_DELAY_MS
#define K3_GMAC1_PHY_RESET_POST_DELAY_MS        100
#endif

#if K3_GMAC1_PHY_RESET_ACTIVE_LOW
#define K3_GMAC1_PHY_RESET_ASSERT_LEVEL         0
#define K3_GMAC1_PHY_RESET_DEASSERT_LEVEL       1
#else
#define K3_GMAC1_PHY_RESET_ASSERT_LEVEL         1
#define K3_GMAC1_PHY_RESET_DEASSERT_LEVEL       0
#endif
#ifndef K3_GMAC1_MAX_SPEED
#define K3_GMAC1_MAX_SPEED                      1000
#endif
#ifndef K3_GMAC1_TX_FIFO_SIZE
#define K3_GMAC1_TX_FIFO_SIZE                   8192
#endif
#define K3_GMAC1_RX_FIFO_SIZE                   8192
#define K3_GMAC1_MTL_QUEUES                     2

#if K3_GMAC1_PHY_SELECT == K3_GMAC_IF_RMII
#define K3_GMAC1_PHY_MODE                       "rmii"
#elif K3_GMAC1_PHY_SELECT == K3_GMAC_IF_RGMII
#define K3_GMAC1_PHY_MODE                       "rgmii"
#elif K3_GMAC1_PHY_SELECT == K3_GMAC_IF_MII
#define K3_GMAC1_PHY_MODE                       "mii"
#else
#error Unsupported K3_GMAC1_PHY_SELECT value
#endif

#define K3_GMAC1_RMII_REFCLK_PHASE_SELECT       0
#define K3_GMAC1_RX_REFCLK_PHASE_SELECT         0
#ifndef K3_GMAC1_TX_CLK_FROM_SOC
#define K3_GMAC1_TX_CLK_FROM_SOC                0
#endif
#ifndef K3_GMAC1_LPI_IRQ_ENABLE
#define K3_GMAC1_LPI_IRQ_ENABLE                 0
#endif
#ifndef K3_GMAC1_WAKE_IRQ_ENABLE
#define K3_GMAC1_WAKE_IRQ_ENABLE                0
#endif
#ifndef K3_GMAC1_PHY_CLK_DISABLE
#define K3_GMAC1_PHY_CLK_DISABLE                1
#endif
#ifndef K3_GMAC1_PTP_CLK_FROM_PLL
#define K3_GMAC1_PTP_CLK_FROM_PLL               0
#endif

#define K3_GMAC1_RX_DLINE_ENABLE                1
#define K3_GMAC1_RX_DLINE_STEP                  0
#ifndef K3_GMAC1_RX_PHASE
#define K3_GMAC1_RX_PHASE                       0
#endif
#define K3_GMAC1_TX_DLINE_ENABLE                1
#define K3_GMAC1_TX_DLINE_STEP                  0
#ifndef K3_GMAC1_TX_PHASE
#define K3_GMAC1_TX_PHASE                       0
#endif

#define K3_GMAC1_CTRL_VALUE                     \
  K3_GMAC_BUILD_CTRL (                          \
    K3_GMAC1_PHY_SELECT,                        \
    K3_GMAC1_RMII_REFCLK_PHASE_SELECT,          \
    K3_GMAC1_RX_REFCLK_PHASE_SELECT,            \
    K3_GMAC1_TX_CLK_FROM_SOC,                   \
    K3_GMAC1_LPI_IRQ_ENABLE,                    \
    K3_GMAC1_WAKE_IRQ_ENABLE,                   \
    K3_GMAC1_PHY_CLK_DISABLE,                   \
    K3_GMAC1_PTP_CLK_FROM_PLL                   \
    )

#define K3_GMAC1_DLINE_VALUE                    \
  K3_GMAC_BUILD_DLINE (                         \
    K3_GMAC1_RX_DLINE_ENABLE,                   \
    K3_GMAC1_RX_DLINE_STEP,                     \
    K3_GMAC1_RX_PHASE,                          \
    K3_GMAC1_TX_DLINE_ENABLE,                   \
    K3_GMAC1_TX_DLINE_STEP,                     \
    K3_GMAC1_TX_PHASE                           \
    )

//
// GMAC2 configuration
//
#ifndef K3_GMAC2_STA
#define K3_GMAC2_STA                            0x00
#endif
#define K3_GMAC2_MMIO_BASE                      0xCAC8E000
#define K3_GMAC2_MAIN_IRQ                       130
#define K3_GMAC2_WAKE_IRQ                       278
#define K3_GMAC2_PLATFORM_REG_BASE              0xD4282A48

#ifndef K3_GMAC2_PHY_SELECT
#define K3_GMAC2_PHY_SELECT                     K3_GMAC_IF_RGMII
#endif
#ifndef K3_GMAC2_PHY_ADDR
#define K3_GMAC2_PHY_ADDR                       0x0
#endif
#ifndef K3_GMAC2_PHY_RESET_GPIO
#define K3_GMAC2_PHY_RESET_GPIO                 K3_GMAC_PHY_RESET_GPIO_INVALID
#endif
#ifndef K3_GMAC2_PHY_RESET_ACTIVE_LOW
#define K3_GMAC2_PHY_RESET_ACTIVE_LOW           1
#endif
#ifndef K3_GMAC2_PHY_RESET_PRE_DELAY_MS
#define K3_GMAC2_PHY_RESET_PRE_DELAY_MS         0
#endif
#ifndef K3_GMAC2_PHY_RESET_ASSERT_DELAY_MS
#define K3_GMAC2_PHY_RESET_ASSERT_DELAY_MS      20
#endif
#ifndef K3_GMAC2_PHY_RESET_POST_DELAY_MS
#define K3_GMAC2_PHY_RESET_POST_DELAY_MS        100
#endif

#if K3_GMAC2_PHY_RESET_ACTIVE_LOW
#define K3_GMAC2_PHY_RESET_ASSERT_LEVEL         0
#define K3_GMAC2_PHY_RESET_DEASSERT_LEVEL       1
#else
#define K3_GMAC2_PHY_RESET_ASSERT_LEVEL         1
#define K3_GMAC2_PHY_RESET_DEASSERT_LEVEL       0
#endif
#ifndef K3_GMAC2_MAX_SPEED
#define K3_GMAC2_MAX_SPEED                      1000
#endif
#ifndef K3_GMAC2_TX_FIFO_SIZE
#define K3_GMAC2_TX_FIFO_SIZE                   8192
#endif
#define K3_GMAC2_RX_FIFO_SIZE                   8192
#define K3_GMAC2_MTL_QUEUES                     2

#if K3_GMAC2_PHY_SELECT == K3_GMAC_IF_RMII
#define K3_GMAC2_PHY_MODE                       "rmii"
#elif K3_GMAC2_PHY_SELECT == K3_GMAC_IF_RGMII
#define K3_GMAC2_PHY_MODE                       "rgmii"
#elif K3_GMAC2_PHY_SELECT == K3_GMAC_IF_MII
#define K3_GMAC2_PHY_MODE                       "mii"
#else
#error Unsupported K3_GMAC2_PHY_SELECT value
#endif

#define K3_GMAC2_RMII_REFCLK_PHASE_SELECT       0
#define K3_GMAC2_RX_REFCLK_PHASE_SELECT         0
#ifndef K3_GMAC2_TX_CLK_FROM_SOC
#define K3_GMAC2_TX_CLK_FROM_SOC                0
#endif
#ifndef K3_GMAC2_LPI_IRQ_ENABLE
#define K3_GMAC2_LPI_IRQ_ENABLE                 0
#endif
#ifndef K3_GMAC2_WAKE_IRQ_ENABLE
#define K3_GMAC2_WAKE_IRQ_ENABLE                0
#endif
#ifndef K3_GMAC2_PHY_CLK_DISABLE
#define K3_GMAC2_PHY_CLK_DISABLE                1
#endif
#ifndef K3_GMAC2_PTP_CLK_FROM_PLL
#define K3_GMAC2_PTP_CLK_FROM_PLL               0
#endif

#define K3_GMAC2_RX_DLINE_ENABLE                1
#define K3_GMAC2_RX_DLINE_STEP                  0
#ifndef K3_GMAC2_RX_PHASE
#define K3_GMAC2_RX_PHASE                       0
#endif
#define K3_GMAC2_TX_DLINE_ENABLE                1
#define K3_GMAC2_TX_DLINE_STEP                  0
#ifndef K3_GMAC2_TX_PHASE
#define K3_GMAC2_TX_PHASE                       0
#endif

#define K3_GMAC2_CTRL_VALUE                     \
  K3_GMAC_BUILD_CTRL (                          \
    K3_GMAC2_PHY_SELECT,                        \
    K3_GMAC2_RMII_REFCLK_PHASE_SELECT,          \
    K3_GMAC2_RX_REFCLK_PHASE_SELECT,            \
    K3_GMAC2_TX_CLK_FROM_SOC,                   \
    K3_GMAC2_LPI_IRQ_ENABLE,                    \
    K3_GMAC2_WAKE_IRQ_ENABLE,                   \
    K3_GMAC2_PHY_CLK_DISABLE,                   \
    K3_GMAC2_PTP_CLK_FROM_PLL                   \
    )

#define K3_GMAC2_DLINE_VALUE                    \
  K3_GMAC_BUILD_DLINE (                         \
    K3_GMAC2_RX_DLINE_ENABLE,                   \
    K3_GMAC2_RX_DLINE_STEP,                     \
    K3_GMAC2_RX_PHASE,                          \
    K3_GMAC2_TX_DLINE_ENABLE,                   \
    K3_GMAC2_TX_DLINE_STEP,                     \
    K3_GMAC2_TX_PHASE                           \
    )

//
// GMAC3 configuration
//
#ifndef K3_GMAC3_STA
#define K3_GMAC3_STA                            0x00
#endif
#define K3_GMAC3_MMIO_BASE                      0xA0000000
#define K3_GMAC3_MAIN_IRQ                       237
#define K3_GMAC3_WAKE_IRQ                       236
#define K3_GMAC3_PLATFORM_REG_BASE              0xC08800E4

#ifndef K3_GMAC3_PHY_SELECT
#define K3_GMAC3_PHY_SELECT                     K3_GMAC_IF_RGMII
#endif
#ifndef K3_GMAC3_PHY_ADDR
#define K3_GMAC3_PHY_ADDR                       0x0
#endif
#ifndef K3_GMAC3_PHY_RESET_GPIO
#define K3_GMAC3_PHY_RESET_GPIO                 K3_GMAC_PHY_RESET_GPIO_INVALID
#endif
#ifndef K3_GMAC3_PHY_RESET_ACTIVE_LOW
#define K3_GMAC3_PHY_RESET_ACTIVE_LOW           1
#endif
#ifndef K3_GMAC3_PHY_RESET_PRE_DELAY_MS
#define K3_GMAC3_PHY_RESET_PRE_DELAY_MS         0
#endif
#ifndef K3_GMAC3_PHY_RESET_ASSERT_DELAY_MS
#define K3_GMAC3_PHY_RESET_ASSERT_DELAY_MS      20
#endif
#ifndef K3_GMAC3_PHY_RESET_POST_DELAY_MS
#define K3_GMAC3_PHY_RESET_POST_DELAY_MS        100
#endif

#if K3_GMAC3_PHY_RESET_ACTIVE_LOW
#define K3_GMAC3_PHY_RESET_ASSERT_LEVEL         0
#define K3_GMAC3_PHY_RESET_DEASSERT_LEVEL       1
#else
#define K3_GMAC3_PHY_RESET_ASSERT_LEVEL         1
#define K3_GMAC3_PHY_RESET_DEASSERT_LEVEL       0
#endif
#ifndef K3_GMAC3_MAX_SPEED
#define K3_GMAC3_MAX_SPEED                      1000
#endif
#ifndef K3_GMAC3_TX_FIFO_SIZE
#define K3_GMAC3_TX_FIFO_SIZE                   4096
#endif
#define K3_GMAC3_RX_FIFO_SIZE                   4096

#if K3_GMAC3_PHY_SELECT == K3_GMAC_IF_RMII
#define K3_GMAC3_PHY_MODE                       "rmii"
#elif K3_GMAC3_PHY_SELECT == K3_GMAC_IF_RGMII
#define K3_GMAC3_PHY_MODE                       "rgmii"
#elif K3_GMAC3_PHY_SELECT == K3_GMAC_IF_MII
#define K3_GMAC3_PHY_MODE                       "mii"
#else
#error Unsupported K3_GMAC3_PHY_SELECT value
#endif

#define K3_GMAC3_RMII_REFCLK_PHASE_SELECT       0
#define K3_GMAC3_RX_REFCLK_PHASE_SELECT         0
#ifndef K3_GMAC3_TX_CLK_FROM_SOC
#define K3_GMAC3_TX_CLK_FROM_SOC                0
#endif
#ifndef K3_GMAC3_LPI_IRQ_ENABLE
#define K3_GMAC3_LPI_IRQ_ENABLE                 0
#endif
#ifndef K3_GMAC3_WAKE_IRQ_ENABLE
#define K3_GMAC3_WAKE_IRQ_ENABLE                0
#endif
#ifndef K3_GMAC3_PHY_CLK_DISABLE
#define K3_GMAC3_PHY_CLK_DISABLE                1
#endif
#ifndef K3_GMAC3_PTP_CLK_FROM_PLL
#define K3_GMAC3_PTP_CLK_FROM_PLL               0
#endif

#define K3_GMAC3_RX_DLINE_ENABLE                1
#define K3_GMAC3_RX_DLINE_STEP                  0
#ifndef K3_GMAC3_RX_PHASE
#define K3_GMAC3_RX_PHASE                       0
#endif
#define K3_GMAC3_TX_DLINE_ENABLE                1
#define K3_GMAC3_TX_DLINE_STEP                  0
#ifndef K3_GMAC3_TX_PHASE
#define K3_GMAC3_TX_PHASE                       0
#endif

#define K3_GMAC3_CTRL_VALUE                     \
  K3_GMAC_BUILD_CTRL (                          \
    K3_GMAC3_PHY_SELECT,                        \
    K3_GMAC3_RMII_REFCLK_PHASE_SELECT,          \
    K3_GMAC3_RX_REFCLK_PHASE_SELECT,            \
    K3_GMAC3_TX_CLK_FROM_SOC,                   \
    K3_GMAC3_LPI_IRQ_ENABLE,                    \
    K3_GMAC3_WAKE_IRQ_ENABLE,                   \
    K3_GMAC3_PHY_CLK_DISABLE,                   \
    K3_GMAC3_PTP_CLK_FROM_PLL                   \
    )

#define K3_GMAC3_DLINE_VALUE                    \
  K3_GMAC_BUILD_DLINE (                         \
    K3_GMAC3_RX_DLINE_ENABLE,                   \
    K3_GMAC3_RX_DLINE_STEP,                     \
    K3_GMAC3_RX_PHASE,                          \
    K3_GMAC3_TX_DLINE_ENABLE,                   \
    K3_GMAC3_TX_DLINE_STEP,                     \
    K3_GMAC3_TX_PHASE                           \
    )

Scope (_SB)
{
    Device (ETH0)
    {
        Name (_HID, K3_GMAC_HID)
        Name (_UID, 0)
        Name (_STA, K3_GMAC0_STA)
        Name (_CCA, Zero)

        Method (_PR0, 0, Serialized)
        {
            Return (\_SB.CCU0.CKPR ("ETH0"))
        }

        Name (MAC0, Buffer (6)
        {
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00
        })

        Name (_CRS, ResourceTemplate ()
        {
            Memory32Fixed (
                ReadWrite,
                K3_GMAC0_MMIO_BASE,
                K3_GMAC_MMIO_SIZE
            )

            // GMAC main interrupt.
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive)
            {
                K3_GMAC0_MAIN_IRQ
            }

            // GMAC wakeup interrupt.
            Interrupt (ResourceConsumer, Level, ActiveHigh, ExclusiveAndWake)
            {
                K3_GMAC0_WAKE_IRQ
            }
        })

        Name (_DSD, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                // Generic Ethernet device properties.
                Package (2) { "snps,core-version", K3_GMAC_CORE_COMPATIBLE },
                Package (2) { "phy-mode", K3_GMAC0_PHY_MODE },
                Package (2) { "managed", K3_GMAC_MANAGED_MODE },
                Package (2) { "max-speed", K3_GMAC0_MAX_SPEED },
                Package (2) { "clock-frequency", K3_GMAC_MAIN_CLK_RATE },
                Package (2) { "ptp-clock-frequency", K3_GMAC_PTP_CLK_RATE },
                Package (2) { "tx-fifo-depth", K3_GMAC0_TX_FIFO_SIZE },
                Package (2) { "rx-fifo-depth", K3_GMAC0_RX_FIFO_SIZE },

                // Spacemit platform capabilities consumed by the glue driver.
#if K3_GMAC0_TX_CLK_FROM_SOC
                Package (2) { "spacemit,tx-clk-from-soc", One },
#endif
#if K3_GMAC0_WAKE_IRQ_ENABLE
                Package (2) { "spacemit,wake-irq-enable", One },
#endif

                // Synopsys controller capabilities and DMA defaults.
                Package (2) { "snps,tso", One },
                Package (2) { "snps,force_sf_dma_mode", One },

                // AXI configuration matching the existing K3 setup.
                Package (2) { "snps,wr_osr_lmt", K3_GMAC_AXI_WR_OSR_LIMIT },
                Package (2) { "snps,rd_osr_lmt", K3_GMAC_AXI_RD_OSR_LIMIT },
                Package (2)
                {
                    "snps,blen",
                    Package () { 256, 128, 64, 32, 16, 0, 0 }
                },

                Package (2) { "snps,phy-addr", K3_GMAC0_PHY_ADDR }
            },

            ToUUID (K3_GMAC_BUFFER_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "local-mac-address", "MAC0" }
            },

            ToUUID (K3_GMAC_HIERARCHICAL_DATA_UUID),
            Package ()
            {
                Package (2) { "snps,mtl-rx-config", "MRX0" },
                Package (2) { "snps,mtl-tx-config", "MTX0" }
            }
        })

        Name (MRX0, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "snps,rx-queues-to-use", K3_GMAC0_MTL_QUEUES }
            },

            ToUUID (K3_GMAC_HIERARCHICAL_DATA_UUID),
            Package ()
            {
                Package (2) { "queue@0", "RQ00" },
                Package (2) { "queue@1", "RQ01" }
            }
        })

        Name (RQ00, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "reg", 0 },
                Package (2) { "snps,priority", 0x0F }
            }
        })

        Name (RQ01, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "reg", 1 },
                Package (2) { "snps,priority", 0xF0 }
            }
        })

        Name (MTX0, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "snps,tx-queues-to-use", K3_GMAC0_MTL_QUEUES }
            },

            ToUUID (K3_GMAC_HIERARCHICAL_DATA_UUID),
            Package ()
            {
                Package (2) { "queue@0", "TQ00" },
                Package (2) { "queue@1", "TQ01" }
            }
        })

        Name (TQ00, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "reg", 0 }
            }
        })

        Name (TQ01, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "reg", 1 }
            }
        })

#if K3_GMAC0_STA
        OperationRegion (
            GRG0,
            SystemMemory,
            K3_GMAC0_PLATFORM_REG_BASE,
            K3_GMAC_PLATFORM_REG_SIZE
        )

        Field (GRG0, DWordAcc, NoLock, Preserve)
        {
            CTL0, 32,
            DLN0, 32
        }


        Method (_INI, 0, Serialized)
        {
            Store (K3_GMAC0_CTRL_VALUE, CTL0)
            Store (K3_GMAC0_DLINE_VALUE, DLN0)

#if K3_GMAC0_PHY_RESET_GPIO != K3_GMAC_PHY_RESET_GPIO_INVALID
            // Reset the external PHY.
            \_SB.GPWT (K3_GMAC0_PHY_RESET_GPIO, K3_GMAC0_PHY_RESET_DEASSERT_LEVEL)
            Sleep (K3_GMAC0_PHY_RESET_PRE_DELAY_MS)
            \_SB.GPWT (K3_GMAC0_PHY_RESET_GPIO, K3_GMAC0_PHY_RESET_ASSERT_LEVEL)
            Sleep (K3_GMAC0_PHY_RESET_ASSERT_DELAY_MS)
            \_SB.GPWT (K3_GMAC0_PHY_RESET_GPIO, K3_GMAC0_PHY_RESET_DEASSERT_LEVEL)
            Sleep (K3_GMAC0_PHY_RESET_POST_DELAY_MS)
#endif
        }

        Method (_PS0, 0, Serialized)
        {
            // Enable the GMAC bus clock.
            Or (CTL0, K3_GMAC_CTRL_BUS_CLK_ENABLE, CTL0)

            // Enable the optional SoC TX clock when configured.
#if K3_GMAC0_TX_CLK_FROM_SOC
            Or (CTL0, K3_GMAC_CTRL_TX_CLK_FROM_SOC, CTL0)
#endif

            // Enable the optional SoC PHY clock when configured.
#if !K3_GMAC0_PHY_CLK_DISABLE
            Not (K3_GMAC_CTRL_PHY_CLK_DISABLE, Local0)
            And (CTL0, Local0, CTL0)
#endif
        }

        Method (_PS3, 0, Serialized)
        {
            // Disable the optional SoC PHY clock when configured.
#if !K3_GMAC0_PHY_CLK_DISABLE
            Or (CTL0, K3_GMAC_CTRL_PHY_CLK_DISABLE, CTL0)
#endif

            // Disable the optional SoC TX clock when configured.
#if K3_GMAC0_TX_CLK_FROM_SOC
            Not (K3_GMAC_CTRL_TX_CLK_FROM_SOC, Local0)
            And (CTL0, Local0, CTL0)
#endif

            // Disable the GMAC bus clock last.
            Not (K3_GMAC_CTRL_BUS_CLK_ENABLE, Local0)
            And (CTL0, Local0, CTL0)
        }

        Method (_S0W, 0, NotSerialized)
        {
            Return (K3_GMAC_WOL_DSTATE)
        }

        Method (_S3D, 0, NotSerialized)
        {
            Return (K3_GMAC_S3_SHALLOWEST_DSTATE)
        }

        Method (_S3W, 0, NotSerialized)
        {
            Return (K3_GMAC_WOL_DSTATE)
        }

#endif
    }

    Device (ETH1)
    {
        Name (_HID, K3_GMAC_HID)
        Name (_UID, 1)
        Name (_STA, K3_GMAC1_STA)
        Name (_CCA, Zero)

        Method (_PR0, 0, Serialized)
        {
            Return (\_SB.CCU0.CKPR ("ETH1"))
        }

        Name (MAC1, Buffer (6)
        {
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00
        })

        Name (_CRS, ResourceTemplate ()
        {
            Memory32Fixed (
                ReadWrite,
                K3_GMAC1_MMIO_BASE,
                K3_GMAC_MMIO_SIZE
            )

            // GMAC main interrupt.
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive)
            {
                K3_GMAC1_MAIN_IRQ
            }

            // GMAC wakeup interrupt.
            Interrupt (ResourceConsumer, Level, ActiveHigh, ExclusiveAndWake)
            {
                K3_GMAC1_WAKE_IRQ
            }
        })

        Name (_DSD, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                // Generic Ethernet device properties.
                Package (2) { "snps,core-version", K3_GMAC_CORE_COMPATIBLE },
                Package (2) { "phy-mode", K3_GMAC1_PHY_MODE },
                Package (2) { "managed", K3_GMAC_MANAGED_MODE },
                Package (2) { "max-speed", K3_GMAC1_MAX_SPEED },
                Package (2) { "clock-frequency", K3_GMAC_MAIN_CLK_RATE },
                Package (2) { "ptp-clock-frequency", K3_GMAC_PTP_CLK_RATE },
                Package (2) { "tx-fifo-depth", K3_GMAC1_TX_FIFO_SIZE },
                Package (2) { "rx-fifo-depth", K3_GMAC1_RX_FIFO_SIZE },

                // Spacemit platform capabilities consumed by the glue driver.
#if K3_GMAC1_TX_CLK_FROM_SOC
                Package (2) { "spacemit,tx-clk-from-soc", One },
#endif
#if K3_GMAC1_WAKE_IRQ_ENABLE
                Package (2) { "spacemit,wake-irq-enable", One },
#endif

                // Synopsys controller capabilities and DMA defaults.
                Package (2) { "snps,tso", One },
                Package (2) { "snps,force_sf_dma_mode", One },

                // AXI configuration matching the existing K3 setup.
                Package (2) { "snps,wr_osr_lmt", K3_GMAC_AXI_WR_OSR_LIMIT },
                Package (2) { "snps,rd_osr_lmt", K3_GMAC_AXI_RD_OSR_LIMIT },
                Package (2)
                {
                    "snps,blen",
                    Package () { 256, 128, 64, 32, 16, 0, 0 }
                },

                Package (2) { "snps,phy-addr", K3_GMAC1_PHY_ADDR }
            },

            ToUUID (K3_GMAC_BUFFER_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "local-mac-address", "MAC1" }
            },

            ToUUID (K3_GMAC_HIERARCHICAL_DATA_UUID),
            Package ()
            {
                Package (2) { "snps,mtl-rx-config", "MRX1" },
                Package (2) { "snps,mtl-tx-config", "MTX1" }
            }
        })

        Name (MRX1, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "snps,rx-queues-to-use", K3_GMAC1_MTL_QUEUES }
            },

            ToUUID (K3_GMAC_HIERARCHICAL_DATA_UUID),
            Package ()
            {
                Package (2) { "queue@0", "RQ10" },
                Package (2) { "queue@1", "RQ11" }
            }
        })

        Name (RQ10, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "reg", 0 },
                Package (2) { "snps,priority", 0x0F }
            }
        })

        Name (RQ11, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "reg", 1 },
                Package (2) { "snps,priority", 0xF0 }
            }
        })

        Name (MTX1, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "snps,tx-queues-to-use", K3_GMAC1_MTL_QUEUES }
            },

            ToUUID (K3_GMAC_HIERARCHICAL_DATA_UUID),
            Package ()
            {
                Package (2) { "queue@0", "TQ10" },
                Package (2) { "queue@1", "TQ11" }
            }
        })

        Name (TQ10, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "reg", 0 }
            }
        })

        Name (TQ11, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "reg", 1 }
            }
        })

#if K3_GMAC1_STA
        OperationRegion (
            GRG1,
            SystemMemory,
            K3_GMAC1_PLATFORM_REG_BASE,
            K3_GMAC_PLATFORM_REG_SIZE
        )

        Field (GRG1, DWordAcc, NoLock, Preserve)
        {
            CTL1, 32,
            DLN1, 32
        }


        Method (_INI, 0, Serialized)
        {
            Store (K3_GMAC1_CTRL_VALUE, CTL1)
            Store (K3_GMAC1_DLINE_VALUE, DLN1)

#if K3_GMAC1_PHY_RESET_GPIO != K3_GMAC_PHY_RESET_GPIO_INVALID
            // Reset the external PHY.
            \_SB.GPWT (K3_GMAC1_PHY_RESET_GPIO, K3_GMAC1_PHY_RESET_DEASSERT_LEVEL)
            Sleep (K3_GMAC1_PHY_RESET_PRE_DELAY_MS)
            \_SB.GPWT (K3_GMAC1_PHY_RESET_GPIO, K3_GMAC1_PHY_RESET_ASSERT_LEVEL)
            Sleep (K3_GMAC1_PHY_RESET_ASSERT_DELAY_MS)
            \_SB.GPWT (K3_GMAC1_PHY_RESET_GPIO, K3_GMAC1_PHY_RESET_DEASSERT_LEVEL)
            Sleep (K3_GMAC1_PHY_RESET_POST_DELAY_MS)
#endif
        }

        Method (_PS0, 0, Serialized)
        {
            // Enable the GMAC bus clock.
            Or (CTL1, K3_GMAC_CTRL_BUS_CLK_ENABLE, CTL1)

            // Enable the optional SoC TX clock when configured.
#if K3_GMAC1_TX_CLK_FROM_SOC
            Or (CTL1, K3_GMAC_CTRL_TX_CLK_FROM_SOC, CTL1)
#endif

            // Enable the optional SoC PHY clock when configured.
#if !K3_GMAC1_PHY_CLK_DISABLE
            Not (K3_GMAC_CTRL_PHY_CLK_DISABLE, Local0)
            And (CTL1, Local0, CTL1)
#endif
        }

        Method (_PS3, 0, Serialized)
        {
            // Disable the optional SoC PHY clock when configured.
#if !K3_GMAC1_PHY_CLK_DISABLE
            Or (CTL1, K3_GMAC_CTRL_PHY_CLK_DISABLE, CTL1)
#endif

            // Disable the optional SoC TX clock when configured.
#if K3_GMAC1_TX_CLK_FROM_SOC
            Not (K3_GMAC_CTRL_TX_CLK_FROM_SOC, Local0)
            And (CTL1, Local0, CTL1)
#endif

            // Disable the GMAC bus clock last.
            Not (K3_GMAC_CTRL_BUS_CLK_ENABLE, Local0)
            And (CTL1, Local0, CTL1)
        }

        Method (_S0W, 0, NotSerialized)
        {
            Return (K3_GMAC_WOL_DSTATE)
        }

        Method (_S3D, 0, NotSerialized)
        {
            Return (K3_GMAC_S3_SHALLOWEST_DSTATE)
        }

        Method (_S3W, 0, NotSerialized)
        {
            Return (K3_GMAC_WOL_DSTATE)
        }

#endif
    }

    Device (ETH2)
    {
        Name (_HID, K3_GMAC_HID)
        Name (_UID, 2)
        Name (_STA, K3_GMAC2_STA)
        Name (_CCA, Zero)
        Method (_PR0, 0, Serialized)
        {
            Return (\_SB.CCU0.CKPR ("ETH2"))
        }

        Name (MAC2, Buffer (6)
        {
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00
        })

        Name (_CRS, ResourceTemplate ()
        {
            Memory32Fixed (
                ReadWrite,
                K3_GMAC2_MMIO_BASE,
                K3_GMAC_MMIO_SIZE
            )

            // GMAC main interrupt.
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive)
            {
                K3_GMAC2_MAIN_IRQ
            }

            // GMAC wakeup interrupt.
            Interrupt (ResourceConsumer, Level, ActiveHigh, ExclusiveAndWake)
            {
                K3_GMAC2_WAKE_IRQ
            }
        })

        Name (_DSD, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                // Generic Ethernet device properties.
                Package (2) { "snps,core-version", K3_GMAC_CORE_COMPATIBLE },
                Package (2) { "phy-mode", K3_GMAC2_PHY_MODE },
                Package (2) { "managed", K3_GMAC_MANAGED_MODE },
                Package (2) { "max-speed", K3_GMAC2_MAX_SPEED },
                Package (2) { "clock-frequency", K3_GMAC_MAIN_CLK_RATE },
                Package (2) { "ptp-clock-frequency", K3_GMAC_PTP_CLK_RATE },
                Package (2) { "tx-fifo-depth", K3_GMAC2_TX_FIFO_SIZE },
                Package (2) { "rx-fifo-depth", K3_GMAC2_RX_FIFO_SIZE },

                // Spacemit platform capabilities consumed by the glue driver.
#if K3_GMAC2_TX_CLK_FROM_SOC
                Package (2) { "spacemit,tx-clk-from-soc", One },
#endif
#if K3_GMAC2_WAKE_IRQ_ENABLE
                Package (2) { "spacemit,wake-irq-enable", One },
#endif

                // Synopsys controller capabilities and DMA defaults.
                Package (2) { "snps,tso", One },
                Package (2) { "snps,force_sf_dma_mode", One },

                // AXI configuration matching the existing K3 setup.
                Package (2) { "snps,wr_osr_lmt", K3_GMAC_AXI_WR_OSR_LIMIT },
                Package (2) { "snps,rd_osr_lmt", K3_GMAC_AXI_RD_OSR_LIMIT },
                Package (2)
                {
                    "snps,blen",
                    Package () { 256, 128, 64, 32, 16, 0, 0 }
                },

                Package (2) { "snps,phy-addr", K3_GMAC2_PHY_ADDR }
            },

            ToUUID (K3_GMAC_BUFFER_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "local-mac-address", "MAC2" }
            },

            ToUUID (K3_GMAC_HIERARCHICAL_DATA_UUID),
            Package ()
            {
                Package (2) { "snps,mtl-rx-config", "MRX2" },
                Package (2) { "snps,mtl-tx-config", "MTX2" }
            }
        })

        Name (MRX2, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "snps,rx-queues-to-use", K3_GMAC2_MTL_QUEUES }
            },

            ToUUID (K3_GMAC_HIERARCHICAL_DATA_UUID),
            Package ()
            {
                Package (2) { "queue@0", "RQ20" },
                Package (2) { "queue@1", "RQ21" }
            }
        })

        Name (RQ20, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "reg", 0 },
                Package (2) { "snps,priority", 0x0F }
            }
        })

        Name (RQ21, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "reg", 1 },
                Package (2) { "snps,priority", 0xF0 }
            }
        })

        Name (MTX2, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "snps,tx-queues-to-use", K3_GMAC2_MTL_QUEUES }
            },

            ToUUID (K3_GMAC_HIERARCHICAL_DATA_UUID),
            Package ()
            {
                Package (2) { "queue@0", "TQ20" },
                Package (2) { "queue@1", "TQ21" }
            }
        })

        Name (TQ20, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "reg", 0 }
            }
        })

        Name (TQ21, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "reg", 1 }
            }
        })

#if K3_GMAC2_STA
        OperationRegion (
            GRG2,
            SystemMemory,
            K3_GMAC2_PLATFORM_REG_BASE,
            K3_GMAC_PLATFORM_REG_SIZE
        )

        Field (GRG2, DWordAcc, NoLock, Preserve)
        {
            CTL2, 32,
            DLN2, 32
        }


        Method (_INI, 0, Serialized)
        {
            Store (K3_GMAC2_CTRL_VALUE, CTL2)
            Store (K3_GMAC2_DLINE_VALUE, DLN2)

#if K3_GMAC2_PHY_RESET_GPIO != K3_GMAC_PHY_RESET_GPIO_INVALID
            // Reset the external PHY.
            \_SB.GPWT (K3_GMAC2_PHY_RESET_GPIO, K3_GMAC2_PHY_RESET_DEASSERT_LEVEL)
            Sleep (K3_GMAC2_PHY_RESET_PRE_DELAY_MS)
            \_SB.GPWT (K3_GMAC2_PHY_RESET_GPIO, K3_GMAC2_PHY_RESET_ASSERT_LEVEL)
            Sleep (K3_GMAC2_PHY_RESET_ASSERT_DELAY_MS)
            \_SB.GPWT (K3_GMAC2_PHY_RESET_GPIO, K3_GMAC2_PHY_RESET_DEASSERT_LEVEL)
            Sleep (K3_GMAC2_PHY_RESET_POST_DELAY_MS)
#endif
        }

        Method (_PS0, 0, Serialized)
        {
            // Enable the GMAC bus clock.
            Or (CTL2, K3_GMAC_CTRL_BUS_CLK_ENABLE, CTL2)

            // Enable the optional SoC TX clock when configured.
#if K3_GMAC2_TX_CLK_FROM_SOC
            Or (CTL2, K3_GMAC_CTRL_TX_CLK_FROM_SOC, CTL2)
#endif

            // Enable the optional SoC PHY clock when configured.
#if !K3_GMAC2_PHY_CLK_DISABLE
            Not (K3_GMAC_CTRL_PHY_CLK_DISABLE, Local0)
            And (CTL2, Local0, CTL2)
#endif
        }

        Method (_PS3, 0, Serialized)
        {
            // Disable the optional SoC PHY clock when configured.
#if !K3_GMAC2_PHY_CLK_DISABLE
            Or (CTL2, K3_GMAC_CTRL_PHY_CLK_DISABLE, CTL2)
#endif

            // Disable the optional SoC TX clock when configured.
#if K3_GMAC2_TX_CLK_FROM_SOC
            Not (K3_GMAC_CTRL_TX_CLK_FROM_SOC, Local0)
            And (CTL2, Local0, CTL2)
#endif

            // Disable the GMAC bus clock last.
            Not (K3_GMAC_CTRL_BUS_CLK_ENABLE, Local0)
            And (CTL2, Local0, CTL2)
        }

        Method (_S0W, 0, NotSerialized)
        {
            Return (K3_GMAC_WOL_DSTATE)
        }

        Method (_S3D, 0, NotSerialized)
        {
            Return (K3_GMAC_S3_SHALLOWEST_DSTATE)
        }

        Method (_S3W, 0, NotSerialized)
        {
            Return (K3_GMAC_WOL_DSTATE)
        }

#endif
    }

    Device (ETH3)
    {
        Name (_HID, K3_GMAC_HID)
        Name (_UID, 3)
        Name (_STA, K3_GMAC3_STA)
        Name (_CCA, Zero)
        Method (_PR0, 0, Serialized)
        {
            Return (\_SB.CCU0.CKPR ("ETH3"))
        }

        Name (MAC3, Buffer (6)
        {
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00
        })

        Name (_CRS, ResourceTemplate ()
        {
            Memory32Fixed (
                ReadWrite,
                K3_GMAC3_MMIO_BASE,
                K3_GMAC_MMIO_SIZE
            )

            // GMAC main interrupt.
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive)
            {
                K3_GMAC3_MAIN_IRQ
            }

            // GMAC wakeup interrupt.
            Interrupt (ResourceConsumer, Level, ActiveHigh, ExclusiveAndWake)
            {
                K3_GMAC3_WAKE_IRQ
            }
        })

        Name (_DSD, Package ()
        {
            ToUUID (K3_GMAC_DEVICE_PROPERTIES_UUID),
            Package ()
            {
                // Generic Ethernet device properties.
                Package (2) { "snps,core-version", K3_GMAC_CORE_COMPATIBLE },
                Package (2) { "phy-mode", K3_GMAC3_PHY_MODE },
                Package (2) { "managed", K3_GMAC_MANAGED_MODE },
                Package (2) { "max-speed", K3_GMAC3_MAX_SPEED },
                Package (2) { "clock-frequency", K3_GMAC_MAIN_CLK_RATE },
                Package (2) { "ptp-clock-frequency", K3_GMAC_PTP_CLK_RATE },
                Package (2) { "tx-fifo-depth", K3_GMAC3_TX_FIFO_SIZE },
                Package (2) { "rx-fifo-depth", K3_GMAC3_RX_FIFO_SIZE },

                // Spacemit platform capabilities consumed by the glue driver.
#if K3_GMAC3_TX_CLK_FROM_SOC
                Package (2) { "spacemit,tx-clk-from-soc", One },
#endif
#if K3_GMAC3_WAKE_IRQ_ENABLE
                Package (2) { "spacemit,wake-irq-enable", One },
#endif

                // Synopsys controller capabilities and DMA defaults.
                Package (2) { "snps,tso", One },
                Package (2) { "snps,force_sf_dma_mode", One },

                // AXI configuration matching the existing K3 setup.
                Package (2) { "snps,wr_osr_lmt", K3_GMAC_AXI_WR_OSR_LIMIT },
                Package (2) { "snps,rd_osr_lmt", K3_GMAC_AXI_RD_OSR_LIMIT },
                Package (2)
                {
                    "snps,blen",
                    Package () { 256, 128, 64, 32, 16, 0, 0 }
                },

                Package (2) { "snps,phy-addr", K3_GMAC3_PHY_ADDR }
            },

            ToUUID (K3_GMAC_BUFFER_PROPERTIES_UUID),
            Package ()
            {
                Package (2) { "local-mac-address", "MAC3" }
            }
        })

#if K3_GMAC3_STA
        OperationRegion (
            GRG3,
            SystemMemory,
            K3_GMAC3_PLATFORM_REG_BASE,
            K3_GMAC_PLATFORM_REG_SIZE
        )

        Field (GRG3, DWordAcc, NoLock, Preserve)
        {
            CTL3, 32,
            DLN3, 32
        }


        Method (_INI, 0, Serialized)
        {
            Store (K3_GMAC3_CTRL_VALUE, CTL3)
            Store (K3_GMAC3_DLINE_VALUE, DLN3)

#if K3_GMAC3_PHY_RESET_GPIO != K3_GMAC_PHY_RESET_GPIO_INVALID
            // Reset the external PHY.
            \_SB.GPWT (K3_GMAC3_PHY_RESET_GPIO, K3_GMAC3_PHY_RESET_DEASSERT_LEVEL)
            Sleep (K3_GMAC3_PHY_RESET_PRE_DELAY_MS)
            \_SB.GPWT (K3_GMAC3_PHY_RESET_GPIO, K3_GMAC3_PHY_RESET_ASSERT_LEVEL)
            Sleep (K3_GMAC3_PHY_RESET_ASSERT_DELAY_MS)
            \_SB.GPWT (K3_GMAC3_PHY_RESET_GPIO, K3_GMAC3_PHY_RESET_DEASSERT_LEVEL)
            Sleep (K3_GMAC3_PHY_RESET_POST_DELAY_MS)
#endif
        }

        Method (_PS0, 0, Serialized)
        {
            // Enable the GMAC bus clock.
            Or (CTL3, K3_GMAC_CTRL_BUS_CLK_ENABLE, CTL3)

            // Enable the optional SoC TX clock when configured.
#if K3_GMAC3_TX_CLK_FROM_SOC
            Or (CTL3, K3_GMAC_CTRL_TX_CLK_FROM_SOC, CTL3)
#endif

            // Enable the optional SoC PHY clock when configured.
#if !K3_GMAC3_PHY_CLK_DISABLE
            Not (K3_GMAC_CTRL_PHY_CLK_DISABLE, Local0)
            And (CTL3, Local0, CTL3)
#endif
        }

        Method (_PS3, 0, Serialized)
        {
            // Disable the optional SoC PHY clock when configured.
#if !K3_GMAC3_PHY_CLK_DISABLE
            Or (CTL3, K3_GMAC_CTRL_PHY_CLK_DISABLE, CTL3)
#endif

            // Disable the optional SoC TX clock when configured.
#if K3_GMAC3_TX_CLK_FROM_SOC
            Not (K3_GMAC_CTRL_TX_CLK_FROM_SOC, Local0)
            And (CTL3, Local0, CTL3)
#endif

            // Disable the GMAC bus clock last.
            Not (K3_GMAC_CTRL_BUS_CLK_ENABLE, Local0)
            And (CTL3, Local0, CTL3)
        }

        Method (_S0W, 0, NotSerialized)
        {
            Return (K3_GMAC_WOL_DSTATE)
        }

        Method (_S3D, 0, NotSerialized)
        {
            Return (K3_GMAC_S3_SHALLOWEST_DSTATE)
        }

        Method (_S3W, 0, NotSerialized)
        {
            Return (K3_GMAC_WOL_DSTATE)
        }

#endif
    }
}
