/** @file
*
*  Copyright (c) 2025, Spacemit Limited. All rights reserved.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
*
**/

#include "PortConnectorInformation.h"

STATIC EFI_SMBIOS_PROTOCOL  *mSmbios = NULL;

//
// Helper functions to check if GMAC ports should be reported
//
STATIC
BOOLEAN
ShouldReportGmac0 (
  VOID
  )
{
  UINT8  GmacUseMask;

  GmacUseMask = PcdGet8 (PcdGmacUseMask);
  return (GmacUseMask & 0x01) != 0;
}

STATIC
BOOLEAN
ShouldReportGmac1 (
  VOID
  )
{
  UINT8  GmacUseMask;

  GmacUseMask = PcdGet8 (PcdGmacUseMask);
  return (GmacUseMask & 0x02) != 0;
}

//
// Helper functions to check if USB ports should be reported
// PcdUsbHostEnableMask: bit 0=PortA, bit 1=PortB, bit 2=PortC, bit 3=PortD, bit 4=USB2Host
//
STATIC
BOOLEAN
ShouldReportUsbPortA (
  VOID
  )
{
  UINT8  UsbHostEnableMask;

  UsbHostEnableMask = PcdGet8 (PcdUsbHostEnableMask);
  return (UsbHostEnableMask & 0x01) != 0;
}

STATIC
BOOLEAN
ShouldReportUsbPortB (
  VOID
  )
{
  UINT8  UsbHostEnableMask;

  UsbHostEnableMask = PcdGet8 (PcdUsbHostEnableMask);
  return (UsbHostEnableMask & 0x02) != 0;
}

STATIC
BOOLEAN
ShouldReportUsbPortC (
  VOID
  )
{
  UINT8  UsbHostEnableMask;

  UsbHostEnableMask = PcdGet8 (PcdUsbHostEnableMask);
  return (UsbHostEnableMask & 0x04) != 0;
}

STATIC
BOOLEAN
ShouldReportUsbPortD (
  VOID
  )
{
  UINT8  UsbHostEnableMask;

  UsbHostEnableMask = PcdGet8 (PcdUsbHostEnableMask);
  return (UsbHostEnableMask & 0x08) != 0;
}

STATIC
BOOLEAN
ShouldReportUsb2Host (
  VOID
  )
{
  UINT8  UsbHostEnableMask;

  UsbHostEnableMask = PcdGet8 (PcdUsbHostEnableMask);
  return (UsbHostEnableMask & 0x10) != 0;
}

