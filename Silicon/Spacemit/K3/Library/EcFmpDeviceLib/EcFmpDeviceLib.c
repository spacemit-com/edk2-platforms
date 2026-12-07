/** @file
  EC device adapter for upstream FmpDevicePkg/FmpDxe.
  Authentication, MSS1 parsing, ESRT and last-attempt variables belong to FmpDxe.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Uefi.h>
#include <Guid/PlatformHasAcpi.h>
#include <Guid/EventGroup.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/EcPldmUpdateLib.h>
#include <Library/FmpDeviceLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PrintLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/DriverBinding.h>
#include <Protocol/EcHost.h>

#define EC_CHECK_ERROR    0x1800U
#define EC_UPDATE_ERROR   0x1801U
#define EC_RESTORE_ERROR  0x1802U

typedef struct {
  EFI_HANDLE                   Handle;
  SPACEMIT_EC_HOST_PROTOCOL    *Host;
  BOOLEAN                      Busy;
} EC_FMP_CONTEXT;
STATIC EC_FMP_CONTEXT                           *mContext;
STATIC EFI_HANDLE                               mImageHandle;
STATIC BOOLEAN                                  mLocked;
STATIC EFI_EVENT                                mExitEvent;
STATIC FMP_DEVICE_LIB_REGISTER_FMP_INSTALLER    mInstall;
STATIC FMP_DEVICE_LIB_REGISTER_FMP_UNINSTALLER  mUninstall;
extern EFI_GUID                                 gSpacemitK3EcFirmwareImageTypeGuid;

STATIC EFI_STATUS EFIAPI
Supported (
  EFI_DRIVER_BINDING_PROTOCOL  *This,
  EFI_HANDLE                   Controller,
  EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath
  )
{
  SPACEMIT_EC_HOST_PROTOCOL  *Host;
  EFI_STATUS                 Status;

  Status = gBS->OpenProtocol (
                  Controller,
                  &gSpacemitEcHostProtocolGuid,
                  (VOID **)&Host,
                  This->DriverBindingHandle,
                  Controller,
                  EFI_OPEN_PROTOCOL_BY_DRIVER
                  );
  if (!EFI_ERROR (Status)) {
    gBS->CloseProtocol (
           Controller,
           &gSpacemitEcHostProtocolGuid,
           This->DriverBindingHandle,
           Controller
           );
  }

  return Status;
}

STATIC EFI_STATUS EFIAPI
Start (
  EFI_DRIVER_BINDING_PROTOCOL  *This,
  EFI_HANDLE                   Controller,
  EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath
  )
{
  SPACEMIT_EC_HOST_PROTOCOL  *Host;
  EFI_STATUS                 Status;

  if ((mInstall == NULL) || (mUninstall == NULL)) {
    return EFI_NOT_READY;
  }

  Status = gBS->OpenProtocol (
                  Controller,
                  &gSpacemitEcHostProtocolGuid,
                  (VOID **)&Host,
                  This->DriverBindingHandle,
                  Controller,
                  EFI_OPEN_PROTOCOL_BY_DRIVER
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = mInstall (Controller);
  if (EFI_ERROR (Status)) {
    gBS->CloseProtocol (
           Controller,
           &gSpacemitEcHostProtocolGuid,
           This->DriverBindingHandle,
           Controller
           );
  }

  return Status;
}

STATIC EFI_STATUS EFIAPI
Stop (
  EFI_DRIVER_BINDING_PROTOCOL  *This,
  EFI_HANDLE                   Controller,
  UINTN                        NumberOfChildren,
  EFI_HANDLE                   *ChildHandleBuffer
  )
{
  EFI_STATUS  Status;

  if (NumberOfChildren != 0) {
    return EFI_UNSUPPORTED;
  }

  if ((mContext != NULL) && mContext->Busy) {
    return EFI_NOT_READY;
  }

  Status = mUninstall (Controller);
  if (!EFI_ERROR (Status)) {
    Status = gBS->CloseProtocol (
                    Controller,
                    &gSpacemitEcHostProtocolGuid,
                    This->DriverBindingHandle,
                    Controller
                    );
  }

  return Status;
}

STATIC EFI_DRIVER_BINDING_PROTOCOL  mBinding = {
  Supported, Start, Stop, 0x10, NULL, NULL
};
STATIC VOID EFIAPI
EcFmpExitBootServices (
  EFI_EVENT  Event,
  VOID       *Context
  )
{
  // Logical provider lock only: no flash operation, polling or variable writes.
  mLocked = TRUE;
}

EFI_STATUS EFIAPI
EcFmpDeviceLibConstructor (
  EFI_HANDLE        ImageHandle,
  EFI_SYSTEM_TABLE  *SystemTable
  )
{
  mImageHandle = ImageHandle;
  return gBS->CreateEventEx (
                EVT_NOTIFY_SIGNAL,
                TPL_CALLBACK,
                EcFmpExitBootServices,
                NULL,
                &gEfiEventExitBootServicesGuid,
                &mExitEvent
                );
}

EFI_STATUS EFIAPI
EcFmpDeviceLibDestructor (
  EFI_HANDLE        ImageHandle,
  EFI_SYSTEM_TABLE  *SystemTable
  )
{
  // Also runs if driver entry fails after construction. Never leave an event
  // pointing into an image that the dispatcher is about to unload.
  if (mExitEvent != NULL) {
    gBS->CloseEvent (mExitEvent);
    mExitEvent = NULL;
  }

  return EFI_SUCCESS;
}

EFI_STATUS EFIAPI
RegisterFmpInstaller (
  FMP_DEVICE_LIB_REGISTER_FMP_INSTALLER  Installer
  )
{
  if (Installer == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  mInstall = Installer;
  return EFI_SUCCESS;
}

EFI_STATUS EFIAPI
RegisterFmpUninstaller (
  FMP_DEVICE_LIB_REGISTER_FMP_UNINSTALLER  Uninstaller
  )
{
  EFI_STATUS  Status;
  EFI_HANDLE  *Handles;
  EFI_HANDLE  Drivers[2];
  UINTN       Count;
  UINTN       Index;

  if (Uninstaller == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  mUninstall                   = Uninstaller;
  mBinding.ImageHandle         = mImageHandle;
  mBinding.DriverBindingHandle = mImageHandle;
  Status                       = gBS->InstallProtocolInterface (
                                        &mBinding.DriverBindingHandle,
                                        &gEfiDriverBindingProtocolGuid,
                                        EFI_NATIVE_INTERFACE,
                                        &mBinding
                                        );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // These fixed controller handles need not have a DevicePath. Explicitly
  // connect this driver so Shell FMP discovery does not depend on BDS heuristics.
  Drivers[0] = mImageHandle;
  Drivers[1] = NULL;
  Status     = gBS->LocateHandleBuffer (
                      ByProtocol,
                      &gSpacemitEcHostProtocolGuid,
                      NULL,
                      &Count,
                      &Handles
                      );
  if (!EFI_ERROR (Status)) {
    for (Index = 0; Index < Count; Index++) {
      Status = gBS->ConnectController (Handles[Index], Drivers, NULL, FALSE);
      if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "EcFmpDeviceLib: connect failed: %r\n", Status));
      }
    }

    FreePool (Handles);
  }

  // Keep DriverBinding registered for subsequent connects even if one fails.
  return EFI_SUCCESS;
}

EFI_STATUS EFIAPI
FmpDeviceSetContext (
  EFI_HANDLE  Handle,
  VOID        **Context
  )
{
  EC_FMP_CONTEXT  *C;
  EFI_STATUS      Status;

  if (Context == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  C = *Context;
  if (Handle == NULL) {
    if ((C != NULL) && C->Busy) {
      return EFI_NOT_READY;
    }

    if (mContext == C) {
      mContext = NULL;
    }

    if (C != NULL) {
      FreePool (C);
    }

    *Context = NULL;
    return EFI_SUCCESS;
  }

  if (C == NULL) {
    C = AllocateZeroPool (sizeof (*C));
    if (C == NULL) {
      return EFI_OUT_OF_RESOURCES;
    }

    C->Handle = Handle;
    Status    = gBS->HandleProtocol (Handle, &gSpacemitEcHostProtocolGuid, (VOID **)&C->Host);
    if (EFI_ERROR (Status)) {
      FreePool (C);
      return Status;
    }

    *Context = C;
  }

  if (C->Handle != Handle) {
    return EFI_INVALID_PARAMETER;
  }

  mContext = C;
  return EFI_SUCCESS;
}

STATIC EFI_STATUS
QueryVersion (
  EC_FIRMWARE_INFO  *Info
  )
{
  UINT8       Major;
  UINT8       Minor;
  EFI_STATUS  Status;

  if ((mContext == NULL) || mContext->Busy) {
    return EFI_NOT_READY;
  }

  mContext->Busy = TRUE;
  ZeroMem (Info, sizeof (*Info));
  // OEM 0x90 returns the compiled running version without claiming ACPI or
  // changing the normal host interface, including on pre-session EC firmware.
  Status = mContext->Host->GetVersion (mContext->Host, &Major, &Minor);
  if (!EFI_ERROR (Status)) {
    Info->Version = ((UINT32)Major << 8) | Minor;
    UnicodeSPrint (Info->VersionName, sizeof (Info->VersionName), L"V%02X.%02X", Major, Minor);
  }

  mContext->Busy = FALSE;
  // UNSUPPORTED would tell FmpDxe to substitute an NV target as active version.
  return EFI_ERROR (Status) ? EFI_DEVICE_ERROR : EFI_SUCCESS;
}

EFI_STATUS EFIAPI
FmpDeviceGetSize (
  UINTN  *Size
  )
{
  if (Size == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *Size = 0; // GetFirmwareParameters does not describe the stored image length.
  return EFI_SUCCESS;
}

EFI_STATUS EFIAPI
FmpDeviceGetImageTypeIdGuidPtr (
  EFI_GUID  **Guid
  )
{
  if (Guid == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *Guid = &gSpacemitK3EcFirmwareImageTypeGuid;
  return EFI_SUCCESS;
}

EFI_STATUS EFIAPI
FmpDeviceGetAttributes (
  UINT64  *SupportedAttributes,
  UINT64  *Setting
  )
{
  EC_HOST_CAPABILITIES  Caps;
  VOID                  *Acpi;
  EFI_STATUS            Status;

  if ((SupportedAttributes == NULL) || (Setting == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  *SupportedAttributes = IMAGE_ATTRIBUTE_IMAGE_UPDATABLE | IMAGE_ATTRIBUTE_AUTHENTICATION_REQUIRED |
                         IMAGE_ATTRIBUTE_IN_USE;
  *Setting = IMAGE_ATTRIBUTE_AUTHENTICATION_REQUIRED | IMAGE_ATTRIBUTE_IN_USE;
  if (!mLocked && PcdGetBool (PcdEcFmpMaintenanceEnable) &&
      (mContext != NULL) && !mContext->Busy)
  {
    Status = mContext->Host->GetCapabilities (mContext->Host, &Caps);
    if (!EFI_ERROR (Status) && ((Caps.Revision != 0) ||
                                !EFI_ERROR (gBS->LocateProtocol (&gEdkiiPlatformHasAcpiGuid, NULL, &Acpi))))
    {
      *Setting |= IMAGE_ATTRIBUTE_IMAGE_UPDATABLE;
    }
  }

  return EFI_SUCCESS;
}

EFI_STATUS EFIAPI
FmpDeviceGetLowestSupportedVersion (
  UINT32  *Version
  )
{
  if (Version == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // The device has no monotonic rollback fuse. FmpDxe applies its signed MSS1
  // LSV and platform/NV policy; do not claim EC-enforced rollback protection.
  return EFI_UNSUPPORTED;
}

EFI_STATUS EFIAPI
FmpDeviceGetVersion (
  UINT32  *Version
  )
{
  EC_FIRMWARE_INFO  Info;
  EFI_STATUS        Status;

  if (Version == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *Version = 0;
  Status   = QueryVersion (&Info);
  if (!EFI_ERROR (Status)) {
    *Version = Info.Version;
  }

  return Status;
}

EFI_STATUS EFIAPI
FmpDeviceGetVersionString (
  CHAR16  **VersionString
  )
{
  EC_FIRMWARE_INFO  Info;
  EFI_STATUS        Status;

  if (VersionString == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *VersionString = NULL;
  Status         = QueryVersion (&Info);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  *VersionString = AllocateCopyPool (StrSize (Info.VersionName), Info.VersionName);
  return (*VersionString == NULL) ? EFI_OUT_OF_RESOURCES : EFI_SUCCESS;
}

EFI_STATUS EFIAPI
FmpDeviceGetHardwareInstance (
  UINT64  *HardwareInstance
  )
{
  if (HardwareInstance == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *HardwareInstance = 0; // One fixed EC; preserve the existing capsule instance.
  return EFI_SUCCESS;
}

EFI_STATUS EFIAPI
FmpDeviceGetImage (
  VOID   *Image,
  UINTN  *ImageSize
  )
{
  return EFI_UNSUPPORTED;
}

EFI_STATUS EFIAPI
FmpDeviceCheckImageWithStatus (
  CONST VOID  *Image,
  UINTN       ImageSize,
  UINT32      *ImageUpdatable,
  UINT32      *LastAttemptStatus
  )
{
  STATIC CONST UINT8  Magic[8] = { 0xE1, 0x00, 'i', 'm', 'a', 'g', 'e', 0x01 };

  if ((Image == NULL) || (ImageUpdatable == NULL) || (LastAttemptStatus == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  *LastAttemptStatus = EC_CHECK_ERROR;
  *ImageUpdatable    = IMAGE_UPDATABLE_INVALID_TYPE;
  if (mLocked) {
    return EFI_WRITE_PROTECTED;
  }

  if ((ImageSize < 0x40) || (ImageSize > EC_HOST_MAX_IMAGE_SIZE) ||
      ((ImageSize & 3) != 0) || (CompareMem (Image, Magic, sizeof (Magic)) != 0))
  {
    return EFI_SUCCESS;
  }

  *ImageUpdatable    = IMAGE_UPDATABLE_VALID;
  *LastAttemptStatus = 0;
  return EFI_SUCCESS;
}

EFI_STATUS EFIAPI
FmpDeviceCheckImage (
  CONST VOID  *Image,
  UINTN       ImageSize,
  UINT32      *ImageUpdatable
  )
{
  UINT32  LastAttempt;

  return FmpDeviceCheckImageWithStatus (Image, ImageSize, ImageUpdatable, &LastAttempt);
}

EFI_STATUS EFIAPI
FmpDeviceSetImageWithStatus (
  CONST VOID                                     *Image,
  UINTN                                          ImageSize,
  CONST VOID                                     *VendorCode,
  EFI_FIRMWARE_MANAGEMENT_UPDATE_IMAGE_PROGRESS  Progress,
  UINT32                                         CapsuleFwVersion,
  CHAR16                                         **AbortReason,
  UINT32                                         *LastAttemptStatus
  )
{
  EC_HOST_SESSION  Session;
  EFI_STATUS       Status;
  EFI_STATUS       ReleaseStatus;
  UINT32           Updatable;

  if ((AbortReason == NULL) || (LastAttemptStatus == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  *AbortReason       = NULL;
  *LastAttemptStatus = EC_UPDATE_ERROR;
  Status             = FmpDeviceCheckImage (Image, ImageSize, &Updatable);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (Updatable != IMAGE_UPDATABLE_VALID) {
    return EFI_ABORTED;
  }

  if ((VendorCode != NULL) || ((CapsuleFwVersion & 0xFFFF0000U) != 0) ||
      (CapsuleFwVersion == 0))
  {
    return EFI_INVALID_PARAMETER;
  }

  if ((mContext == NULL) || mContext->Busy) {
    return EFI_NOT_READY;
  }

  mContext->Busy = TRUE;
  Status         = mContext->Host->AcquireUpdate (mContext->Host, &Session);
  if (!EFI_ERROR (Status)) {
    Status = EcPldmUpdateFirmware (
               mContext->Host,
               &Session,
               Image,
               ImageSize,
               CapsuleFwVersion,
               Progress,
               AbortReason
               );

    ReleaseStatus = mContext->Host->ReleaseUpdate (mContext->Host, &Session);
    if (EFI_ERROR (ReleaseStatus)) {
      *LastAttemptStatus = EC_RESTORE_ERROR;
      // Successful activation alone is not a successful completed operation.
      if (!EFI_ERROR (Status)) {
        Status = ReleaseStatus;
      }
    }
  }

  mContext->Busy = FALSE;
  if (!EFI_ERROR (Status)) {
    *LastAttemptStatus = 0;
  }

  return Status;
}

EFI_STATUS EFIAPI
FmpDeviceSetImage (
  CONST VOID                                     *Image,
  UINTN                                          ImageSize,
  CONST VOID                                     *VendorCode,
  EFI_FIRMWARE_MANAGEMENT_UPDATE_IMAGE_PROGRESS  Progress,
  UINT32                                         CapsuleFwVersion,
  CHAR16                                         **AbortReason
  )
{
  UINT32  LastAttempt;

  return FmpDeviceSetImageWithStatus (
           Image,
           ImageSize,
           VendorCode,
           Progress,
           CapsuleFwVersion,
           AbortReason,
           &LastAttempt
           );
}

EFI_STATUS EFIAPI
FmpDeviceLock (
  VOID
  )
{
  // EBS policy lock for this UEFI provider only. This is not a device-enforced
  // flash lock and does not authenticate direct EC/PLDM clients in the OS.
  mLocked = TRUE;
  return EFI_SUCCESS;
}
