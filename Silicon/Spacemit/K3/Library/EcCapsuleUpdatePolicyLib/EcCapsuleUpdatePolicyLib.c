/** @file
  Explicit pre-OS EC maintenance policy. No runtime sensor values are invented.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Uefi.h>
#include <Library/CapsuleUpdatePolicyLib.h>
#include <Library/PcdLib.h>

EFI_STATUS EFIAPI
CheckSystemPower (
  BOOLEAN  *Good
  )
{
  if (Good == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Platform integration must approve the maintenance power arrangement.
  // Battery products should replace this with their live power policy.
  *Good = PcdGetBool (PcdEcFmpMaintenancePowerApproved);
  return EFI_SUCCESS;
}

EFI_STATUS EFIAPI
CheckSystemThermal (
  BOOLEAN  *Good
  )
{
  if (Good == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // This policy permits only the explicitly provisioned maintenance build.
  *Good = PcdGetBool (PcdEcFmpMaintenanceEnable);
  return EFI_SUCCESS;
}

EFI_STATUS EFIAPI
CheckSystemEnvironment (
  BOOLEAN  *Good
  )
{
  if (Good == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *Good = PcdGetBool (PcdEcFmpMaintenanceEnable);
  return EFI_SUCCESS;
}

BOOLEAN EFIAPI
IsLowestSupportedVersionCheckRequired (
  VOID
  )
{
  return TRUE;
}

BOOLEAN EFIAPI
IsLockFmpDeviceAtLockEventGuidRequired (
  VOID
  )
{
  // Upstream FmpDxe's normal policy locks its state variables immediately.
  // Its documented servicing policy skips those locks, allowing signed Shell
  // updates to record status/LSV. The EC adapter independently closes at EBS.
  return !PcdGetBool (PcdEcFmpMaintenanceEnable);
}
