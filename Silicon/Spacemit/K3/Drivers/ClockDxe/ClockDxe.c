/** @file
 *  Spacemit K3 silicon clock controller driver implementation.
 *
 *  Copyright (c) 2025, Spacemit Limited. All rights reserved.
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/MemoryAllocationLib.h>

#include <Library/MemoryManagementLib.h>
#include <ClockDxe.h>

#define K3_I2C_FUNCTIONAL_CLOCK_RATE  31507692U

STATIC
EFI_STATUS
GetI2cClockRate (
  OUT UINT64  *ClockRate
  )
{
  if (ClockRate == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // APBC mux value 0 selects PLL1 divided by 78.
  *ClockRate = K3_I2C_FUNCTIONAL_CLOCK_RATE;
  return EFI_SUCCESS;
}

STATIC CLOCK_RATE_OPERATIONS  I2cClockRateOps = {
  GetI2cClockRate,
  NULL,
  NULL,
  NULL,
};

#define K3_MPMU_FCCR                 (K3_MPMU_BASE + 0x08)
#define K3_MPMU_ISCCR0              (K3_MPMU_BASE + 0x40)
#define K3_MPMU_ISCCR1              (K3_MPMU_BASE + 0x44)
#define K3_MPMU_I2S0_SYSCLK         (K3_MPMU_BASE + 0x1100)
#define K3_MPMU_I2S2_SYSCLK         (K3_MPMU_BASE + 0x1104)
#define K3_MPMU_I2S3_SYSCLK         (K3_MPMU_BASE + 0x1108)
#define K3_MPMU_I2S4_SYSCLK         (K3_MPMU_BASE + 0x110C)
#define K3_MPMU_I2S5_SYSCLK         (K3_MPMU_BASE + 0x1110)
#define K3_MPMU_I2S_SYSCLK_CTRL     (K3_MPMU_BASE + 0x1114)

#define K3_APBC_I2S0_CLK_RST        (K3_APB_CLOCK_BASE + 0x80)
#define K3_APBC_I2S1_CLK_RST        (K3_APB_CLOCK_BASE + 0x84)
#define K3_APBC_I2S2_CLK_RST        (K3_APB_CLOCK_BASE + 0x88)
#define K3_APBC_I2S3_CLK_RST        (K3_APB_CLOCK_BASE + 0x8C)
#define K3_APBC_I2S4_CLK_RST        (K3_APB_CLOCK_BASE + 0x160)
#define K3_APBC_I2S5_CLK_RST        (K3_APB_CLOCK_BASE + 0x164)
/*
 * AP I2S APBC boot state: BCLK mux, SSPA parent 7, function/bus gates on,
 * and reset released (bit2 = 0 is deasserted, see reset-spacemit.c
 * RESET_DATA (APBC_SSPA1_CLK_RST, BIT(2), 0)).  The OS does not own these
 * bits under ACPI.
 */
#define K3_I2S_APBC_BOOT_MASK       (BIT0 | BIT1 | BIT2 | BIT3 | BIT4 | BIT5 | BIT6)
#define K3_I2S_APBC_BOOT_VALUE      (BIT0 | BIT1 | BIT3 | BIT4 | BIT5 | BIT6)

#define K3_I2S_DDN_NUM_MASK         0x00007FFFU
#define K3_I2S_DDN_DEN_MASK         0x07FF8000U
#define K3_I2S_DDN_NUM             25U
#define K3_I2S_DDN_DEN             1U

#define K3_RCPU_I2S2_SYS_CLK_CTRL   (K3_RCPU_I2SCTRL_BASE + 0x44)
#define K3_RCPU_I2S3_SYS_CLK_CTRL   (K3_RCPU_I2SCTRL_BASE + 0x54)
#define K3_RCPU_I2S2_TX_RX_CLK_CTRL (K3_RCPU_I2SCTRL_BASE + 0x68)
#define K3_RCPU_I2S3_TX_RX_CLK_CTRL (K3_RCPU_I2SCTRL_BASE + 0x6C)

typedef struct {
  UINT32  SelectorReg;
  UINT32  SelectorMask;
  UINT32  SelectorValue;
  UINT32  DividerReg;
  UINT32  DividerMask;
  UINT32  DividerValue;
  UINT32  ApbcReg;
  UINT32  ApbcMask;
  UINT32  ApbcValue;
} K3_I2S_CONTROLLER;

