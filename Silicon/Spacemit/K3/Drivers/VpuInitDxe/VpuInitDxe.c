/** @file
 *  Spacemit K3 VPU firmware initialization driver.
 *
 *  Copyright (c) 2026, Spacemit Limited. All rights reserved.
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#include <PiDxe.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/ClockCtrl.h>

#define K3_VPU_CLOCK_NAME  "VPU"

#define K3_APMU_BASE              (FixedPcdGet64(PcdSpacemitAPMURegBase))
#define K3_VPU_CLK_RES_CTRL       (K3_APMU_BASE + 0x0A4)
#define K3_VPU_PWR_CTRL           (K3_APMU_BASE + 0x0A8)
#define K3_APMU_POWER_STATUS      (K3_APMU_BASE + 0x0F0)

#define K3_VPU_CLK_EN_BIT          BIT3
#define K3_VPU_RESET_DEASSERT_BIT  BIT0
#define K3_VPU_CLK_FC_BIT          BIT21
#define K3_VPU_PWR_ON_BIT          BIT0
#define K3_VPU_PWR_HW_MODE_BIT     BIT4
#define K3_VPU_PWR_SLEEP1_BIT      BIT2
#define K3_VPU_PWR_SLEEP2_BIT      BIT3
#define K3_VPU_PWR_ISOB_BIT        BIT1
#define K3_VPU_PWR_STATUS_BIT      BIT1
#define K3_VPU_POWER_TIMEOUT_US    50000
#define K3_VPU_POWER_POLL_US       5
#define K3_VPU_REG_SETTLE_US       2000
#define K3_VPU_CLK_DEFAULT_RATE_HZ 1000000000ULL

STATIC
EFI_STATUS
RequestVpuPowerOffDirect (
  VOID
  )
{
  UINT32  Loop;
  UINT32  Value;

  // Assert reset and gate the functional clock before removing power.
  MmioAnd32 (
    K3_VPU_CLK_RES_CTRL,
    ~(K3_VPU_RESET_DEASSERT_BIT | K3_VPU_CLK_EN_BIT)
    );
  gBS->Stall (10);

  MmioAnd32 (
    K3_VPU_PWR_CTRL,
    ~(K3_VPU_PWR_ON_BIT | K3_VPU_PWR_HW_MODE_BIT)
    );
  gBS->Stall (K3_VPU_REG_SETTLE_US);

  // Enable isolation.
  MmioAnd32 (K3_VPU_PWR_CTRL, ~K3_VPU_PWR_ISOB_BIT);
  gBS->Stall (15);

  // Power off.
  MmioAnd32 (
    K3_VPU_PWR_CTRL,
    ~(K3_VPU_PWR_SLEEP1_BIT | K3_VPU_PWR_SLEEP2_BIT)
    );
  gBS->Stall (15);

  for (Loop = K3_VPU_POWER_TIMEOUT_US / K3_VPU_POWER_POLL_US; Loop > 0; Loop--) {
    Value = MmioRead32 (K3_APMU_POWER_STATUS);
    if ((Value & K3_VPU_PWR_STATUS_BIT) == 0) {
      return EFI_SUCCESS;
    }

    gBS->Stall (K3_VPU_POWER_POLL_US);
  }

  DEBUG ((DEBUG_ERROR, "%a: VPU power-off timeout: PWR_CTRL=0x%08x PWR_STATUS=0x%08x\n",
          __func__, MmioRead32 (K3_VPU_PWR_CTRL), MmioRead32 (K3_APMU_POWER_STATUS)));
  return EFI_TIMEOUT;
}

STATIC
EFI_STATUS
RequestVpuPowerOnDirect (
  VOID
  )
{
  UINT32  Loop;
  UINT32  Value;

  // VPU_ISOB=1 means active. SLEEP1/SLEEP2 remain clear from the OFF path.
  Value = MmioRead32 (K3_VPU_PWR_CTRL);
  Value |= K3_VPU_PWR_ISOB_BIT | K3_VPU_PWR_HW_MODE_BIT;
  MmioWrite32 (K3_VPU_PWR_CTRL, Value);
  gBS->Stall (K3_VPU_REG_SETTLE_US);

  // Request power-on after mode/isolation have settled.
  Value = MmioRead32 (K3_VPU_PWR_CTRL);
  Value |= K3_VPU_PWR_ON_BIT;
  MmioWrite32 (K3_VPU_PWR_CTRL, Value);
  gBS->Stall (K3_VPU_REG_SETTLE_US);

  for (Loop = K3_VPU_POWER_TIMEOUT_US / K3_VPU_POWER_POLL_US; Loop > 0; Loop--) {
    Value = MmioRead32 (K3_APMU_POWER_STATUS);
    if ((Value & K3_VPU_PWR_STATUS_BIT) != 0) {
      return EFI_SUCCESS;
    }

    gBS->Stall (K3_VPU_POWER_POLL_US);
  }

  DEBUG ((DEBUG_ERROR, "%a: VPU power-on timeout: PWR_CTRL=0x%08x PWR_STATUS=0x%08x\n",
          __func__, MmioRead32 (K3_VPU_PWR_CTRL), MmioRead32 (K3_APMU_POWER_STATUS)));
  return EFI_TIMEOUT;
}

EFI_STATUS
EFIAPI
SpacemitK3VpuInitDxeInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  SILICON_CLOCKCTRL_PROTOCOL  *ClockCtrlProtocol;
  EFI_STATUS                  Status;

  Status = gBS->LocateProtocol (
                  &gSpacemitSiliconClockCtrlProtocolGuid,
                  NULL,
                  (VOID **)&ClockCtrlProtocol
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: LocateProtocol(ClockCtrl) failed: %r\n", __func__, Status));
    return Status;
  }

  if ((ClockCtrlProtocol == NULL) || (ClockCtrlProtocol->SetClockRate == NULL)) {
    DEBUG ((DEBUG_ERROR, "%a: ClockCtrl protocol is incomplete\n", __func__));
    return EFI_UNSUPPORTED;
  }

  // Start from a known power/reset state before handing the device to ACPI.
  Status = RequestVpuPowerOffDirect ();
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: VPU power-off failed: %r\n", __func__, Status));
    return Status;
  }

  Status = RequestVpuPowerOnDirect ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // Clear a stale request, enable the gate, and release reset.
  MmioAnd32 (K3_VPU_CLK_RES_CTRL, ~K3_VPU_CLK_FC_BIT);
  MmioOr32 (K3_VPU_CLK_RES_CTRL, K3_VPU_CLK_EN_BIT);
  gBS->Stall (10);
  MmioOr32 (K3_VPU_CLK_RES_CTRL, K3_VPU_RESET_DEASSERT_BIT);
  gBS->Stall (10);

  Status = ClockCtrlProtocol->SetClockRate (
                                ClockCtrlProtocol,
                                K3_VPU_CLOCK_NAME,
                                K3_VPU_CLK_DEFAULT_RATE_HZ
                                );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: failed to configure VPU clock rate: %r\n", __func__, Status));
    RequestVpuPowerOffDirect ();
    return Status;
  }

  DEBUG ((DEBUG_INFO, "%a: VPU initialized at %Lu Hz\n",
          __func__, K3_VPU_CLK_DEFAULT_RATE_HZ));
  return EFI_SUCCESS;
}
