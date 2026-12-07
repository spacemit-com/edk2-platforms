/** @file
  Virtual I2C master backed by the EC mode-neutral I2C service.

  The EC owns bus electrical configuration. This adapter exposes one fixed
  board-enumerated device to the standard PI I2cHost/I2cBus drivers. Requests
  started by I2cHost at TPL_NOTIFY are deferred to TPL_CALLBACK; EC port polling
  never runs at TPL_NOTIFY. All interfaces are boot-services-only.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Uefi.h>
#include <Guid/EventGroup.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/DevicePathLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Protocol/EcHost.h>
#include <Protocol/I2cMaster.h>
#include <Protocol/I2cEnumerate.h>
#include <Protocol/I2cBusConfigurationManagement.h>

extern EFI_GUID  gSpacemitEcI2cControllerGuid;

typedef struct {
  EFI_I2C_MASTER_PROTOCOL                          Master;
  EFI_I2C_ENUMERATE_PROTOCOL                       Enumerate;
  EFI_I2C_BUS_CONFIGURATION_MANAGEMENT_PROTOCOL    Configuration;
  EFI_I2C_DEVICE                                   Device;
  SPACEMIT_EC_HOST_PROTOCOL                        *Ec;
  EFI_EVENT                                        Worker;
  EFI_EVENT                                        ExitEvent;
  EFI_EVENT                                        Completion;
  EFI_STATUS                                       *CompletionStatus;
  EFI_I2C_REQUEST_PACKET                           *Request;
  UINTN                                            Address;
  BOOLEAN                                          Pending;
  BOOLEAN                                          Exiting;
} EC_I2C_CONTEXT;
#define CONTEXT(a, Field)  BASE_CR (a, EC_I2C_CONTEXT, Field)

STATIC CONST EFI_I2C_CONTROLLER_CAPABILITIES  mCapabilities = {
  sizeof (EFI_I2C_CONTROLLER_CAPABILITIES),
  EC_HOST_I2C_MAX_BYTES,
  EC_HOST_I2C_MAX_BYTES,
  2 * EC_HOST_I2C_MAX_BYTES
};

/**
  Validate a PI request packet against the EC transfer limits.

  @param[in] Address  PI I2C slave address.
  @param[in] Request  Request packet to validate.

  @retval EFI_SUCCESS            The packet can be transferred by the EC.
  @retval EFI_NOT_FOUND          A reserved 7-bit address bit is set.
  @retval EFI_UNSUPPORTED        The address mode or operation is unsupported.
  @retval EFI_INVALID_PARAMETER  The packet is malformed.
**/
STATIC
EFI_STATUS
ValidateRequest (
  IN UINTN                   Address,
  IN EFI_I2C_REQUEST_PACKET  *Request
  )
{
  UINTN  Index;

  if ((Request == NULL) || (Request->OperationCount == 0)) {
    return EFI_INVALID_PARAMETER;
  }

  if ((Address & I2C_ADDRESSING_10_BIT) != 0) {
    return EFI_UNSUPPORTED;
  }

  if (Address > 0x7F) {
    return EFI_NOT_FOUND;
  }

  if (Request->OperationCount > 2) {
    return EFI_UNSUPPORTED;
  }

  for (Index = 0; Index < Request->OperationCount; Index++) {
    if ((Request->Operation[Index].Flags & ~I2C_FLAG_READ) != 0) {
      return EFI_UNSUPPORTED;
    }

    if ((Request->Operation[Index].LengthInBytes == 0) ||
        (Request->Operation[Index].Buffer == NULL))
    {
      return EFI_INVALID_PARAMETER;
    }

    if (Request->Operation[Index].LengthInBytes > EC_HOST_I2C_MAX_BYTES) {
      return EFI_BAD_BUFFER_SIZE;
    }
  }

  if ((Request->OperationCount == 2) &&
      ((Request->Operation[0].Flags != 0) ||
       (Request->Operation[1].Flags != I2C_FLAG_READ)))
  {
    return EFI_UNSUPPORTED;
  }

  return EFI_SUCCESS;
}

