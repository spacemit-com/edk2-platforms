/** @file
 *  IoLib override for the SpacemiT eSPI I/O window.
 *
 *  Maps the byte I/O operations used by Ps2KeyboardDxe to the eSPI host
 *  protocol.  The standard
 *  RISC-V BaseIoLibIntrinsic instance intentionally asserts for CPU I/O
 *  ports, so this component override supplies exactly the two operations used
 *  by the current Ps2KeyboardDxe.  It is scoped to that module in the DSC; a
 *  future dependency on another IoLib symbol will fail at link time rather
 *  than silently using native CPU I/O on RISC-V.
 *
 *  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 **/

#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/Espi.h>

STATIC SPACEMIT_ESPI_PROTOCOL  *mEspi;

EFI_STATUS
EFIAPI
EspiIoLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;

  Status = gBS->LocateProtocol (
                  &gSpacemitEspiProtocolGuid,
                  NULL,
                  (VOID **)&mEspi
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((
      DEBUG_ERROR,
      "EspiIoLib: eSPI protocol unavailable: %r\n",
      Status
      ));
  }

  return Status;
}

UINT8
EFIAPI
IoRead8 (
  IN UINTN  Port
  )
{
  EFI_STATUS  Status;
  UINT8       Value;

  if ((mEspi == NULL) || (Port > MAX_UINT16)) {
    ASSERT (FALSE);
    return MAX_UINT8;
  }

  Status = mEspi->IoRead8 (mEspi, (UINT16)Port, &Value);
  if (EFI_ERROR (Status)) {
    DEBUG ((
      DEBUG_ERROR,
      "EspiIoLib: IoRead8(0x%Lx) failed: %r\n",
      (UINT64)Port,
      Status
      ));
    return MAX_UINT8;
  }

  return Value;
}

UINT8
EFIAPI
IoWrite8 (
  IN UINTN  Port,
  IN UINT8  Value
  )
{
  EFI_STATUS  Status;

  if ((mEspi == NULL) || (Port > MAX_UINT16)) {
    ASSERT (FALSE);
    return Value;
  }

  Status = mEspi->IoWrite8 (mEspi, (UINT16)Port, Value);
  if (EFI_ERROR (Status)) {
    DEBUG ((
      DEBUG_ERROR,
      "EspiIoLib: IoWrite8(0x%Lx) failed: %r\n",
      (UINT64)Port,
      Status
      ));
  }

  return Value;
}