// AP I2S0/2/3/4/5 select pll1_d4_614p4 (parent 0), enable the
// per-instance gate, and use ccu_ddn pre_div=2 with numerator=1/denominator=2.
// I2S2 also selects its per-instance divider through ISCCR1 bit 8.
// APBC boot fields follow ccu-k3.c:551-640: BCLK mux bit 3, SSPA parent 7,
// function gate bit 1, and bus gate bit 0. Reset bit 2 remains runtime-owned.
// I2S1 has no per-instance selector/divider; its ISCCR0 DDN boots at 307.2 MHz.
STATIC CONST K3_I2S_CONTROLLER  K3I2sControllers[] = {
  [0] = {
    .SelectorReg = K3_MPMU_I2S_SYSCLK_CTRL, .SelectorMask = BIT0 | BIT1 | BIT2,
    .SelectorValue = BIT2, .DividerReg = K3_MPMU_I2S0_SYSCLK,
    .DividerMask = 0xFFFFFFFFU, .DividerValue = 1U | (2U << 16),
    .ApbcReg = K3_APBC_I2S0_CLK_RST, .ApbcMask = K3_I2S_APBC_BOOT_MASK,
    .ApbcValue = K3_I2S_APBC_BOOT_VALUE
  },
  [1] = { .SelectorReg = 0, .SelectorMask = 0, .SelectorValue = 0,
          .DividerReg = 0, .DividerMask = 0, .DividerValue = 0,
          .ApbcReg = K3_APBC_I2S1_CLK_RST, .ApbcMask = K3_I2S_APBC_BOOT_MASK,
          .ApbcValue = K3_I2S_APBC_BOOT_VALUE },
  [2] = {
    .SelectorReg = K3_MPMU_I2S_SYSCLK_CTRL, .SelectorMask = BIT4 | BIT5 | BIT6 | BIT8,
    .SelectorValue = BIT6 | BIT8, .DividerReg = K3_MPMU_I2S2_SYSCLK,
    .DividerMask = 0xFFFFFFFFU, .DividerValue = 1U | (2U << 16),
    .ApbcReg = K3_APBC_I2S2_CLK_RST, .ApbcMask = K3_I2S_APBC_BOOT_MASK,
    .ApbcValue = K3_I2S_APBC_BOOT_VALUE
  },
  [3] = {
    .SelectorReg = K3_MPMU_I2S_SYSCLK_CTRL, .SelectorMask = BIT12 | BIT13 | BIT14,
    .SelectorValue = BIT14, .DividerReg = K3_MPMU_I2S3_SYSCLK,
    .DividerMask = 0xFFFFFFFFU, .DividerValue = 1U | (2U << 16),
    .ApbcReg = K3_APBC_I2S3_CLK_RST, .ApbcMask = K3_I2S_APBC_BOOT_MASK,
    .ApbcValue = K3_I2S_APBC_BOOT_VALUE
  },
  [4] = {
    .SelectorReg = K3_MPMU_I2S_SYSCLK_CTRL, .SelectorMask = BIT16 | BIT17 | BIT18,
    .SelectorValue = BIT18, .DividerReg = K3_MPMU_I2S4_SYSCLK,
    .DividerMask = 0xFFFFFFFFU, .DividerValue = 1U | (2U << 16),
    .ApbcReg = K3_APBC_I2S4_CLK_RST, .ApbcMask = K3_I2S_APBC_BOOT_MASK,
    .ApbcValue = K3_I2S_APBC_BOOT_VALUE
  },
  [5] = {
    .SelectorReg = K3_MPMU_I2S_SYSCLK_CTRL, .SelectorMask = BIT20 | BIT21 | BIT22,
    .SelectorValue = BIT22, .DividerReg = K3_MPMU_I2S5_SYSCLK,
    .DividerMask = 0xFFFFFFFFU, .DividerValue = 1U | (2U << 16),
    .ApbcReg = K3_APBC_I2S5_CLK_RST, .ApbcMask = K3_I2S_APBC_BOOT_MASK,
    .ApbcValue = K3_I2S_APBC_BOOT_VALUE
  }
};

