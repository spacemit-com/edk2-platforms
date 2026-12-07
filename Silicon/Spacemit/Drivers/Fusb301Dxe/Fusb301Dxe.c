/** @file
  FUSB301 USB Type-C Port Controller DXE Driver

  Initializes FUSB301 in DRP mode and configures USB 3.0 SuperSpeed mux
  direction based on CC orientation. Supports:
    - Hardware mode: SS_SW pin directly controls SoC internal mux (no SW needed)
    - GPIO mode: Software reads CC orientation, drives GPIO to control mux
    - Register mode: Software reads CC orientation, writes SoC mux register

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include "Fusb301Dxe.h"
#include <Library/MemoryAllocationLib.h>

EFI_STATUS
EFIAPI
Fusb301DriverBindingSupported (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   ControllerHandle,
  IN EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath OPTIONAL
  );

EFI_STATUS
EFIAPI
Fusb301DriverBindingStart (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   ControllerHandle,
  IN EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath OPTIONAL
  );

EFI_STATUS
EFIAPI
Fusb301DriverBindingStop (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   ControllerHandle,
  IN UINTN                        NumberOfChildren,
  IN EFI_HANDLE                   *ChildHandleBuffer OPTIONAL
  );

/**
  Perform a single I2C register read from FUSB301 via the I2C framework.

  Issues a write of the register pointer followed by a repeated-start read
  of one data byte, in a single QueueRequest transaction.
**/
STATIC
EFI_STATUS
Fusb301ReadReg (
  IN  EFI_I2C_IO_PROTOCOL  *I2cIo,
  IN  UINT8                Reg,
  OUT UINT8                *Value
  )
{
  // Two operations: [W reg] then [R 1 byte] (repeated start handled by host).
  struct {
    UINTN                OperationCount;
    EFI_I2C_OPERATION    Operation[2];
  } Packet;

  Packet.OperationCount              = 2;
  Packet.Operation[0].Flags          = 0;             // write
  Packet.Operation[0].LengthInBytes  = 1;
  Packet.Operation[0].Buffer         = &Reg;
  Packet.Operation[1].Flags          = I2C_FLAG_READ;
  Packet.Operation[1].LengthInBytes  = 1;
  Packet.Operation[1].Buffer         = Value;

  return I2cIo->QueueRequest (
                  I2cIo,
                  0,                                  // SlaveAddressIndex
                  NULL,                               // synchronous
                  (EFI_I2C_REQUEST_PACKET *)&Packet,
                  NULL
                  );
}

/**
  Perform a single I2C register write to FUSB301 via the I2C framework.

  Sends [reg, value] as one write operation.
**/
STATIC
EFI_STATUS
Fusb301WriteReg (
  IN EFI_I2C_IO_PROTOCOL  *I2cIo,
  IN UINT8                Reg,
  IN UINT8                Value
  )
{
  UINT8  Buf[2];
  struct {
    UINTN                OperationCount;
    EFI_I2C_OPERATION    Operation[1];
  } Packet;

  Buf[0] = Reg;
  Buf[1] = Value;

  Packet.OperationCount             = 1;
  Packet.Operation[0].Flags         = 0;              // write
  Packet.Operation[0].LengthInBytes = sizeof (Buf);
  Packet.Operation[0].Buffer        = Buf;

  return I2cIo->QueueRequest (
                  I2cIo,
                  0,
                  NULL,
                  (EFI_I2C_REQUEST_PACKET *)&Packet,
                  NULL
                  );
}

/**
  Initialize FUSB301 in DRP mode.
**/
STATIC
EFI_STATUS
Fusb301Init (
  IN EFI_I2C_IO_PROTOCOL  *I2cIo
  )
{
  EFI_STATUS Status;
  UINT8      DevId;

  // Software reset
  Status = Fusb301WriteReg (I2cIo, FUSB301_REG_RESET, FUSB301_RESET_SW_RES);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "FUSB301: SW reset failed\n"));
    return Status;
  }
  MicroSecondDelay (FUSB301_RESET_DELAY_US);

  // Verify device ID against the known revision allow-list (matches the
  // Linux fusb301 driver: REV10 / REV11 / REV12).
  Status = Fusb301ReadReg (I2cIo, FUSB301_REG_DEVICEID, &DevId);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "FUSB301: cannot read device ID\n"));
    return Status;
  }

  DEBUG ((DEBUG_INFO, "FUSB301: Device ID = 0x%02x\n", DevId));

  if ((DevId != FUSB301_REV10) &&
      (DevId != FUSB301_REV11) &&
      (DevId != FUSB301_REV12)) {
    DEBUG ((DEBUG_ERROR, "FUSB301: device ID 0x%02x not recognized\n", DevId));
    return EFI_DEVICE_ERROR;
  }

  // Set DRP mode with accessory support
  Status = Fusb301WriteReg (I2cIo, FUSB301_REG_MODES, FUSB301_MODES_DRP_ACC);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // Set host current 1.5A, toggle 35ms
  Status = Fusb301WriteReg (I2cIo, FUSB301_REG_CONTROL,
                            FUSB301_CONTROL_TGL_35MS | FUSB301_CONTROL_HOST_1500MA);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // Mask all interrupts: UEFI polls orientation on demand and has no INT
  // handler, so keep the FUSB301 INT pin quiescent (it is wired as an ACPI
  // wake source for the OS).
  Status = Fusb301WriteReg (I2cIo, FUSB301_REG_MASK, 0xFF);

  return Status;
}

