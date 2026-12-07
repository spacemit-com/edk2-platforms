/** @file
  Core System Resource Table (CSRT) definitions.

  CSRT is a Microsoft-defined table, specified in "Core System Resource
  Table (CSRT)", November 14, 2011.  It is not part of the ACPI
  specification; ACPI 6.6 only reserves the "CSRT" signature
  (EFI_ACPI_6_6_CORE_SYSTEM_RESOURCE_TABLE_SIGNATURE).  MdePkg therefore
  carries the signature but no structure definitions, so they are
  provided here.

  The Linux counterpart of these structures is
  linux/include/acpi/actbl1.h (struct acpi_table_csrt,
  acpi_csrt_group, acpi_csrt_shared_info, acpi_csrt_descriptor).

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef _CSRT_TABLE_H_
#define _CSRT_TABLE_H_

#include <IndustryStandard/Acpi.h>

//
// Ensure proper structure formats
//
#pragma pack(1)

///
/// CSRT Resource Group header.
///
typedef struct {
  UINT32    Length;
  UINT32    VendorId;
  UINT32    SubvendorId;
  UINT16    DeviceId;
  UINT16    SubdeviceId;
  UINT16    Revision;
  UINT16    Reserved;
  UINT32    SharedInfoLength;

  //
  // Shared data follows immediately (Length = SharedInfoLength).
  //
} EFI_ACPI_CSRT_GROUP;

///
/// CSRT Shared Info subtable.
///
/// The values consumed by Linux acpi_dma_parse_resource_group() are
/// MmioBaseLow/High (matched against the device _CRS) and GsiInterrupt
/// (used as the identifier), plus BaseRequestLine/NumHandshakeSignals
/// (the owned request-line range) and DmaAddressWidth (advisory).
///
typedef struct {
  UINT16    MajorVersion;
  UINT16    MinorVersion;
  UINT32    MmioBaseLow;
  UINT32    MmioBaseHigh;
  UINT32    GsiInterrupt;
  UINT8     InterruptPolarity;
  UINT8     InterruptMode;
  UINT8     NumChannels;
  UINT8     DmaAddressWidth;
  UINT16    BaseRequestLine;
  UINT16    NumHandshakeSignals;
  UINT32    MaxBlockSize;

  //
  // Resource descriptors immediately follow
  // (Length = Group Length - SharedInfoLength).
  //
} EFI_ACPI_CSRT_SHARED_INFO;

///
/// CSRT Resource Descriptor subtable.
///
typedef struct {
  UINT32    Length;
  UINT16    Type;
  UINT16    Subtype;
  UINT32    Uid;

  //
  // Resource-specific information immediately follows.
  //
} EFI_ACPI_CSRT_DESCRIPTOR;

//
// Resource types
//
#define EFI_ACPI_CSRT_TYPE_INTERRUPT  0x0001
#define EFI_ACPI_CSRT_TYPE_TIMER      0x0002
#define EFI_ACPI_CSRT_TYPE_DMA        0x0003

//
// Resource subtypes
//
#define EFI_ACPI_CSRT_XRUPT_LINE        0x0000
#define EFI_ACPI_CSRT_XRUPT_CONTROLLER  0x0001
#define EFI_ACPI_CSRT_TIMER             0x0000
#define EFI_ACPI_CSRT_DMA_CHANNEL       0x0000
#define EFI_ACPI_CSRT_DMA_CONTROLLER    0x0001

#pragma pack()

#endif