STATIC
EFI_STATUS
ApplyI2sBootConfig (
  VOID
  )
{
  UINTN  Index;

  // ccu_ddn.c:20-33 uses prate * den / pre_div / num (pre_div is 1).
  // FCCR[29] and ISCCR1[30:31] select and enable the 307.2 MHz source.
  MmioAndThenOr32 (K3_MPMU_FCCR, ~BIT29, BIT29);
  MmioAndThenOr32 (
    K3_MPMU_ISCCR1,
    ~(BIT30 | BIT31 | K3_I2S_DDN_NUM_MASK | K3_I2S_DDN_DEN_MASK),
    BIT30 | BIT31 | K3_I2S_DDN_NUM | (K3_I2S_DDN_DEN << 15)
    );
  // i2s_bclk is i2s_sysclk / 2 followed by divider value + 1; 3 gives 1.536 MHz.
  MmioAndThenOr32 (
    K3_MPMU_ISCCR1,
    ~(BIT29 | (BIT27 | BIT28)),
    BIT29 | (3U << 27)
    );

  // I2S1 assigned source is 307.2 MHz: mux=1, gate=1, DDN=1/1.
  MmioAndThenOr32 (
    K3_MPMU_ISCCR0,
    ~(BIT30 | BIT31 | K3_I2S_DDN_NUM_MASK | K3_I2S_DDN_DEN_MASK),
    BIT30 | BIT31 | 1U | (1U << 15)
    );

  for (Index = 0; Index < ARRAY_SIZE (K3I2sControllers); Index++) {
    if (K3I2sControllers[Index].SelectorReg != 0) {
      MmioAndThenOr32 (
        K3I2sControllers[Index].SelectorReg,
        ~K3I2sControllers[Index].SelectorMask,
        K3I2sControllers[Index].SelectorValue
        );
      MmioAndThenOr32 (
        K3I2sControllers[Index].DividerReg,
        ~K3I2sControllers[Index].DividerMask,
        K3I2sControllers[Index].DividerValue
        );
    }


    // APBC assigned-clock baseline: mux BCLK, select shared BCLK parent,
    // and enable function/bus clocks. Preserve reset and unrelated bits.
    MmioAndThenOr32 (
      K3I2sControllers[Index].ApbcReg,
      ~K3I2sControllers[Index].ApbcMask,
      K3I2sControllers[Index].ApbcValue
      );
  }

  return EFI_SUCCESS;
}
STATIC
VOID
ApplyRi2sBootConfig (
  VOID
  )
{
  /*
   * ApplyRi2sBootConfig - initialise RCPU RI2S2/3 clocks for ACPI boot.
   *
   * SYS_CLK_CTRL layout (from ccu-k3.c CCU_MUX_DIV_GATE_DEFINE):
   *   bit[14:4]  = DIV (shift=4, width=11); value 0 = divide-by-1
   *   bit[17:16] = MUX (shift=16, width=2); 0 = pll1_aud_24p5
   *   bit[2]     = gate; 1 = enabled
   *   bit[0]     = sysclk reset; 1 = deasserted (release)
   *
   * TX_RX_CLK_CTRL layout (CCU_DIV_GATE_DEFINE / CCU_GATE_DEFINE):
   *   bit[14:4]  = DIV (shift=4, width=11); value 0 = divide-by-1
   *   bit[2]     = func gate; 1 = enabled
   *   bit[1]     = bus gate; 1 = enabled
   *   bit[0]     = func reset; 1 = deasserted (release)
   *
   * Reset polarity matches Linux reset-spacemit.c k3_ri2sctrl_resets[],
   * which uses RESET_DATA(reg, assert_mask = 0, deassert_mask = BIT(0)):
   * bit[0] = 1 releases the reset, bit[0] = 0 holds it.  Without bit[0]
   * set (and with the func/bus gates on) the controller block is held in
   * reset, so AP-side reads of the RI2S2/3 and ADMA registers return 0.
   */

  /*
   * TX_RX_CLK_CTRL DIV is fixed to 7: 24.576 MHz / (7 + 1) = 3.072 MHz,
   * the BCLK for 48 kHz, 2ch, 32-bit slots.  The OS never reprograms it.
   */

  /* RI2S2: SYS_CLK_CTRL @ 0xC0882044 */
  MmioAndThenOr32 (K3_RCPU_I2S2_SYS_CLK_CTRL,
                   ~(UINT32)(0x00037FF5),   /* clear mux[17:16], div[14:4], gate[2], reset[0] */
                   0x00000005);             /* mux=0, div=0, gate=1, reset deasserted */
  /* RI2S2: TX_RX_CLK_CTRL @ 0xC0882068 */
  MmioAndThenOr32 (K3_RCPU_I2S2_TX_RX_CLK_CTRL,
                   ~(UINT32)(0x00007FF7),   /* clear div[14:4], func_gate[2], bus_gate[1], reset[0] */
                   0x00000077);             /* div=7, func_gate=1, bus_gate=1, reset deasserted */

  /* RI2S3: SYS_CLK_CTRL @ 0xC0882054 */
  MmioAndThenOr32 (K3_RCPU_I2S3_SYS_CLK_CTRL,
                   ~(UINT32)(0x00037FF5),
                   0x00000005);
  /* RI2S3: TX_RX_CLK_CTRL @ 0xC088206C */
  MmioAndThenOr32 (K3_RCPU_I2S3_TX_RX_CLK_CTRL,
                   ~(UINT32)(0x00007FF7),
                   0x00000077);
}

