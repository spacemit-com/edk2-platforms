/** @file
  Generic K3 AP I2S pinctrl consumer.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Library/DebugLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/PinCtrl.h>

#include "I2sDxe.h"

EFI_STATUS
EFIAPI
SpacemitI2sDxeInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                Status;
  EFI_STATUS                InstanceStatus;
  SILICON_PINCTRL_PROTOCOL  *PinCtrl;
  UINT8                     EnableMask;
  UINT32                    Instance;

  EnableMask = PcdGet8 (PcdSpacemitI2sEnableMask);
  DEBUG ((DEBUG_INFO, "I2S: enable mask=0x%02x\n", EnableMask));
  if ((EnableMask & ~K3_I2S_INSTANCE_MASK) != 0) {
    DEBUG ((DEBUG_ERROR, "I2S: invalid enable mask=0x%02x\n", EnableMask));
    return EFI_INVALID_PARAMETER;
  }

  Status = gBS->LocateProtocol (
                         &gSpacemitSiliconPinCtrlProtocolGuid,
                         NULL,
                         (VOID **)&PinCtrl
                         );
  if (EFI_ERROR (Status) || (PinCtrl == NULL) || (PinCtrl->ApplyStateById == NULL)) {
    DEBUG ((DEBUG_ERROR, "I2S: PinCtrl protocol is unavailable (%r)\n", Status));
    return EFI_NOT_FOUND;
  }

  for (Instance = 0; Instance < K3_I2S_INSTANCE_COUNT; Instance++) {
    if ((EnableMask & (1U << Instance)) == 0) {
      DEBUG ((DEBUG_INFO, "I2S%u skipped\n", Instance));
      continue;
    }

    InstanceStatus = PinCtrl->ApplyStateById (
                                      PinCtrl,
                                      "i2s",
                                      Instance,
                                      NULL,
                                      PINCTRL_STATE_DEFAULT
                                      );
    if (EFI_ERROR (InstanceStatus)) {
      DEBUG ((DEBUG_ERROR, "I2S%u pinctrl apply failed (%r)\n", Instance, InstanceStatus));
      return InstanceStatus;
    }

    DEBUG ((DEBUG_INFO, "I2S%u pinctrl applied\n", Instance));
  }

  return EFI_SUCCESS;
}