/**
  Execute a validated request through the EC service.

  @param[in] Context  EC I2C adapter context.
  @param[in] Address  Seven-bit I2C slave address.
  @param[in] Request  Validated request packet.

  @return EC transfer completion status.
**/
STATIC
EFI_STATUS
Transfer (
  IN EC_I2C_CONTEXT          *Context,
  IN UINTN                   Address,
  IN EFI_I2C_REQUEST_PACKET  *Request
  )
{
  EFI_I2C_OPERATION  *First;
  UINTN              WriteSize;
  UINTN              ReadSize;
  UINT8              *WriteData;
  UINT8              *ReadData;

  First     = &Request->Operation[0];
  WriteSize = 0;
  ReadSize  = 0;
  WriteData = NULL;
  ReadData  = NULL;
  if (First->Flags == I2C_FLAG_READ) {
    ReadSize = First->LengthInBytes;
    ReadData = First->Buffer;
  } else {
    WriteSize = First->LengthInBytes;
    WriteData = First->Buffer;
    if (Request->OperationCount == 2) {
      ReadSize = Request->Operation[1].LengthInBytes;
      ReadData = Request->Operation[1].Buffer;
    }
  }

  return Context->Ec->I2cTransfer (
                        Context->Ec,
                        PcdGet8 (PcdEcI2cBusNumber),
                        (UINT8)Address,
                        WriteSize,
                        WriteData,
                        ReadSize,
                        ReadData
                        );
}

/**
  Complete the pending asynchronous request and then signal its event.

  @param[in] Event    Worker event, unused.
  @param[in] Context  EC I2C adapter context.
**/
STATIC
VOID
EFIAPI
CompleteRequest (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  EC_I2C_CONTEXT  *AdapterContext;
  EFI_EVENT       Completion;
  EFI_STATUS      *CompletionStatus;
  EFI_STATUS      Status;

  AdapterContext = Context;
  if (!AdapterContext->Pending || (AdapterContext->Completion == NULL)) {
    return;
  }

  Status = EFI_ABORTED;
  if (!AdapterContext->Exiting) {
    Status = ValidateRequest (AdapterContext->Address, AdapterContext->Request);
    if (!EFI_ERROR (Status)) {
      Status = Transfer (AdapterContext, AdapterContext->Address, AdapterContext->Request);
    }
  }

  Completion                       = AdapterContext->Completion;
  CompletionStatus                 = AdapterContext->CompletionStatus;
  AdapterContext->Request          = NULL;
  AdapterContext->Completion       = NULL;
  AdapterContext->CompletionStatus = NULL;
  AdapterContext->Pending          = FALSE;
  if (CompletionStatus != NULL) {
    *CompletionStatus = Status;
  }

  // The host can queue its next request as soon as this event is signaled.
  gBS->SignalEvent (Completion);
}