STATIC CONST CLOCK_CONFIG  ModuleConfig[] = {
  {
    "PLL1", 0x9EDBA429, 0,
    &Pll1ClockRateOps,
  },
  {
    "PLL2", 0x07D2F593, 0,
    &Pll2ClockRateOps,
  },
  {
    "PLL3", 0x70D5C505, 0,
    &Pll3ClockRateOps,
  },
  {
    "PLL4", 0xEEB150A6, 0,
    &Pll4ClockRateOps,
  },
  {
    "PLL5", 0x99B66030, 0,
    &Pll5ClockRateOps,
  },
  {
    "PLL6", 0x00BF318A, 0,
    &Pll6ClockRateOps,
  },
  {
    "PLL7", 0x77B8011C, 0,
    &Pll7ClockRateOps,
  },
  {
    "PLL8", 0xE7071C8D, 0,
    &Pll8ClockRateOps,
  },
  {
    "GPIO", 0x8CE33965, 2,
    NULL,
    {
      { K3_GPIO_CLK_RES_CTRL,  BIT0 | BIT1,                             BIT0 | BIT1,           0     },
      { K3_GPIO_CLK_RES_CTRL,  BIT2,                                    0,                     BIT2  }
    }
  },
  {
    "I2C0", 0x1D3AD53F, 4,
    &I2cClockRateOps,
    {
      { PMU_ACGR,              BIT6,                                    BIT6,                  BIT6  },
      { K3_I2C0_CLK_RES_CTRL,  BIT0 | BIT1 | BIT2 | BIT4 | BIT5 | BIT6,
        BIT2, BIT2 },
      { K3_I2C0_CLK_RES_CTRL,  BIT0 | BIT1,                             BIT0 | BIT1,           0     },
      { K3_I2C0_CLK_RES_CTRL,  BIT2,                                    0,                     BIT2  }
    }
  },
  {
    "I2C1", 0x6A3DE5A9, 4,
    &I2cClockRateOps,
    {
      { PMU_ACGR,              BIT6,                                    BIT6,                  BIT6  },
      { K3_I2C1_CLK_RES_CTRL,  BIT0 | BIT1 | BIT2 | BIT4 | BIT5 | BIT6,
        BIT2, BIT2 },
      { K3_I2C1_CLK_RES_CTRL,  BIT0 | BIT1,                             BIT0 | BIT1,           0     },
      { K3_I2C1_CLK_RES_CTRL,  BIT2,                                    0,                     BIT2  }
    }
  },
  {
    "I2C2", 0xF334B413, 4,
    &I2cClockRateOps,
    {
      { PMU_ACGR,              BIT6,                                    BIT6,                  BIT6  },
      { K3_I2C2_CLK_RES_CTRL,  BIT0 | BIT1 | BIT2 | BIT4 | BIT5 | BIT6,
        BIT2, BIT2 },
      { K3_I2C2_CLK_RES_CTRL,  BIT0 | BIT1,                             BIT0 | BIT1,           0     },
      { K3_I2C2_CLK_RES_CTRL,  BIT2,                                    0,                     BIT2  }
    }
  },
  {
    "I2C3", 0x84338485, 4,
    &I2cClockRateOps,
    {
      { PMU_ACGR,              BIT6,                                    BIT6,                  BIT6  },
      { K3_I2C3_CLK_RES_CTRL,  BIT0 | BIT1 | BIT2 | BIT4 | BIT5 | BIT6,
        BIT2, BIT2 },
      { K3_I2C3_CLK_RES_CTRL,  BIT0 | BIT1,                             BIT0 | BIT1,           0     },
      { K3_I2C3_CLK_RES_CTRL,  BIT2,                                    0,                     BIT2  }
    }
  },
  {
    "I2C4", 0x1A571126, 4,
    &I2cClockRateOps,
    {
      { PMU_ACGR,              BIT6,                                    BIT6,                  BIT6  },
      { K3_I2C4_CLK_RES_CTRL,  BIT0 | BIT1 | BIT2 | BIT4 | BIT5 | BIT6,
        BIT2, BIT2 },
      { K3_I2C4_CLK_RES_CTRL,  BIT0 | BIT1,                             BIT0 | BIT1,           0     },
      { K3_I2C4_CLK_RES_CTRL,  BIT2,                                    0,                     BIT2  }
    }
  },
  {
    "I2C5", 0x6D5021B0, 4,
    &I2cClockRateOps,
    {
      { PMU_ACGR,              BIT6,                                    BIT6,                  BIT6  },
      { K3_I2C5_CLK_RES_CTRL,  BIT0 | BIT1 | BIT2 | BIT4 | BIT5 | BIT6,
        BIT2, BIT2 },
      { K3_I2C5_CLK_RES_CTRL,  BIT0 | BIT1,                             BIT0 | BIT1,           0     },
      { K3_I2C5_CLK_RES_CTRL,  BIT2,                                    0,                     BIT2  }
    }
  },
  {
    "I2C6", 0xF459700A, 4,
    &I2cClockRateOps,
    {
      { PMU_ACGR,              BIT6,                                    BIT6,                  BIT6  },
      { K3_I2C6_CLK_RES_CTRL,  BIT0 | BIT1 | BIT2 | BIT4 | BIT5 | BIT6,
        BIT2, BIT2 },
      { K3_I2C6_CLK_RES_CTRL,  BIT0 | BIT1,                             BIT0 | BIT1,           0     },
      { K3_I2C6_CLK_RES_CTRL,  BIT2,                                    0,                     BIT2  }
    }
  },
  {
    "I2C8", 0x13E15D0D, 4,
    &I2cClockRateOps,
    {
      { PMU_ACGR,              BIT6,                                    BIT6,                  BIT6  },
      { K3_I2C8_CLK_RES_CTRL,  BIT0 | BIT1 | BIT2 | BIT4 | BIT5 | BIT6,
        BIT2, BIT2 },
      { K3_I2C8_CLK_RES_CTRL,  BIT0 | BIT1,                             BIT0 | BIT1,           0     },
      { K3_I2C8_CLK_RES_CTRL,  BIT2,                                    0,                     BIT2  }
    }
  },
  {
    "QSPI", 0x89B48352, 2,
    &QspiClockRateOps,
    {
      { K3_QSPI_CLK_RES_CTRL,  BIT3 | BIT4,                             BIT3 | BIT4,           0     },
      { K3_QSPI_CLK_RES_CTRL,  BIT0 | BIT1,                             BIT0 | BIT1,           0     }
    }
  },
  {
    "ESPI", 0x56CF439A, 2,
    NULL,
    {
      { PLL2_SW_CTRL_REG,      BIT4,                                    BIT4,                  0     },
      {
        K3_ESPI_CLK_RES_CTRL,
        BIT0 | BIT1 | BIT2 | BIT3 | BIT4 | BIT5 | BIT6 | BIT7,
        BIT0 | BIT1 | BIT2 | BIT3 | BIT7,
        0
      }
    }
  },
  {
    "SDH0", 0x9116AFED, 2,
    &Sdhc0ClockRateOps,
    {
      { K3_SDH0_CLK_RES_CTRL,  BIT3 | BIT4,                             BIT3 | BIT4,           0     },
      { K3_SDH0_CLK_RES_CTRL,  BIT0 | BIT1,                             BIT0 | BIT1,           0     }
    }
  },
  {
    "SDH1", 0xE6119F7B, 4,
    &Sdhc1ClockRateOps,
    {
      { K3_SDH0_CLK_RES_CTRL,  BIT3,                                    BIT3,                  0     },
      { K3_SDH1_CLK_RES_CTRL,  BIT4,                                    BIT4,                  0     },
      { K3_SDH0_CLK_RES_CTRL,  BIT0,                                    BIT0,                  0     },
      { K3_SDH1_CLK_RES_CTRL,  BIT1,                                    BIT1,                  0     }
    }
  },
  {
    "SDH2", 0x7F18CEC1, 4,
    &Sdhc2ClockRateOps,
    {
      { K3_SDH0_CLK_RES_CTRL,  BIT3,                                    BIT3,                  0     },
      { K3_SDH2_CLK_RES_CTRL,  BIT4,                                    BIT4,                  0     },
      { K3_SDH0_CLK_RES_CTRL,  BIT0,                                    BIT0,                  0     },
      { K3_SDH2_CLK_RES_CTRL,  BIT1,                                    BIT1,                  0     }
    }
  },
  {
    "UFSACLK", 0xA685D1D4, 1,
    &UfsClockRateOps,
    {
      { K3_UFS_CLK_RES_CTRL,   BIT0 | BIT1,                             BIT0 | BIT1,           0     }
    }
  },
  {
    "GPU", 0x2B2EBA78, 2,
    &GpuClockRateOps,
    {
      { K3_GPU_CLK_RES_CTRL,   BIT1,                                    BIT1,                  0     },
      { K3_GPU_CLK_RES_CTRL,   BIT4,                                    BIT4,                  0     }
    }
  },
  {
    "VPU", 0x36CA733F, 2,
    &VpuClockRateOps,
    {
      { K3_VPU_CLK_RES_CTRL,   BIT3,                                    BIT3,                  0     },
      { K3_VPU_CLK_RES_CTRL,   BIT0,                                    BIT0,                  0     }
    }
  },
  {
    "GMAC0", 0xC95A3839, 2,
    NULL,
    {
      { K3_EMAC0_CLK_RES_CTRL, BIT0,                                    BIT0,                  0     },
      { K3_EMAC0_CLK_RES_CTRL, BIT1,                                    BIT1,                  0     },
    }
  },
  {
    "GMAC0_TX", 0x945D2BCE, 2,
    NULL,
    {
      { K3_EMAC0_CLK_RES_CTRL, BIT8,                                    BIT8,                  0     },
    }
  },
  {
    "GMAC0_PHY", 0xF1360ECC, 2,
    NULL,
    {
      { K3_EMAC0_CLK_RES_CTRL, BIT14,                                   0,                     BIT14 },
    }
  },
  {
    "GMAC1", 0xBE5D08AF, 2,
    NULL,
    {
      { K3_EMAC1_CLK_RES_CTRL, BIT0,                                    BIT0,                  0     },
      { K3_EMAC1_CLK_RES_CTRL, BIT1,                                    BIT1,                  0     },
    }
  },
  {
    "GMAC1_TX", 0x2CE14CAB, 2,
    NULL,
    {
      { K3_EMAC0_CLK_RES_CTRL, BIT8,                                    BIT8,                  0     },
    }
  },
  {
    "GMAC1_PHY", 0xCC56277C, 2,
    NULL,
    {
      { K3_EMAC0_CLK_RES_CTRL, BIT14,                                   0,                     BIT14 },
    }
  },
  {
    "GMAC2", 0x27545915, 2,
    NULL,
    {
      { K3_EMAC2_CLK_RES_CTRL, BIT0,                                    BIT0,                  0     },
      { K3_EMAC2_CLK_RES_CTRL, BIT1,                                    BIT1,                  0     },
    }
  },
  {
    "GMAC2_TX", 0x3E54E345, 2,
    NULL,
    {
      { K3_EMAC0_CLK_RES_CTRL, BIT8,                                    BIT8,                  0     },
    }
  },
  {
    "GMAC2_PHY", 0x8BF65DAC, 2,
    NULL,
    {
      { K3_EMAC0_CLK_RES_CTRL, BIT14,                                   0,                     BIT14 },
    }
  },
  {
    "PCIE0", 0xA30CF2A6, 3,
    NULL,
    {
      { K3_PCIE0_APP_BASE,     BIT0 | BIT1 | BIT2,                      BIT0 | BIT1 | BIT2,    0     },
      { K3_PCIE0_APP_BASE,     BIT3 | BIT4 | BIT5 | BIT8,               BIT3 | BIT4 | BIT5,    BIT8  },
      { PLL2_SW_CTRL_REG,      BIT16 | BIT5,                            BIT16 | BIT5,          0     }
    }
  },
  {
    "PCIE1", 0xD40BC230, 3,
    NULL,
    {
      { K3_PCIE1_APP_BASE,     BIT0 | BIT1 | BIT2,                      BIT0 | BIT1 | BIT2,    0     },
      { K3_PCIE1_APP_BASE,     BIT3 | BIT4 | BIT5 | BIT8,               BIT3 | BIT4 | BIT5,    BIT8  },
      { PLL2_SW_CTRL_REG,      BIT16 | BIT5,                            BIT16 | BIT5,          0     }
    }
  },
  {
    "PCIE2", 0x4D02938A, 3,
    NULL,
    {
      { K3_PCIE2_APP_BASE,     BIT0 | BIT1 | BIT2,                      BIT0 | BIT1 | BIT2,    0     },
      { K3_PCIE2_APP_BASE,     BIT3 | BIT4 | BIT5 | BIT8,               BIT3 | BIT4 | BIT5,    BIT8  },
      { PLL2_SW_CTRL_REG,      BIT16 | BIT5,                            BIT16 | BIT5,          0     }
    }
  },
  {
    "PCIE3", 0x3A05A31C, 3,
    NULL,
    {
      { K3_PCIE3_APP_BASE,     BIT0 | BIT1 | BIT2,                      BIT0 | BIT1 | BIT2,    0     },
      { K3_PCIE3_APP_BASE,     BIT3 | BIT4 | BIT5 | BIT8,               BIT3 | BIT4 | BIT5,    BIT8  },
      { PLL2_SW_CTRL_REG,      BIT16 | BIT5,                            BIT16 | BIT5,          0     }
    }
  },
  {
    "PCIE4", 0xA46136BF, 3,
    NULL,
    {
      { K3_PCIE4_APP_BASE,     BIT0 | BIT1 | BIT2,                      BIT0 | BIT1 | BIT2,    0     },
      { K3_PCIE4_APP_BASE,     BIT3 | BIT4 | BIT5 | BIT8,               BIT3 | BIT4 | BIT5,    BIT8  },
      { PLL2_SW_CTRL_REG,      BIT16 | BIT5,                            BIT16 | BIT5,          0     }
    }
  },
  {
    "USB2", 0xB9F5CC62, 2,
    NULL,
    {
      { K3_USB_CLK_RES_CTRL,   BIT1,                                    BIT1,                  0     },
      { K3_USB_CLK_RES_CTRL,   BIT0 | BIT2 | BIT3,                      BIT0 | BIT2 | BIT3,    0     }
    }
  },
  {
    "USB3_PORTA", 0xB3D30C9C, 2,
    NULL,
    {
      { K3_USB_CLK_RES_CTRL,   BIT4,                                    BIT4,                  0     },
      { K3_USB_CLK_RES_CTRL,   BIT5 | BIT6 | BIT7,                      BIT5 | BIT6 | BIT7,    0     }
    }
  },
  {
    "USB3_PORTB", 0x2ADA5D26, 2,
    NULL,
    {
      { K3_USB_CLK_RES_CTRL,   BIT8,                                    BIT8,                  0     },
      { K3_USB_CLK_RES_CTRL,   BIT9 | BIT10 | BIT11,                    BIT9 | BIT10 | BIT11,  0     }
    }
  },
  {
    "USB3_PORTC", 0x5DDD6DB0, 2,
    NULL,
    {
      { K3_USB_CLK_RES_CTRL,   BIT12,                                   BIT12,                 0     },
      { K3_USB_CLK_RES_CTRL,   BIT13 | BIT14 | BIT15,                   BIT13 | BIT14 | BIT15, 0     }
    }
  },
  {
    "USB3_PORTD", 0xC3B9F813, 2,
    NULL,
    {
      { K3_USB_CLK_RES_CTRL,   BIT16,                                   BIT16,                 0     },
      { K3_USB_CLK_RES_CTRL,   BIT17 | BIT18 | BIT19,                   BIT18 | BIT17 | BIT19, 0     }
    }
  },
  {
    "LCDCLK", 0x0D632DCF, 1,
    NULL,
    {
      { K3_LCD_CLK_RES_CTRL1,  BIT4,                                    BIT4,                  0     }
    }
  },
  {
    "LCDDSIESC", 0xCC8DCB99, 1,
    &LcdEscClockRateOps,
    {
      { K3_LCD_CLK_RES_CTRL1,  BIT3,                                    BIT3,                  0     }
    }
  },
  {
    "LCDDSC", 0xCBADBDE6, 1,
    &LcdDscClockRateOps,
    {
      { K3_LCD_CLK_RES_CTRL2,  BIT15,                                   BIT15,                 0     }
    }
  },
  {
    "LCDPIX", 0xEACA857D, 1,
    &LcdPixClockRateOps,
    {
      { K3_LCD_CLK_RES_CTRL2,  BIT16,                                   BIT16,                 0     }
    }
  },
  {
    "LCDMCLK", 0x9C186D50, 1,
    &LcdMclkClockRateOps,
    {
      { K3_LCD_CLK_RES_CTRL2,  BIT9,                                    BIT9,                  0     }
    }
  },
  {
    "LCDACLK", 0xD6CED2E8, 1,
    &LcdAclkClockRateOps,
    {
      { K3_LCD_CLK_RES_CTRL5,  BIT15,                                   BIT15,                 0     }
    }
  },
  {
    "LCDHCLK", 0xABC69D62, 1,
    NULL,
    {
      { K3_LCD_CLK_RES_CTRL2,  BIT5,                                    BIT5,                  0     }
    }
  },
  {
    "EDP0CLK", 0x18B05138, 2,
    NULL,
    {
      { K3_LCD_CLK_EDP_CTRL,   BIT0,                                    BIT0,                  0     },
      { K3_LCD_CLK_EDP_CTRL,   BIT1,                                    BIT1,                  0     }
    }
  },
  {
    "EDP1CLK", 0xA00C365D, 2,
    NULL,
    {
      { K3_LCD_CLK_EDP_CTRL,   BIT16,                                   BIT16,                 0     },
      { K3_LCD_CLK_EDP_CTRL,   BIT17,                                   BIT17,                 0     }
    }
  },
  {
    "DSI4LN2_LCDCLK", 0x349591E4, 1,
    NULL,
    {
      { K3_LCD_CLK_RES_CTRL3,  BIT4,                                    BIT4,                  0     }
    }
  },
  {
    "DSI4LN2_ESCCLK", 0xEEAD6F17, 1,
    &LcdDsi4Ln2EscClockRateOps,
    {
      { K3_LCD_CLK_RES_CTRL3,  BIT3,                                    BIT3,                  0     }
    }
  },
  {
    "DSI4LN2_DSCCLK", 0x25F1BCB2, 1,
    &LcdDsi4Ln2DscClockRateOps,
    {
      { K3_LCD_CLK_RES_CTRL4,  BIT15,                                   BIT15,                 0     }
    }
  },
  {
    "DSI4LN2_PIX", 0xFA428D28, 1,
    &LcdDsi4Ln2PixClockRateOps,
    {
      { K3_LCD_CLK_RES_CTRL4,  BIT16,                                   BIT16,                 0     }
    }
  },
  {
    "DSI4LN2_MCLK", 0x87094023, 1,
    &LcdDsi4Ln2MclkClockRateOps,
    {
      { K3_LCD_CLK_RES_CTRL4,  BIT9,                                    BIT9,                  0     }
    }
  },
  {
    "DSI4LN2_ACLK", 0xCDDFFF9B, 1,
    &LcdDsi4Ln2AclkClockRateOps,
    {
      { K3_LCD_CLK_RES_CTRL5,  BIT0,                                    BIT0,                  0     }
    }
  },
};

