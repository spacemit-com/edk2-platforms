/** @file
  RT7451 USB retimer configuration over the standard PI I2C stack.

  Platform BDS calls Prepare at TPL_APPLICATION before EndOfDxe. The board
  enumerates a single I2C device with two slave addresses (primary, secondary).
  Electrical I2C access belongs to the controller, including EC-backed buses.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Protocol/I2cIo.h>
#include <Protocol/I2cEnumerate.h>
#include <Protocol/UsbRetimer.h>

extern EFI_GUID  gRt7451I2cDeviceGuid;

#define RT7451_PRIMARY_CONFIG    0xF8
#define RT7451_SECONDARY_CONFIG  0xA4
#define RT7451_PRIMARY_VALUE     0x16
#define RT7451_SECONDARY_VALUE   0x28

/**
  Read one retimer register with a repeated-start I2C transaction.

  @param[in]  I2c           I2C I/O interface for the retimer.
  @param[in]  AddressIndex  Index of the primary or secondary slave address.
  @param[in]  Register      Register offset to read.
  @param[out] Value         Register value on success.

  @retval EFI_SUCCESS  The register was read.
  @return              Error returned by the I2C I/O interface.
**/
STATIC
EFI_STATUS
ReadRegister (
  IN EFI_I2C_IO_PROTOCOL  *I2c,
  IN UINTN                AddressIndex,
  IN UINT8                Register,
  OUT UINT8               *Value
  )
{
  struct {
    UINTN                OperationCount;
    EFI_I2C_OPERATION    Operation[2];
  } Packet;

  Packet.OperationCount             = 2;
  Packet.Operation[0].Flags         = 0;
  Packet.Operation[0].LengthInBytes = 1;
  Packet.Operation[0].Buffer        = &Register;
  Packet.Operation[1].Flags         = I2C_FLAG_READ;
  Packet.Operation[1].LengthInBytes = 1;
  Packet.Operation[1].Buffer        = Value;
  return I2c->QueueRequest (
                I2c,
                AddressIndex,
                NULL,
                (EFI_I2C_REQUEST_PACKET *)&Packet,
                NULL
                );
}

/**
  Set a retimer register only when needed, then verify the value.

  @param[in]  I2c           I2C I/O interface for the retimer.
  @param[in]  AddressIndex  Index of the primary or secondary slave address.
  @param[in]  Register      Register offset to configure.
  @param[in]  Expected      Required register value.
  @param[out] Changed       TRUE if the register was written and verified.

  @retval EFI_SUCCESS       The register contains the expected value.
  @retval EFI_DEVICE_ERROR  Readback did not match the expected value.
  @return                   Error returned by the I2C I/O interface.
**/
STATIC
EFI_STATUS
EnsureRegister (
  IN EFI_I2C_IO_PROTOCOL  *I2c,
  IN UINTN                AddressIndex,
  IN UINT8                Register,
  IN UINT8                Expected,
  OUT BOOLEAN             *Changed
  )
{
  EFI_STATUS  Status;
  UINT8       Value;
  UINT8       Data[2];

  struct {
    UINTN                OperationCount;
    EFI_I2C_OPERATION    Operation[1];
  } Packet;

  *Changed = FALSE;
  Status   = ReadRegister (I2c, AddressIndex, Register, &Value);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (Value == Expected) {
    return EFI_SUCCESS;
  }

  Data[0]                           = Register;
  Data[1]                           = Expected;
  Packet.OperationCount             = 1;
  Packet.Operation[0].Flags         = 0;
  Packet.Operation[0].LengthInBytes = sizeof (Data);
  Packet.Operation[0].Buffer        = Data;
  Status                            = I2c->QueueRequest (
                                             I2c,
                                             AddressIndex,
                                             NULL,
                                             (EFI_I2C_REQUEST_PACKET *)&Packet,
                                             NULL
                                             );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  MicroSecondDelay (150);
  Status = ReadRegister (I2c, AddressIndex, Register, &Value);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (Value != Expected) {
    DEBUG ((
      DEBUG_ERROR,
      "RT7451: address index %u reg 0x%02x expected 0x%02x read 0x%02x\n",
      (UINT32)AddressIndex,
      Register,
      Expected,
      Value
      ));
    return EFI_DEVICE_ERROR;
  }

  *Changed = TRUE;
  return EFI_SUCCESS;
}

/**
  Configure and verify both retimer addresses in the required order.

  @param[in] I2c  I2C I/O interface exposing the two retimer slave addresses.

  @retval EFI_SUCCESS  Both configuration registers were verified.
  @return              Error returned while programming or verifying a register.
**/
STATIC
EFI_STATUS
ConfigureRetimer (
  IN EFI_I2C_IO_PROTOCOL  *I2c
  )
{
  EFI_STATUS  Status;
  BOOLEAN     PrimaryChanged;
  BOOLEAN     SecondaryChanged;

  Status = EnsureRegister (
             I2c,
             0,
             RT7451_PRIMARY_CONFIG,
             RT7451_PRIMARY_VALUE,
             &PrimaryChanged
             );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (PrimaryChanged) {
    MicroSecondDelay (1500);
  }

  Status = EnsureRegister (
             I2c,
             1,
             RT7451_SECONDARY_CONFIG,
             RT7451_SECONDARY_VALUE,
             &SecondaryChanged
             );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  DEBUG ((
    DEBUG_INFO,
    "RT7451: %a; both configuration registers verified\n",
    (PrimaryChanged || SecondaryChanged) ? "configured" : "already configured"
    ));
  return EFI_SUCCESS;
}

