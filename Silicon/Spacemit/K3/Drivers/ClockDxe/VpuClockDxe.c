/** @file
 *  Spacemit K3 silicon VPU clock driver implementation.
 *
 *  Copyright (c) 2026, Spacemit Limited. All rights reserved.
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 **/

#include <Library/DebugLib.h>
#include <Library/IoLib.h>

#include <ClockDxe.h>

#define VPU_CLK_DIV_SHIFT       13
#define VPU_CLK_DIV_WIDTH       3
#define VPU_CLK_MUX_SHIFT       10
#define VPU_CLK_MUX_WIDTH       3
#define VPU_CLK_FC_BIT          BIT21
#define VPU_CLK_FC_TIMEOUT_US   10000

#define PLL2_D3_GATE_BIT        BIT2

#define VPU_CLK_DEFAULT_DIV_VAL 0
#define VPU_CLK_DEFAULT_MUX_VAL 5
#define VPU_CLK_DEFAULT_RATE_HZ 1000000000ULL

#define VPU_CLK_DIV_MASK \
  (((1U << VPU_CLK_DIV_WIDTH) - 1) << VPU_CLK_DIV_SHIFT)
#define VPU_CLK_MUX_MASK \
  (((1U << VPU_CLK_MUX_WIDTH) - 1) << VPU_CLK_MUX_SHIFT)

STATIC
EFI_STATUS
SetVpuClockRate (
  IN UINT64  ClockRate
  )
{
  EFI_STATUS  Status;
  UINT32      Value;

  if (ClockRate != VPU_CLK_DEFAULT_RATE_HZ) {
    DEBUG ((DEBUG_ERROR, "%a: unsupported VPU clock request: %Lu\n", __func__, ClockRate));
    return EFI_UNSUPPORTED;
  }

  // VPU mux index 5 selects pll2_d3 (1 GHz); enable its parent gate first.
  MmioOr32 (PLL2_SW_CTRL_REG, PLL2_D3_GATE_BIT);

  // Match Linux CCF: update mux and divider in separate FC transactions.
  Value = MmioRead32 (K3_VPU_CLK_RES_CTRL);
  if ((Value & VPU_CLK_MUX_MASK) !=
      (VPU_CLK_DEFAULT_MUX_VAL << VPU_CLK_MUX_SHIFT))
  {
    MmioAndThenOr32 (
                     K3_VPU_CLK_RES_CTRL,
                     ~VPU_CLK_MUX_MASK,
                     VPU_CLK_DEFAULT_MUX_VAL << VPU_CLK_MUX_SHIFT
                     );
    MmioOr32 (K3_VPU_CLK_RES_CTRL, VPU_CLK_FC_BIT);

    Status = PollRegStatus (
               K3_VPU_CLK_RES_CTRL,
               VPU_CLK_FC_BIT,
               0,
               VPU_CLK_FC_TIMEOUT_US
               );
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "%a: VPU mux FC failed: %r, reg=0x%08x\n",
              __func__, Status, MmioRead32 (K3_VPU_CLK_RES_CTRL)));
      return Status;
    }
  }

  Value = MmioRead32 (K3_VPU_CLK_RES_CTRL);
  if ((Value & VPU_CLK_DIV_MASK) !=
      (VPU_CLK_DEFAULT_DIV_VAL << VPU_CLK_DIV_SHIFT))
  {
    MmioAndThenOr32 (
                     K3_VPU_CLK_RES_CTRL,
                     ~VPU_CLK_DIV_MASK,
                     VPU_CLK_DEFAULT_DIV_VAL << VPU_CLK_DIV_SHIFT
                     );
    MmioOr32 (K3_VPU_CLK_RES_CTRL, VPU_CLK_FC_BIT);

    Status = PollRegStatus (
               K3_VPU_CLK_RES_CTRL,
               VPU_CLK_FC_BIT,
               0,
               VPU_CLK_FC_TIMEOUT_US
               );
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "%a: VPU divider FC failed: %r, reg=0x%08x\n",
              __func__, Status, MmioRead32 (K3_VPU_CLK_RES_CTRL)));
      return Status;
    }
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
GetVpuClockRate (
  OUT UINT64  *ClockRate
  )
{
  if (ClockRate == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *ClockRate = VPU_CLK_DEFAULT_RATE_HZ;
  return EFI_SUCCESS;
}

CLOCK_RATE_OPERATIONS  VpuClockRateOps = {
  GetVpuClockRate,
  GetVpuClockRate,
  GetVpuClockRate,
  SetVpuClockRate
};