//
// K3 Pico-ITX Port Configuration
// Based on k3-pico-itx.dts and k3-pico.dtsi
//
STATIC CONST K3_PORT_CONNECTOR_INFO  mK3PortConnectors[] = {
  // GMAC0 (10GbE Ethernet)
  {
    {
      {
        EFI_SMBIOS_TYPE_PORT_CONNECTOR_INFORMATION,
        sizeof (SMBIOS_TABLE_TYPE8),
        0
      },
      1,                              // InternalReferenceDesignator
      PortConnectorTypeNone,          // InternalConnectorType
      2,                              // ExternalReferenceDesignator
      PortConnectorTypeRJ45,          // ExternalConnectorType
      PortTypeNetworkPort             // PortType
    },
    NULL,
    "GMAC0 (10GbE)",
    ShouldReportGmac0
  },
  // GMAC1 (10GbE Ethernet)
  {
    {
      {
        EFI_SMBIOS_TYPE_PORT_CONNECTOR_INFORMATION,
        sizeof (SMBIOS_TABLE_TYPE8),
        0
      },
      1,
      PortConnectorTypeNone,
      2,
      PortConnectorTypeRJ45,
      PortTypeNetworkPort
    },
    NULL,
    "GMAC1 (10GbE)",
    ShouldReportGmac1
  },
  // USB 3.0 Port A (Controller 0)
  {
    {
      {
        EFI_SMBIOS_TYPE_PORT_CONNECTOR_INFORMATION,
        sizeof (SMBIOS_TABLE_TYPE8),
        0
      },
      1,
      PortConnectorTypeNone,
      2,
      PortConnectorTypeUsb,
      PortTypeUsb
    },
    NULL,
    "USB 3.0 Port A",
    ShouldReportUsbPortA
  },
  // USB 3.0 Port B (Controller 1)
  {
    {
      {
        EFI_SMBIOS_TYPE_PORT_CONNECTOR_INFORMATION,
        sizeof (SMBIOS_TABLE_TYPE8),
        0
      },
      1,
      PortConnectorTypeNone,
      2,
      PortConnectorTypeUsb,
      PortTypeUsb
    },
    NULL,
    "USB 3.0 Port B",
    ShouldReportUsbPortB
  },
  // USB 3.0 Port C (Controller 2, Type-C with DP Alt Mode)
  {
    {
      {
        EFI_SMBIOS_TYPE_PORT_CONNECTOR_INFORMATION,
        sizeof (SMBIOS_TABLE_TYPE8),
        0
      },
      1,
      PortConnectorTypeNone,
      2,
      PortConnectorTypeUsbTypeC,
      PortTypeUsb
    },
    NULL,
    "USB-C (DP Alt)",
    ShouldReportUsbPortC
  },
  // USB 3.0 Port D (Controller 3)
  {
    {
      {
        EFI_SMBIOS_TYPE_PORT_CONNECTOR_INFORMATION,
        sizeof (SMBIOS_TABLE_TYPE8),
        0
      },
      1,
      PortConnectorTypeNone,
      2,
      PortConnectorTypeUsb,
      PortTypeUsb
    },
    NULL,
    "USB 3.0 Port D",
    ShouldReportUsbPortD
  },
  // USB 2.0 Host (Controller 4)
  {
    {
      {
        EFI_SMBIOS_TYPE_PORT_CONNECTOR_INFORMATION,
        sizeof (SMBIOS_TABLE_TYPE8),
        0
      },
      1,
      PortConnectorTypeNone,
      2,
      PortConnectorTypeUsb,
      PortTypeUsb
    },
    NULL,
    "USB 2.0 Host",
    ShouldReportUsb2Host
  },
  // eDP (edp0)
  {
    {
      {
        EFI_SMBIOS_TYPE_PORT_CONNECTOR_INFORMATION,
        sizeof (SMBIOS_TABLE_TYPE8),
        0
      },
      1,
      PortConnectorTypeNone,
      2,
      PortConnectorTypeOther,
      PortTypeVideoPort
    },
    NULL,
    "eDP",
    NULL
  },
  // DisplayPort (dp1)
  {
    {
      {
        EFI_SMBIOS_TYPE_PORT_CONNECTOR_INFORMATION,
        sizeof (SMBIOS_TABLE_TYPE8),
        0
      },
      1,
      PortConnectorTypeNone,
      2,
      PortConnectorTypeOther,
      PortTypeVideoPort
    },
    NULL,
    "DisplayPort",
    NULL
  },
  // Debug UART (uart0 - ttyS0)
  {
    {
      {
        EFI_SMBIOS_TYPE_PORT_CONNECTOR_INFORMATION,
        sizeof (SMBIOS_TABLE_TYPE8),
        0
      },
      1,
      PortConnectorTypeNone,
      2,
      PortConnectorTypeOther,
      PortTypeSerial16550Compatible
    },
    NULL,
    "Debug UART",
    NULL
  },
  // UFS Storage (ufshc)
  {
    {
      {
        EFI_SMBIOS_TYPE_PORT_CONNECTOR_INFORMATION,
        sizeof (SMBIOS_TABLE_TYPE8),
        0
      },
      1,
      PortConnectorTypeOther,
      2,
      PortConnectorTypeNone,
      PortTypeOther
    },
    "UFS",
    NULL,
    NULL
  }
};