/**
  SPACEMIT_TYPEC_ORIENTATION_PROTOCOL.GetOrientation implementation.

  Performs a live read of the FUSB301 STATUS register and maps the
  ATTACH/ORIENT fields onto the generic Type-C orientation enum.
**/
EFI_STATUS
EFIAPI
Fusb301GetOrientation (
  IN  SPACEMIT_TYPEC_ORIENTATION_PROTOCOL  *This,
  OUT TYPEC_ORIENTATION                    *Orientation
  )
{
  EFI_STATUS       Status;
  UINT8            StatusReg;
  FUSB301_CONTEXT  *Context;

  if ((This == NULL) || (Orientation == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  Context = FUSB301_CONTEXT_FROM_PROTOCOL (This);

  Status = Fusb301ReadReg (Context->I2cIo, FUSB301_REG_STATUS, &StatusReg);
  if (EFI_ERROR (Status)) {
    return EFI_DEVICE_ERROR;
  }

  if (!(StatusReg & FUSB301_STATUS_ATTACH)) {
    *Orientation = TypeCOrientationNone;   // No cable attached
    return EFI_SUCCESS;
  }

  switch ((StatusReg & FUSB301_STATUS_ORIENT_MASK) >> FUSB301_STATUS_ORIENT_SHIFT) {
  case FUSB301_STATUS_ORIENT_CC1:
    *Orientation = TypeCOrientationNormal;
    break;
  case FUSB301_STATUS_ORIENT_CC2:
    *Orientation = TypeCOrientationReverse;
    break;
  default:
    *Orientation = TypeCOrientationNone;   // fault / no valid CC
    break;
  }

  return EFI_SUCCESS;
}

STATIC EFI_DRIVER_BINDING_PROTOCOL  mFusb301DriverBinding = {
  Fusb301DriverBindingSupported,
  Fusb301DriverBindingStart,
  Fusb301DriverBindingStop,
  0x10,
  NULL,
  NULL
};

/**
  Test whether this driver supports the given I2C device handle.

  Matches only the FUSB301 slave (DeviceIndex == configured address).
**/
EFI_STATUS
EFIAPI
Fusb301DriverBindingSupported (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   ControllerHandle,
  IN EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath OPTIONAL
  )
{
  EFI_STATUS           Status;
  EFI_I2C_IO_PROTOCOL  *I2cIo;
  UINT8                Addr;

  //
  // If we have already bound this handle, report ALREADY_STARTED so the
  // framework does not call Start() again on repeated ConnectController
  // passes (BDS ConnectAll, UI reconnect, etc.). This is tested by opening
  // our produced protocol GET_PROTOCOL - present means we own this handle.
  //
  Status = gBS->OpenProtocol (
                  ControllerHandle,
                  &gSpacemitTypeCOrientationProtocolGuid,
                  NULL,
                  This->DriverBindingHandle,
                  ControllerHandle,
                  EFI_OPEN_PROTOCOL_TEST_PROTOCOL
                  );
  if (!EFI_ERROR (Status)) {
    return EFI_ALREADY_STARTED;
  }

  // Probe for the I2C IO protocol without taking a reference on the handle.
  Status = gBS->OpenProtocol (
                  ControllerHandle,
                  &gEfiI2cIoProtocolGuid,
                  (VOID **)&I2cIo,
                  This->DriverBindingHandle,
                  ControllerHandle,
                  EFI_OPEN_PROTOCOL_GET_PROTOCOL
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Addr = PcdGet8 (PcdFusb301I2cAddress);

  // DeviceIndex low byte carries the 7-bit slave address (set by I2cMaster).
  if ((I2cIo->DeviceIndex & 0xFF) != Addr) {
    return EFI_UNSUPPORTED;
  }

  return EFI_SUCCESS;
}

/**
  Bind to the FUSB301 I2C device, initialize it into DRP mode, and publish
  the SPACEMIT_TYPEC_ORIENTATION_PROTOCOL for orientation queries. Called by the
  framework only once the device handle exists, which guarantees the I2C
  stack is ready.
**/
EFI_STATUS
EFIAPI
Fusb301DriverBindingStart (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   ControllerHandle,
  IN EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath OPTIONAL
  )
{
  EFI_STATUS       Status;
  FUSB301_CONTEXT  *Context;

  Context = AllocateZeroPool (sizeof (FUSB301_CONTEXT));
  if (Context == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Status = gBS->OpenProtocol (
                  ControllerHandle,
                  &gEfiI2cIoProtocolGuid,
                  (VOID **)&Context->I2cIo,
                  This->DriverBindingHandle,
                  ControllerHandle,
                  EFI_OPEN_PROTOCOL_BY_DRIVER
                  );
  if (EFI_ERROR (Status)) {
    // ALREADY_STARTED is benign (handle already bound); log it quietly.
    DEBUG (((Status == EFI_ALREADY_STARTED) ? DEBUG_INFO : DEBUG_ERROR,
            "FUSB301: open I2cIo: %r\n", Status));
    FreePool (Context);
    return Status;
  }

  Context->Signature                    = FUSB301_SIGNATURE;
  Context->ControllerHandle             = ControllerHandle;
  Context->TypeCProtocol.GetOrientation = Fusb301GetOrientation;

  DEBUG ((DEBUG_INFO, "FUSB301: bound (addr=0x%02x)\n",
          Context->I2cIo->DeviceIndex & 0xFF));

  Status = Fusb301Init (Context->I2cIo);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "FUSB301: initialization failed: %r\n", Status));
    goto Fail;
  }

  DEBUG ((DEBUG_INFO, "FUSB301: initialized in DRP mode\n"));

  // Publish the orientation-query protocol on the same handle.
  Status = gBS->InstallMultipleProtocolInterfaces (
                  &ControllerHandle,
                  &gSpacemitTypeCOrientationProtocolGuid,
                  &Context->TypeCProtocol,
                  NULL
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "FUSB301: failed to install protocol: %r\n", Status));
    goto Fail;
  }

  return EFI_SUCCESS;