/**
  Start a PI I2C request, deferring asynchronous EC I/O to TPL_CALLBACK.

  @param[in] This       I2C master protocol instance.
  @param[in] Address    PI I2C slave address.
  @param[in] Request    Non-NULL request packet, retained until completion.
  @param[in] Event      Optional completion event.
  @param[out] I2cStatus Optional completion status.

  Asynchronous requests are accepted before validation, then report validation
  or transfer errors through I2cStatus and Event without blocking the host queue.

  @return PI I2C master request status.
**/
STATIC
EFI_STATUS
EFIAPI
StartRequest (
  IN CONST EFI_I2C_MASTER_PROTOCOL  *This,
  IN UINTN                          Address,
  IN EFI_I2C_REQUEST_PACKET         *Request,
  IN EFI_EVENT                      Event OPTIONAL,
  OUT EFI_STATUS                    *I2cStatus OPTIONAL
  )
{
  EC_I2C_CONTEXT  *Context;
  EFI_STATUS      Status;
  EFI_TPL         OldTpl;

  if ((EfiGetCurrentTpl () > TPL_NOTIFY) ||
      ((Event == NULL) && (EfiGetCurrentTpl () > TPL_CALLBACK)))
  {
    return EFI_UNSUPPORTED;
  }

  if (Request == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Context = CONTEXT (This, Master);
  OldTpl  = gBS->RaiseTPL (TPL_NOTIFY);
  if (Context->Exiting || Context->Pending) {
    Status = Context->Exiting ? EFI_ACCESS_DENIED : EFI_ALREADY_STARTED;
    gBS->RestoreTPL (OldTpl);
    return Status;
  }

  Context->Pending = TRUE;
  if (Event == NULL) {
    Context->Completion = NULL;
    gBS->RestoreTPL (OldTpl);
    Status = ValidateRequest (Address, Request);
    if (!EFI_ERROR (Status)) {
      Status = Transfer (Context, Address, Request);
    }

    if (I2cStatus != NULL) {
      *I2cStatus = Status;
    }

    Context->Pending = FALSE;
    return Status;
  }

  Context->Address          = Address;
  Context->Request          = Request;
  Context->Completion       = Event;
  Context->CompletionStatus = I2cStatus;
  // The worker runs after TPL_NOTIFY is lowered. Completion, including an
  // unsupported request, follows the asynchronous I2cStatus/Event contract.
  Status = gBS->SignalEvent (Context->Worker);
  if (EFI_ERROR (Status)) {
    Context->Request          = NULL;
    Context->Completion       = NULL;
    Context->CompletionStatus = NULL;
    Context->Pending          = FALSE;
  }

  gBS->RestoreTPL (OldTpl);
  return Status;
}

/**
  Report the fixed bus frequency selected by EC firmware.

  @param[in]     This   I2C master protocol instance.
  @param[in,out] Hertz  Requested maximum frequency; actual frequency on success.

  @retval EFI_SUCCESS            The fixed frequency satisfies the request.
  @retval EFI_INVALID_PARAMETER  Hertz is NULL.
  @retval EFI_ALREADY_STARTED    A transfer is pending.
  @retval EFI_UNSUPPORTED        The request is below the fixed bus frequency.
**/
STATIC
EFI_STATUS
EFIAPI
SetBusFrequency (
  IN CONST EFI_I2C_MASTER_PROTOCOL  *This,
  IN OUT UINTN                      *Hertz
  )
{
  if (Hertz == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  if (CONTEXT (This, Master)->Pending) {
    return EFI_ALREADY_STARTED;
  }

  if (*Hertz < PcdGet32 (PcdEcI2cBusFrequency)) {
    return EFI_UNSUPPORTED;
  }

  *Hertz = PcdGet32 (PcdEcI2cBusFrequency);
  return EFI_SUCCESS;
}

/**
  Reset the idle virtual adapter without changing EC electrical configuration.

  @param[in] This  I2C master protocol instance.

  @retval EFI_SUCCESS          The adapter is idle.
  @retval EFI_ALREADY_STARTED  A transfer is pending.
**/
STATIC
EFI_STATUS
EFIAPI
Reset (
  IN CONST EFI_I2C_MASTER_PROTOCOL  *This
  )
{
  // Reset the idle virtual adapter only. Electrical recovery belongs to EC.
  return CONTEXT (This, Master)->Pending ? EFI_ALREADY_STARTED : EFI_SUCCESS;
}

/**
  Enumerate the single board-declared I2C device.

  @param[in]     This    I2C enumeration protocol instance.
  @param[in,out] Device  NULL to start, or the last device returned. NULL at end.

  @retval EFI_SUCCESS            Enumeration advanced or reached its end.
  @retval EFI_INVALID_PARAMETER  Device is NULL.
  @retval EFI_NO_MAPPING         The previous device belongs to another bus.
**/
STATIC
EFI_STATUS
EFIAPI
Enumerate (
  IN CONST EFI_I2C_ENUMERATE_PROTOCOL  *This,
  IN OUT CONST EFI_I2C_DEVICE          **Device
  )
{
  EC_I2C_CONTEXT  *AdapterContext;

  if (Device == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  AdapterContext = CONTEXT (This, Enumerate);
  if (*Device == NULL) {
    *Device = &AdapterContext->Device;
    return EFI_SUCCESS;
  }

  if (*Device != &AdapterContext->Device) {
    return EFI_NO_MAPPING;
  }

  *Device = NULL;
  return EFI_SUCCESS;
}

/**
  Return the fixed frequency for the sole bus configuration.

  @param[in]  This           I2C enumeration protocol instance.
  @param[in]  Configuration  Bus configuration index; only zero is supported.
  @param[out] Hertz          Fixed EC bus frequency.

  @retval EFI_SUCCESS            The frequency was returned.
  @retval EFI_INVALID_PARAMETER  Hertz is NULL.
  @retval EFI_NO_MAPPING         The configuration index is not supported.
**/
STATIC
EFI_STATUS
EFIAPI
GetBusFrequency (
  IN CONST EFI_I2C_ENUMERATE_PROTOCOL  *This,
  IN UINTN                             Configuration,
  OUT UINTN                            *Hertz
  )
{
  if (Hertz == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  if (Configuration != 0) {
    return EFI_NO_MAPPING;
  }

  *Hertz = PcdGet32 (PcdEcI2cBusFrequency);
  return EFI_SUCCESS;
}

/**
  Complete selection of the single EC-owned bus configuration.

  @param[in]  This           Bus configuration management protocol instance.
  @param[in]  Configuration  Bus configuration index; only zero is supported.
  @param[in]  Event          Optional event signaled after I2cStatus is written.
  @param[out] I2cStatus      Optional bus configuration result.

  @retval EFI_SUCCESS     Configuration zero was selected, or Event was signaled.
  @retval EFI_NO_MAPPING  A synchronous request selected another configuration.
**/
STATIC
EFI_STATUS
EFIAPI
EnableConfiguration (
  IN CONST EFI_I2C_BUS_CONFIGURATION_MANAGEMENT_PROTOCOL  *This,
  IN UINTN                                                Configuration,
  IN EFI_EVENT                                            Event OPTIONAL,
  OUT EFI_STATUS                                          *I2cStatus OPTIONAL
  )
{
  EFI_STATUS  Status;

  // A single EC-owned bus with no host-controlled mux or speed changes.
  Status = (Configuration == 0) ? EFI_SUCCESS : EFI_NO_MAPPING;
  if (I2cStatus != NULL) {
    *I2cStatus = Status;
  }

  if (Event != NULL) {
    gBS->SignalEvent (Event);
    return EFI_SUCCESS;
  }

  return Status;
}

/**
  Stop the worker and abort any pending asynchronous request at handoff.

  @param[in] Event    ExitBootServices notification event, unused.
  @param[in] Context  EC I2C adapter context.
**/
STATIC
VOID
EFIAPI
ExitBootServices (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  EC_I2C_CONTEXT  *AdapterContext;

  AdapterContext = Context;

  AdapterContext->Exiting = TRUE;
  CompleteRequest (NULL, AdapterContext);
}

/**
  Publish the board-configured EC I2C controller and enumeration interfaces.

  @param[in] ImageHandle  Driver image handle.
  @param[in] SystemTable UEFI system table.

  @retval EFI_SUCCESS            Interfaces installed, or this board is disabled.
  @retval EFI_INVALID_PARAMETER  The board I2C PCD configuration is invalid.
  @retval EFI_UNSUPPORTED        The EC host protocol lacks I2C support.
  @retval EFI_OUT_OF_RESOURCES   Memory or event allocation failed.
  @return                       Error returned by boot service registration.
**/
EFI_STATUS
EFIAPI
EcI2cEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EC_I2C_CONTEXT             *AdapterContext;
  SPACEMIT_EC_HOST_PROTOCOL  *Ec;
  EFI_DEVICE_PATH_PROTOCOL   *Parent;
  EFI_DEVICE_PATH_PROTOCOL   *Path;
  VENDOR_DEVICE_PATH         Node;
  EFI_HANDLE                 Handle;
  EFI_STATUS                 Status;
  UINTN                      Count;
  UINTN                      Index;
  UINT32                     *Addresses;

  if (PcdGet8 (PcdEcI2cBusNumber) == 0xFF) {
    return EFI_SUCCESS;
  }

  Count = PcdGetSize (PcdEcI2cSlaveAddresses) / sizeof (UINT32);
  if ((Count == 0) || (Count > 8) ||
      ((PcdGetSize (PcdEcI2cSlaveAddresses) % sizeof (UINT32)) != 0) ||
      (PcdGetSize (PcdEcI2cDeviceGuid) != sizeof (EFI_GUID)) ||
      (PcdGet32 (PcdEcI2cBusFrequency) == 0))
  {
    return EFI_INVALID_PARAMETER;
  }

  Addresses = PcdGetPtr (PcdEcI2cSlaveAddresses);
  for (Index = 0; Index < Count; Index++) {
    if (Addresses[Index] > 0x7F) {
      return EFI_INVALID_PARAMETER;
    }
  }

  Status = gBS->LocateProtocol (&gSpacemitEcHostProtocolGuid, NULL, (VOID **)&Ec);
  if (EFI_ERROR (Status) || (Ec->Revision < 0x00010001ULL)) {
    return EFI_UNSUPPORTED;
  }

  AdapterContext = AllocateZeroPool (sizeof (*AdapterContext));
  if (AdapterContext == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  AdapterContext->Ec                                      = Ec;
  AdapterContext->Master.SetBusFrequency                  = SetBusFrequency;
  AdapterContext->Master.Reset                            = Reset;
  AdapterContext->Master.StartRequest                     = StartRequest;
  AdapterContext->Master.I2cControllerCapabilities        = &mCapabilities;
  AdapterContext->Enumerate.Enumerate                     = Enumerate;
  AdapterContext->Enumerate.GetBusFrequency               = GetBusFrequency;
  AdapterContext->Configuration.EnableI2cBusConfiguration = EnableConfiguration;
  AdapterContext->Device.DeviceGuid                       = PcdGetPtr (PcdEcI2cDeviceGuid);
  AdapterContext->Device.DeviceIndex                      = 0;
  AdapterContext->Device.HardwareRevision                 = 1;
  AdapterContext->Device.I2cBusConfiguration              = 0;
  AdapterContext->Device.SlaveAddressCount                = (UINT32)Count;
  AdapterContext->Device.SlaveAddressArray                = Addresses;
  Status                                                  = gBS->CreateEvent (
                                                                   EVT_NOTIFY_SIGNAL,
                                                                   TPL_CALLBACK,
                                                                   CompleteRequest,
                                                                   AdapterContext,
                                                                   &AdapterContext->Worker
                                                                   );
  if (EFI_ERROR (Status)) {
    FreePool (AdapterContext);
    return Status;
  }

  Status = gBS->CreateEventEx (
                  EVT_NOTIFY_SIGNAL,
                  TPL_NOTIFY,
                  ExitBootServices,
                  AdapterContext,
                  &gEfiEventExitBootServicesGuid,
                  &AdapterContext->ExitEvent
                  );
  if (EFI_ERROR (Status)) {
    gBS->CloseEvent (AdapterContext->Worker);
    FreePool (AdapterContext);
    return Status;
  }

  ZeroMem (&Node, sizeof (Node));
  Node.Header.Type    = HARDWARE_DEVICE_PATH;
  Node.Header.SubType = HW_VENDOR_DP;
  SetDevicePathNodeLength (&Node.Header, sizeof (Node));
  CopyGuid (&Node.Guid, &gSpacemitEcI2cControllerGuid);
  Parent = DevicePathFromHandle (Ec->ControllerHandle);
  Path   = AppendDevicePathNode (Parent, &Node.Header);
  if (Path == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
  } else {
    Handle = NULL;
    Status = gBS->InstallMultipleProtocolInterfaces (
                    &Handle,
                    &gEfiDevicePathProtocolGuid,
                    Path,
                    &gEfiI2cMasterProtocolGuid,
                    &AdapterContext->Master,
                    &gEfiI2cEnumerateProtocolGuid,
                    &AdapterContext->Enumerate,
                    &gEfiI2cBusConfigurationManagementProtocolGuid,
                    &AdapterContext->Configuration,
                    NULL
                    );
  }

  if (EFI_ERROR (Status)) {
    if (Path != NULL) {
      FreePool (Path);
    }

    gBS->CloseEvent (AdapterContext->ExitEvent);
    gBS->CloseEvent (AdapterContext->Worker);
    FreePool (AdapterContext);
  }

  return Status;
}