EFI_STATUS
PollRegStatus (
  IN UINTN   RegAddr,
  IN UINT32  Mask,
  IN UINT32  Value,
  IN UINT32  TimeoutUs
  )
{
  while (1) {
    if (Value == (MmioRead32 (RegAddr) & Mask)) {
      break;
    }

    gBS->Stall (1);
    if (!TimeoutUs--) {
      DEBUG (
        (DEBUG_ERROR,
         "Timeout while poll 0x%x for Val 0x%x!\n", RegAddr, Value)
        );
      return EFI_TIMEOUT;
    }
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
GetClockModuleIndex (
  IN CONST CHAR8  *Name,
  OUT UINT32      *Index
  )
{
  UINT32  I, Crc32Value;

  if (EFI_ERROR (gBS->CalculateCrc32 ((VOID *)Name, AsciiStrLen (Name), &Crc32Value))) {
    return EFI_NOT_FOUND;
  }

  for (I = 0; I < ARRAY_SIZE (ModuleConfig); I++) {
    // compare CRC32 code first, save compare time
    if (  (Crc32Value == ModuleConfig[I].Crc32)
       && (0 == AsciiStrCmp (Name, ModuleConfig[I].ClockName)))
    {
      *Index = I;
      return EFI_SUCCESS;
    }
  }

  DEBUG ((DEBUG_ERROR, "Fail to find clock config for module %a\n", Name));
  return EFI_NOT_FOUND;
}

STATIC
EFI_STATUS
GetCurrentClockState (
  IN SILICON_CLOCKCTRL_PROTOCOL  *This,
  IN CONST CHAR8                 *ClockName,
  OUT UINT32                     *ClockState
  )
{
  UINT32              Index;
  CLOCKCTRL_INSTANCE  *ClockCtrlInstance;

  ASSERT (ClockState != NULL);

  if (EFI_ERROR (GetClockModuleIndex (ClockName, &Index))) {
    return EFI_NOT_FOUND;
  }

  ClockCtrlInstance = CLOCKCTRL_INSTANCE_FROM_THIS (This);

  *ClockState = (0 != (ClockCtrlInstance->State[Index / 64] & (1UL << (Index % 64))))
        ? CLOCK_ENABLED : CLOCK_DISABLED;

  return EFI_SUCCESS;
}

STATIC
VOID
EnableClock (
  IN  UINT32  Index
  )
{
  UINT32  I;

  for (I = 0; I < ModuleConfig[Index].ConfigNum; I++) {
    MmioAndThenOr32 (
      ModuleConfig[Index].Config[I].RegAddr,
      ~ModuleConfig[Index].Config[I].RegValMask,
      ModuleConfig[Index].Config[I].RegValEnable
      );
  }
}

STATIC
VOID
DisableClock (
  IN  UINT32  Index
  )
{
  UINT32  I;

  for (I = 0; I < ModuleConfig[Index].ConfigNum; I++) {
    MmioAndThenOr32 (
      ModuleConfig[Index].Config[I].RegAddr,
      ~ModuleConfig[Index].Config[I].RegValMask,
      ModuleConfig[Index].Config[I].RegValDisable
      );
  }
}

STATIC
EFI_STATUS
SetClockState (
  IN SILICON_CLOCKCTRL_PROTOCOL  *This,
  IN  CONST CHAR8                *ClockName,
  IN  UINT32                     ClockState
  )
{
  UINT32              Index;
  CLOCKCTRL_INSTANCE  *ClockCtrlInstance;

  if (EFI_ERROR (GetClockModuleIndex (ClockName, &Index))) {
    return EFI_NOT_FOUND;
  }

  ClockCtrlInstance = CLOCKCTRL_INSTANCE_FROM_THIS (This);

  if (ENABLE_CLOCK == ClockState) {
    EnableClock (Index);
    ClockCtrlInstance->State[Index / 64] |= 1UL << (Index % 64);
  } else {
    DisableClock (Index);
    ClockCtrlInstance->State[Index / 64] &= ~(1UL << (Index % 64));
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
SetClockRate (
  IN SILICON_CLOCKCTRL_PROTOCOL  *This,
  IN  CONST CHAR8                *ClockName,
  IN  UINT64                     ClockRate
  )
{
  UINT32  Index;

  if (EFI_ERROR (GetClockModuleIndex (ClockName, &Index))) {
    return EFI_NOT_FOUND;
  }

  if ((Index < ARRAY_SIZE (ModuleConfig)) &&
      (ModuleConfig[Index].Operate != NULL) &&
      (ModuleConfig[Index].Operate->SetRate != NULL))
  {
    return ModuleConfig[Index].Operate->SetRate (ClockRate);
  }

  return EFI_UNSUPPORTED;
}

STATIC
EFI_STATUS
GetCurrentClockRate (
  IN SILICON_CLOCKCTRL_PROTOCOL  *This,
  IN  CONST CHAR8                *ClockName,
  OUT UINT64                     *ClockRate
  )
{
  UINT32  Index;

  if (EFI_ERROR (GetClockModuleIndex (ClockName, &Index))) {
    return EFI_NOT_FOUND;
  }

  if ((Index < ARRAY_SIZE (ModuleConfig)) &&
      (ModuleConfig[Index].Operate != NULL) &&
      (ModuleConfig[Index].Operate->GetRate != NULL))
  {
    return ModuleConfig[Index].Operate->GetRate (ClockRate);
  }

  return EFI_UNSUPPORTED;
}

STATIC
EFI_STATUS
GetMaxClockRate (
  IN SILICON_CLOCKCTRL_PROTOCOL  *This,
  IN  CONST CHAR8                *ClockName,
  OUT UINT64                     *ClockRate
  )
{
  UINT32  Index;

  if (EFI_ERROR (GetClockModuleIndex (ClockName, &Index))) {
    return EFI_NOT_FOUND;
  }

  if ((Index < ARRAY_SIZE (ModuleConfig)) &&
      (ModuleConfig[Index].Operate != NULL) &&
      (ModuleConfig[Index].Operate->GetMaxRate != NULL))
  {
    return ModuleConfig[Index].Operate->GetMaxRate (ClockRate);
  }

  return EFI_UNSUPPORTED;
}

STATIC
EFI_STATUS
GetMinClockRate (
  IN SILICON_CLOCKCTRL_PROTOCOL  *This,
  IN  CONST CHAR8                *ClockName,
  OUT UINT64                     *ClockRate
  )
{
  UINT32  Index;

  if (EFI_ERROR (GetClockModuleIndex (ClockName, &Index))) {
    return EFI_NOT_FOUND;
  }

  if ((Index < ARRAY_SIZE (ModuleConfig)) &&
      (ModuleConfig[Index].Operate != NULL) &&
      (ModuleConfig[Index].Operate->GetMinRate != NULL))
  {
    return ModuleConfig[Index].Operate->GetMinRate (ClockRate);
  }

  return EFI_UNSUPPORTED;
}

STATIC
VOID
ClockCtrlMmioRemap (
  VOID
  )
{
  // Map Clock related controller registers to MMIO space
  MapRegToGcdMmioSpace (K3_APB_CLOCK_BASE, SIZE_4KB);
  MapRegToGcdMmioSpace (K3_APB2_CLOCK_BASE, SIZE_8KB);
  MapRegToGcdMmioSpace (K3_APB_SPARE_BASE, SIZE_4KB);
  MapRegToGcdMmioSpace (K3_MPMU_BASE, SIZE_8KB);
  MapRegToGcdMmioSpace (K3_APMU_BASE, SIZE_4KB);
  MapRegToGcdMmioSpace (K3_RCPU_SYSCTRL_BASE, SIZE_4KB);
  MapRegToGcdMmioSpace (K3_RCPU_I2SCTRL_BASE, SIZE_4KB);
}

/**
  Register K3 silicon clock conctrl Protocol

  @param  ImageHandle   of the loaded driver
  @param  SystemTable   Pointer to the System Table

  @retval EFI_SUCCESS           Protocol registered
  @retval EFI_OUT_OF_RESOURCES  Cannot allocate protocol data structure
  @retval EFI_DEVICE_ERROR      Hardware problems

**/
EFI_STATUS
SpacemitK3ClockDxeInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS          Status;
  CLOCKCTRL_INSTANCE  *ClockCtrlInstance;

  ASSERT_PROTOCOL_ALREADY_INSTALLED (NULL, &gSpacemitSiliconClockCtrlProtocolGuid);

  ClockCtrlInstance = AllocateZeroPool (sizeof (CLOCKCTRL_INSTANCE));
  if (NULL == ClockCtrlInstance) {
    return EFI_OUT_OF_RESOURCES;
  }

  ClockCtrlInstance->Signature = K3_CLOCK_SIGNATURE;

  ClockCtrlInstance->ClockCtrlProtocol.GetClockState   = GetCurrentClockState;
  ClockCtrlInstance->ClockCtrlProtocol.SetClockState   = SetClockState;
  ClockCtrlInstance->ClockCtrlProtocol.GetClockRate    = GetCurrentClockRate;
  ClockCtrlInstance->ClockCtrlProtocol.GetMaxClockRate = GetMaxClockRate;
  ClockCtrlInstance->ClockCtrlProtocol.GetMinClockRate = GetMinClockRate;
  ClockCtrlInstance->ClockCtrlProtocol.SetClockRate    = SetClockRate;

  // Map and initialize all AP I2S assigned-clock state before publishing the protocol.
  ClockCtrlMmioRemap ();
  Status = ApplyI2sBootConfig ();
  ApplyRi2sBootConfig ();
  if (EFI_ERROR (Status)) {
    FreePool (ClockCtrlInstance);
    return Status;
  }

  Status = gBS->InstallProtocolInterface (
                  &ClockCtrlInstance->Handle,
                  &gSpacemitSiliconClockCtrlProtocolGuid,
                  EFI_NATIVE_INTERFACE,
                  &ClockCtrlInstance->ClockCtrlProtocol
                  );
  if (EFI_ERROR (Status)) {
    FreePool (ClockCtrlInstance);
    DEBUG (
      (DEBUG_ERROR,
       "%a: failed to install silicon clock control protocol (Status == %r)\n",
       __FUNCTION__, Status));
  }

  return Status;
}
