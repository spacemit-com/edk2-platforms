/** @file
 *  Spacemit K3 GPU firmware initialization driver.
 *
 *  Copyright (c) 2026, Spacemit Limited. All rights reserved.
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#include <PiDxe.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/PcdLib.h>
#include <Protocol/ClockCtrl.h>

#define K3_GPU_CLOCK_NAME  "GPU"

#define K3_APMU_BASE               (FixedPcdGet64(PcdSpacemitAPMURegBase))
#define K3_GPU_PWR_CTRL            (K3_APMU_BASE + 0x0D0)
#define K3_APMU_POWER_STATUS       (K3_APMU_BASE + 0x0F0)
#define K3_GPU_CLK_RES_CTRL_DIAG   (K3_APMU_BASE + 0x0CC)
#define K3_GPU_PWR_BLK_TMR         (K3_APMU_BASE + 0x0DC)

#define K3_GPU_CLK_EN_BIT          BIT4
#define K3_GPU_RESET_DEASSERT_BIT  BIT1
#define K3_GPU_PWR_ISOB_BIT        BIT1
#define K3_GPU_PWR_HW_MODE_BIT     BIT4
#define K3_GPU_PWR_ON_BIT          BIT0
#define K3_GPU_POWER_TIMEOUT_US    50000
#define K3_GPU_POWER_POLL_US       5
#define K3_GPU_REG_SETTLE_US       2000
#define K3_GPU_CLK_DEFAULT_RATE_HZ 1228800000ULL

STATIC
EFI_STATUS
RequestGpuPowerOffDirect (
  VOID
  )
{
  UINT32  Value;
  UINT32  Loop;

  // Force GPU power-off: clear auto_pwr_on (BIT0) and hw_mode (BIT4).
  Value = MmioRead32 (K3_GPU_PWR_CTRL);
  Value &= ~(K3_GPU_PWR_ON_BIT | K3_GPU_PWR_HW_MODE_BIT);
  MmioWrite32 (K3_GPU_PWR_CTRL, Value);
  gBS->Stall (K3_GPU_REG_SETTLE_US);

  // Wait for GPU power status bit to clear (power OFF confirmed).
  for (Loop = K3_GPU_POWER_TIMEOUT_US / K3_GPU_POWER_POLL_US; Loop > 0; Loop--) {
    Value = MmioRead32 (K3_APMU_POWER_STATUS);
    if ((Value & K3_GPU_PWR_ON_BIT) == 0) {
      return EFI_SUCCESS;
    }
    gBS->Stall (K3_GPU_POWER_POLL_US);
  }

  DEBUG ((DEBUG_ERROR, "%a: GPU power-off timeout: PWR_CTRL=0x%08x PWR_STATUS=0x%08x\n",
          __func__, MmioRead32 (K3_GPU_PWR_CTRL), MmioRead32 (K3_APMU_POWER_STATUS)));
  return EFI_TIMEOUT;
}

STATIC
EFI_STATUS
RequestGpuPowerOnDirect (
  VOID
  )
{
  UINT32  Loop;
  UINT32  Value;

  // Step 1: Set de-isolation (BIT1) + hardware-mode (BIT4) first, per ACPI _GPON.
  Value = MmioRead32 (K3_GPU_PWR_CTRL);
  Value |= K3_GPU_PWR_ISOB_BIT | K3_GPU_PWR_HW_MODE_BIT;
  MmioWrite32 (K3_GPU_PWR_CTRL, Value);
  gBS->Stall (K3_GPU_REG_SETTLE_US);

  // Step 2: Then assert power-on request (BIT0).
  Value = MmioRead32 (K3_GPU_PWR_CTRL);
  Value |= K3_GPU_PWR_ON_BIT;
  MmioWrite32 (K3_GPU_PWR_CTRL, Value);
  gBS->Stall (K3_GPU_REG_SETTLE_US);

  for (Loop = K3_GPU_POWER_TIMEOUT_US / K3_GPU_POWER_POLL_US; Loop > 0; Loop--) {
    Value = MmioRead32 (K3_APMU_POWER_STATUS);
    if ((Value & K3_GPU_PWR_ON_BIT) != 0) {
      return EFI_SUCCESS;
    }
    gBS->Stall (K3_GPU_POWER_POLL_US);
  }

  DEBUG ((DEBUG_ERROR, "%a: GPU power-on timeout: PWR_CTRL=0x%08x PWR_STATUS=0x%08x\n",
          __func__, MmioRead32 (K3_GPU_PWR_CTRL), MmioRead32 (K3_APMU_POWER_STATUS)));
  return EFI_TIMEOUT;
}

EFI_STATUS
EFIAPI
SpacemitK3GpuInitDxeInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                  Status;
  SILICON_CLOCKCTRL_PROTOCOL  *ClockCtrlProtocol;

  Status = gBS->LocateProtocol (
                  &gSpacemitSiliconClockCtrlProtocolGuid,
                  NULL,
                  (VOID **)&ClockCtrlProtocol
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: LocateProtocol(ClockCtrl) failed: %r\n", __func__, Status));
    return Status;
  }

  if ((ClockCtrlProtocol == NULL) ||
      (ClockCtrlProtocol->SetClockRate == NULL))
  {
    DEBUG ((DEBUG_ERROR, "%a: ClockCtrl protocol is incomplete\n", __func__));
    return EFI_UNSUPPORTED;
  }

  // PMU state is prepared directly; no RPMI operation is issued in this ACPI POC.
  MmioWrite32 (K3_GPU_PWR_BLK_TMR, 0xFFFFFFFFU);
  gBS->Stall (K3_GPU_REG_SETTLE_US);

  // Force power-off first to ensure clean state, matching k3-pm_domain.c behavior.
  Status = RequestGpuPowerOffDirect ();
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_WARN, "%a: GPU power-off returned %r (may already be off)\n", __func__, Status));
  }

  Status = RequestGpuPowerOnDirect ();
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: direct GPU power-on failed: %r\n", __func__, Status));
    return Status;
  }

  // Match clk_prepare_enable(): configure the rate first, then enable the gate.
  Status = ClockCtrlProtocol->SetClockRate (
                                ClockCtrlProtocol,
                                K3_GPU_CLOCK_NAME,
                                K3_GPU_CLK_DEFAULT_RATE_HZ
                                );

  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: failed to configure GPU clock rate: %r\n", __func__, Status));
    return Status;
  }
  gBS->Stall (K3_GPU_REG_SETTLE_US);

  MmioOr32 (K3_GPU_CLK_RES_CTRL_DIAG, K3_GPU_CLK_EN_BIT);
  gBS->Stall (K3_GPU_REG_SETTLE_US);

  // Match reset_control_deassert() as a separate operation after clock enable.
  MmioOr32 (K3_GPU_CLK_RES_CTRL_DIAG, K3_GPU_RESET_DEASSERT_BIT);
  gBS->Stall (K3_GPU_REG_SETTLE_US);
  return EFI_SUCCESS;
}