#define K3_PORT_CONNECTOR_COUNT  (ARRAY_SIZE (mK3PortConnectors))

STATIC
EFI_STATUS
SmbiosAddType8Table (
  IN CONST K3_PORT_CONNECTOR_INFO  *PortInfo
  )
{
  EFI_STATUS          Status;
  SMBIOS_TABLE_TYPE8  *SmbiosRecord;
  EFI_SMBIOS_HANDLE   SmbiosHandle;
  CHAR8               *OptionalStrStart;
  UINTN               InternalStrLen;
  UINTN               ExternalStrLen;
  UINTN               TotalSize;

  if (PortInfo == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Check if this port should be reported
  if ((PortInfo->ShouldReport != NULL) && !PortInfo->ShouldReport ()) {
    return EFI_SUCCESS;  // Skip this port
  }

  InternalStrLen = (PortInfo->InternalRefDesignator != NULL) ? AsciiStrLen (PortInfo->InternalRefDesignator) : 0;
  ExternalStrLen = (PortInfo->ExternalRefDesignator != NULL) ? AsciiStrLen (PortInfo->ExternalRefDesignator) : 0;

  //
  // Each present string accounts for its own null terminator; the trailing +1
  // is the extra null that ends the string area (double-null termination).
  //
  TotalSize = sizeof (SMBIOS_TABLE_TYPE8) + 1;
  if (InternalStrLen > 0) {
    TotalSize += InternalStrLen + 1;
  }

  if (ExternalStrLen > 0) {
    TotalSize += ExternalStrLen + 1;
  }

  SmbiosRecord = AllocateZeroPool (TotalSize);
  if (SmbiosRecord == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  CopyMem (SmbiosRecord, &PortInfo->Type8Data, sizeof (SMBIOS_TABLE_TYPE8));

  OptionalStrStart = (CHAR8 *)(SmbiosRecord + 1);

  if (InternalStrLen > 0) {
    AsciiStrCpyS (OptionalStrStart, InternalStrLen + 1, PortInfo->InternalRefDesignator);
    SmbiosRecord->InternalReferenceDesignator = 1;
    OptionalStrStart                         += InternalStrLen + 1;
  } else {
    SmbiosRecord->InternalReferenceDesignator = 0;
  }

  if (ExternalStrLen > 0) {
    AsciiStrCpyS (OptionalStrStart, ExternalStrLen + 1, PortInfo->ExternalRefDesignator);
    SmbiosRecord->ExternalReferenceDesignator = (InternalStrLen > 0) ? 2 : 1;
  } else {
    SmbiosRecord->ExternalReferenceDesignator = 0;
  }

  SmbiosHandle = SMBIOS_HANDLE_PI_RESERVED;
  Status       = mSmbios->Add (
                            mSmbios,
                            NULL,
                            &SmbiosHandle,
                            (EFI_SMBIOS_TABLE_HEADER *)SmbiosRecord
                            );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "[Type8] Add Port Connector Failed! %r\n", Status));
  }

  FreePool (SmbiosRecord);
  return Status;
}

EFI_STATUS
EFIAPI
PortConnectorInformationEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status, AddStatus;
  UINTN       Index;

  Status = gBS->LocateProtocol (&gEfiSmbiosProtocolGuid, NULL, (VOID **)&mSmbios);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = EFI_SUCCESS;
  for (Index = 0; Index < K3_PORT_CONNECTOR_COUNT; Index++) {
    AddStatus = SmbiosAddType8Table (&mK3PortConnectors[Index]);
    if (EFI_ERROR (AddStatus)) {
      DEBUG ((DEBUG_ERROR, "[Type8] Port Connector %d Register Failed! %r\n", Index, AddStatus));
      //
      // Preserve the first failure instead of letting a later successful Add
      // overwrite it.
      //
      if (!EFI_ERROR (Status)) {
        Status = AddStatus;
      }
    }
  }

  return Status;
}
