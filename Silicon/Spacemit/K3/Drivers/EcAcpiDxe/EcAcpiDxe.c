/** @file
  Runtime ACPI client of the EC Host protocol.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Uefi.h>
#include <Guid/EventGroup.h>
#include <Library/DebugLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/EcHost.h>

STATIC SPACEMIT_EC_HOST_PROTOCOL  *mHost;
STATIC EFI_EVENT                  mReadyEvent;

STATIC VOID EFIAPI
ReadyToBoot (
  EFI_EVENT  Event,
  VOID       *Context
  )
{
  EFI_STATUS  Status;

  Status = mHost->PrepareAcpiHandoff (mHost);
  // If a Shell update owns the EC, Host completes this handoff on release.
  if (EFI_ERROR (Status) && (Status != EFI_NOT_READY)) {
    DEBUG ((DEBUG_ERROR, "EcAcpiDxe: OS handoff failed: %r\n", Status));
  }
}

EFI_STATUS EFIAPI
EcAcpiDxeEntryPoint (
  EFI_HANDLE        ImageHandle,
  EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;

  Status = gBS->LocateProtocol (&gSpacemitEcHostProtocolGuid, NULL, (VOID **)&mHost);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = mHost->ClaimAcpi (mHost);
  if (EFI_ERROR (Status) && (Status != EFI_NOT_READY)) {
    return Status;
  }

  Status = EFI_SUCCESS;
  if (PcdGetBool (PcdEspiAcpiNativeHandoffEnable)) {
    Status = gBS->CreateEventEx (
                    EVT_NOTIFY_SIGNAL,
                    TPL_CALLBACK,
                    ReadyToBoot,
                    NULL,
                    &gEfiEventReadyToBootGuid,
                    &mReadyEvent
                    );
  }

  return Status;
}