Fail:
  gBS->CloseProtocol (
         ControllerHandle,
         &gEfiI2cIoProtocolGuid,
         This->DriverBindingHandle,
         ControllerHandle
         );
  FreePool (Context);
  return Status;
}

/**
  Stop the driver on the given handle.
**/
EFI_STATUS
EFIAPI
Fusb301DriverBindingStop (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   ControllerHandle,
  IN UINTN                        NumberOfChildren,
  IN EFI_HANDLE                   *ChildHandleBuffer OPTIONAL
  )
{
  EFI_STATUS                           Status;
  SPACEMIT_TYPEC_ORIENTATION_PROTOCOL  *TypeCProtocol;
  FUSB301_CONTEXT                      *Context;

  Status = gBS->OpenProtocol (
                  ControllerHandle,
                  &gSpacemitTypeCOrientationProtocolGuid,
                  (VOID **)&TypeCProtocol,
                  This->DriverBindingHandle,
                  ControllerHandle,
                  EFI_OPEN_PROTOCOL_GET_PROTOCOL
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Context = FUSB301_CONTEXT_FROM_PROTOCOL (TypeCProtocol);

  Status = gBS->UninstallMultipleProtocolInterfaces (
                  ControllerHandle,
                  &gSpacemitTypeCOrientationProtocolGuid,
                  &Context->TypeCProtocol,
                  NULL
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  gBS->CloseProtocol (
         ControllerHandle,
         &gEfiI2cIoProtocolGuid,
         This->DriverBindingHandle,
         ControllerHandle
         );

  FreePool (Context);
  return EFI_SUCCESS;
}

/**
  FUSB301 DXE Driver Entry Point. Installs the Driver Binding protocol;
  the framework connects us to the FUSB301 I2C device when it appears.
**/
EFI_STATUS
EFIAPI
Fusb301DxeEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  if (!PcdGetBool (PcdFusb301IsEnabled)) {
    DEBUG ((DEBUG_INFO, "FUSB301: disabled for this SKU\n"));
    return EFI_SUCCESS;
  }

  DEBUG ((
    DEBUG_INFO,
    "FUSB301: driver binding installed (addr=0x%02x)\n",
    PcdGet8 (PcdFusb301I2cAddress)
    ));

  mFusb301DriverBinding.ImageHandle         = ImageHandle;
  mFusb301DriverBinding.DriverBindingHandle = ImageHandle;

  return gBS->InstallMultipleProtocolInterfaces (
                &ImageHandle,
                &gEfiDriverBindingProtocolGuid,
                &mFusb301DriverBinding,
                NULL
                );
}
