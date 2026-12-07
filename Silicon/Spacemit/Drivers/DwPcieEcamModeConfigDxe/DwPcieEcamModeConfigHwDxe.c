/** @file
  A DXE driver to configure PcdDwPcieEcamMode to DwPcieEcamModeHw.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <Library/DebugLib.h>
#include <Library/DesignWarePcieEcamModeLib.h>

EFI_STATUS
EFIAPI
DwPcieEcamModeConfigHwDxeInit (
  IN EFI_HANDLE         ImageHandle,
  IN EFI_SYSTEM_TABLE   *SystemTable
  )
{
  EFI_STATUS    Status;

  Status = DwPcieEcamModeSet (DwPcieEcamModeHw);
  if (Status != EFI_SUCCESS) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Failed to configure DwPcieEcamMode to Hw\n",
      __func__
      ));
    return Status;
  }

  Status = DwPcieEcamModeConfigDone ();
  if (Status != EFI_SUCCESS) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Failed to indicate that DwPcieEcamMode has been configured done\n",
      __func__
      ));
    return Status;
  }

  return EFI_SUCCESS;
}
