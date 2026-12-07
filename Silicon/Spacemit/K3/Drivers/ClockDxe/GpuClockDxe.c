/** @file
 *  Spacemit K3 silicon GPU clock driver implementation.
 *
 *  Copyright (c) 2026, Spacemit Limited. All rights reserved.
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#include <Library/DebugLib.h>
#include <Library/IoLib.h>

#include <ClockDxe.h>

#define GPU_CLK_DIV_SHIFT       12
#define GPU_CLK_DIV_WIDTH       3
#define GPU_CLK_MUX_SHIFT       18
#define GPU_CLK_MUX_WIDTH       3
#define GPU_CLK_FC_BIT          BIT15
#define GPU_CLK_FC_TIMEOUT_US   10000

#define PLL1_D2_GATE_BIT        BIT1
#define PLL1_D2_MPMU_GATE_BIT   BIT16

#define GPU_CLK_DEFAULT_DIV_VAL 1
#define GPU_CLK_DEFAULT_MUX_VAL 4
#define GPU_CLK_DEFAULT_RATE_HZ 1228800000ULL

#define GPU_CLK_DIV_MASK \
  (((1U << GPU_CLK_DIV_WIDTH) - 1) << GPU_CLK_DIV_SHIFT)
#define GPU_CLK_MUX_MASK \
  (((1U << GPU_CLK_MUX_WIDTH) - 1) << GPU_CLK_MUX_SHIFT)

STATIC
VOID
EnableGpuClockParents (
  VOID
  )
{
  /*
   * GPU mux index 4 selects pll1_d2 (1228.8 MHz). Enable the APBS
   * divider output gate and MPMU output gate for pll1_d2 before the
   * GPU clock gate is opened.
   */
  MmioOr32 (PLL1_SW_CTRL_REG, PLL1_D2_GATE_BIT);
  MmioOr32 (PMU_ACGR, PLL1_D2_MPMU_GATE_BIT);
}

STATIC
EFI_STATUS
SetGpuClockRate (
  IN UINT64  ClockRate
  )
{
  EFI_STATUS  Status;
  UINT32      Value;

  if (ClockRate != GPU_CLK_DEFAULT_RATE_HZ)
  {
    DEBUG ((DEBUG_ERROR, "%a: unsupported GPU clock request: %Lu\n", __func__, ClockRate));
    return EFI_UNSUPPORTED;
  }

  /*
   * Match the Linux CCF sequence for this mux/div/gate clock. Reparenting
   * and divider changes are separate frequency-change transactions: each
   * update must complete before the next one is issued.
   */
  Value = MmioRead32 (K3_GPU_CLK_RES_CTRL);
  if ((Value & GPU_CLK_MUX_MASK) !=
      (GPU_CLK_DEFAULT_MUX_VAL << GPU_CLK_MUX_SHIFT))
  {
    MmioAndThenOr32 (
                     K3_GPU_CLK_RES_CTRL,
                     ~GPU_CLK_MUX_MASK,
                     GPU_CLK_DEFAULT_MUX_VAL << GPU_CLK_MUX_SHIFT
                     );

    MmioOr32 (K3_GPU_CLK_RES_CTRL, GPU_CLK_FC_BIT);

    Status = PollRegStatus (
               K3_GPU_CLK_RES_CTRL,
               GPU_CLK_FC_BIT,
               0,
               GPU_CLK_FC_TIMEOUT_US
               );
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "%a: GPU mux FC failed: %r, reg=0x%08x\n", __func__, Status, MmioRead32 (K3_GPU_CLK_RES_CTRL)));
      return Status;
    }
  }

  Value = MmioRead32 (K3_GPU_CLK_RES_CTRL);
  if ((Value & GPU_CLK_DIV_MASK) !=
      (GPU_CLK_DEFAULT_DIV_VAL << GPU_CLK_DIV_SHIFT))
  {
    MmioAndThenOr32 (
                     K3_GPU_CLK_RES_CTRL,
                     ~GPU_CLK_DIV_MASK,
                     GPU_CLK_DEFAULT_DIV_VAL << GPU_CLK_DIV_SHIFT
                     );

    MmioOr32 (K3_GPU_CLK_RES_CTRL, GPU_CLK_FC_BIT);

    Status = PollRegStatus (
               K3_GPU_CLK_RES_CTRL,
               GPU_CLK_FC_BIT,
               0,
               GPU_CLK_FC_TIMEOUT_US
               );
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "%a: GPU divider FC failed: %r, reg=0x%08x\n", __func__, Status, MmioRead32 (K3_GPU_CLK_RES_CTRL)));
      return Status;
    }
  }

  EnableGpuClockParents ();
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
GetGpuCurrentClockRate (
  OUT UINT64  *ClockRate
  )
{
  if (ClockRate == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  /* Return the default configured GPU clock rate only. */
  *ClockRate = GPU_CLK_DEFAULT_RATE_HZ;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
GetGpuMaxClockRate (
  OUT UINT64  *ClockRate
  )
{
  if (ClockRate == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *ClockRate = GPU_CLK_DEFAULT_RATE_HZ;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
GetGpuMinClockRate (
  OUT UINT64  *ClockRate
  )
{
  if (ClockRate == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *ClockRate = GPU_CLK_DEFAULT_RATE_HZ;
  return EFI_SUCCESS;
}

CLOCK_RATE_OPERATIONS  GpuClockRateOps = {
  GetGpuCurrentClockRate,
  GetGpuMaxClockRate,
  GetGpuMinClockRate,
  SetGpuClockRate
};