/**
  Connect only controllers enumerating the retimer device.

  @retval EFI_SUCCESS    A matching controller was found and connection tried.
  @retval EFI_NOT_FOUND  No matching controller was enumerated.
  @return               Error returned while locating enumeration handles.
**/
STATIC
EFI_STATUS
ConnectRetimerBus (
  VOID
  )
{
  EFI_I2C_ENUMERATE_PROTOCOL  *Enumerate;
  CONST EFI_I2C_DEVICE        *Device;
  EFI_HANDLE                  *Handles;
  UINTN                       Count;
  UINTN                       I;
  EFI_STATUS                  Status;
  BOOLEAN                     Found;

  Status = gBS->LocateHandleBuffer (
                  ByProtocol,
                  &gEfiI2cEnumerateProtocolGuid,
                  NULL,
                  &Count,
                  &Handles
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Found = FALSE;
  for (I = 0; I < Count; I++) {
    Status = gBS->HandleProtocol (
                    Handles[I],
                    &gEfiI2cEnumerateProtocolGuid,
                    (VOID **)&Enumerate
                    );
    if (EFI_ERROR (Status)) {
      continue;
    }

    Device = NULL;
    while (!EFI_ERROR (Enumerate->Enumerate (Enumerate, &Device)) &&
           (Device != NULL))
    {
      if ((Device->DeviceGuid != NULL) &&
          CompareGuid (Device->DeviceGuid, &gRt7451I2cDeviceGuid) &&
          (Device->SlaveAddressCount == 2))
      {
        Found = TRUE;
        // Even an already connected controller can return EFI_NOT_FOUND.
        // The subsequent I2cIo lookup is authoritative for connection success.
        gBS->ConnectController (Handles[I], NULL, NULL, TRUE);
        break;
      }
    }
  }

  FreePool (Handles);
  return Found ? EFI_SUCCESS : EFI_NOT_FOUND;
}

/**
  Connect and prepare the retimer before USB controller initialization.

  @param[in,out] This  Retimer interface whose Status records the result.

  @retval EFI_SUCCESS      All matching retimers were configured and verified.
  @retval EFI_UNSUPPORTED  The caller is not at TPL_APPLICATION.
  @retval EFI_NOT_FOUND    No matching retimer was enumerated or connected.
  @return                 Error returned by handle lookup or I2C configuration.
**/
STATIC
EFI_STATUS
EFIAPI
Prepare (
  IN OUT SPACEMIT_USB_RETIMER_PROTOCOL  *This
  )
{
  EFI_HANDLE           *Handles;
  EFI_I2C_IO_PROTOCOL  *I2c;
  EFI_STATUS           Status;
  UINTN                Count;
  UINTN                I;
  BOOLEAN              Found;

  if (EfiGetCurrentTpl () != TPL_APPLICATION) {
    return EFI_UNSUPPORTED;
  }

  // Check again on repeated preparation: a prior EC/power reset can clear it.
  This->Status = EFI_NOT_READY;
  Status       = ConnectRetimerBus ();
  if (EFI_ERROR (Status)) {
    This->Status = Status;
    return Status;
  }

  Status = gBS->LocateHandleBuffer (
                  ByProtocol,
                  &gEfiI2cIoProtocolGuid,
                  NULL,
                  &Count,
                  &Handles
                  );
  if (EFI_ERROR (Status)) {
    This->Status = Status;
    return Status;
  }

  Found  = FALSE;
  Status = EFI_NOT_FOUND;
  for (I = 0; I < Count; I++) {
    EFI_STATUS  Lookup;

    Lookup = gBS->HandleProtocol (Handles[I], &gEfiI2cIoProtocolGuid, (VOID **)&I2c);
    if (EFI_ERROR (Lookup) || (I2c->DeviceGuid == NULL) ||
        !CompareGuid (I2c->DeviceGuid, &gRt7451I2cDeviceGuid))
    {
      continue;
    }

    Found  = TRUE;
    Status = ConfigureRetimer (I2c);
    if (EFI_ERROR (Status)) {
      break;
    }
  }

  FreePool (Handles);
  This->Status = Found ? Status : EFI_NOT_FOUND;
  if (EFI_ERROR (This->Status)) {
    DEBUG ((DEBUG_ERROR, "RT7451: preparation failed: %r\n", This->Status));
  }

  return This->Status;
}

STATIC SPACEMIT_USB_RETIMER_PROTOCOL  mRetimer = {
  Prepare,
  EFI_NOT_READY
};

/**
  Install the platform retimer preparation interface.

  @param[in] ImageHandle  Driver image handle.
  @param[in] SystemTable UEFI system table.

  @return Status returned by InstallProtocolInterface().
**/
EFI_STATUS
EFIAPI
Rt7451EntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_HANDLE  Handle;

  // Do not consult SKU PCDs here: this driver may dispatch before SKU
  // selection. BDS decides whether this board needs preparation.
  Handle = NULL;
  return gBS->InstallProtocolInterface (
                &Handle,
                &gSpacemitUsbRetimerProtocolGuid,
                EFI_NATIVE_INTERFACE,
                &mRetimer
                );
}
