/** @file
  Fix up K3 GMAC MAC addresses in the DSDT from the board EEPROM TLV.

  EEPROM stores a base MAC (0x24) and a MAC count (0x2A). Assign the first
  'count' MACs, in ascending order of enabled GMAC ports (PcdGmacUseMask).
  A port without an allocated MAC keeps the zero-filled ACPI template value.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Protocol/PlatformInfo.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>

#define K3_GMAC_COUNT   4
#define MAC_ADDR_SIZE   6
#define K3_GMAC_MASK    0x0F

#define K3_AML_NAME_OP        0x08
#define K3_AML_BUFFER_OP      0x11
#define K3_AML_EXT_OP_PREFIX  0x5B
#define K3_AML_DEVICE_OP      0x82

STATIC ACPI_WORKER_OPS  mOps;
STATIC ACPI_WORKER      mWorker = {
  .Name    = "K3AcpiDsdtGmacMac",
  .Ops     = &mOps,
  .Private = NULL
};

STATIC
BOOLEAN
IsValidMac (
  IN CONST UINT8  Mac[MAC_ADDR_SIZE]
  )
{
  UINT8  OrValue;
  UINT8  AndValue;
  UINTN  Index;

  OrValue  = 0;
  AndValue = 0xFF;
  for (Index = 0; Index < MAC_ADDR_SIZE; Index++) {
    OrValue  |= Mac[Index];
    AndValue &= Mac[Index];
  }

  // Reject all-zero, all-FF, and multicast MAC addresses.
  return (OrValue != 0) &&
         (AndValue != 0xFF) &&
         ((Mac[0] & 0x01) == 0);
}

/** Treat MAC bytes as an unsigned 48-bit big-endian integer. */
STATIC
BOOLEAN
IncrementMac (
  IN  CONST UINT8  Base[MAC_ADDR_SIZE],
  IN  UINT8        Offset,
  OUT UINT8        Result[MAC_ADDR_SIZE]
  )
{
  UINTN   Index;
  UINT16  Value;
  UINT8   Carry;

  CopyMem (Result, Base, MAC_ADDR_SIZE);
  Carry = Offset;
  for (Index = MAC_ADDR_SIZE; (Index != 0) && (Carry != 0); Index--) {
    Value             = (UINT16)Result[Index - 1] + Carry;
    Result[Index - 1] = (UINT8)Value;
    Carry             = (UINT8)(Value >> 8);
  }

  return (Carry == 0) && IsValidMac (Result);
}

STATIC
BOOLEAN
DecodeAmlPkgLength (
  IN  CONST UINT8  *Data,
  IN  UINTN        DataSize,
  OUT UINT32       *PkgLength,
  OUT UINTN        *PkgLenBytes
  )
{
  UINTN   Index;
  UINTN   LengthBytes;
  UINT32  Length;

  if (DataSize == 0) {
    return FALSE;
  }

  LengthBytes = ((Data[0] >> 6) & 3) + 1;
  if (LengthBytes > DataSize) {
    return FALSE;
  }

  if (LengthBytes == 1) {
    Length = Data[0] & 0x3F;
  } else {
    Length = Data[0] & 0x0F;
    for (Index = 1; Index < LengthBytes; Index++) {
      Length |= (UINT32)Data[Index] << (4 + (8 * (Index - 1)));
    }
  }

  *PkgLength   = Length;
  *PkgLenBytes = LengthBytes;
  return TRUE;
}

STATIC
BOOLEAN
DecodeAmlInteger (
  IN  CONST UINT8  *Data,
  IN  UINTN        DataSize,
  OUT UINT64       *Value,
  OUT UINTN        *IntegerBytes
  )
{
  UINTN   Index;
  UINTN   PayloadBytes;
  UINT64  Result;

  if (DataSize == 0) {
    return FALSE;
  }

  switch (Data[0]) {
    case 0x00: // ZeroOp
      *Value        = 0;
      *IntegerBytes = 1;
      return TRUE;

    case 0x01: // OneOp
      *Value        = 1;
      *IntegerBytes = 1;
      return TRUE;

    case 0x0A: // BytePrefix
      PayloadBytes = 1;
      break;

    case 0x0B: // WordPrefix
      PayloadBytes = 2;
      break;

    case 0x0C: // DWordPrefix
      PayloadBytes = 4;
      break;

    case 0x0E: // QWordPrefix
      PayloadBytes = 8;
      break;

    case 0xFF: // OnesOp
      *Value        = ~0ULL;
      *IntegerBytes = 1;
      return TRUE;

    default:
      return FALSE;
  }

  if (DataSize < PayloadBytes + 1) {
    return FALSE;
  }

  Result = 0;
  for (Index = 0; Index < PayloadBytes; Index++) {
    Result |= (UINT64)Data[Index + 1] << (8 * Index);
  }

  *Value        = Result;
  *IntegerBytes = PayloadBytes + 1;
  return TRUE;
}

STATIC
BOOLEAN
MatchPortName (
  IN CONST UINT8  *Data,
  IN CONST CHAR8  *Prefix,
  IN UINTN        Port
  )
{
  return (Data[0] == (UINT8)Prefix[0]) &&
         (Data[1] == (UINT8)Prefix[1]) &&
         (Data[2] == (UINT8)Prefix[2]) &&
         (Data[3] == (UINT8)('0' + Port));
}

STATIC
EFI_STATUS
FindMacBuffer (
  IN  UINT8  *Dsdt,
  IN  UINTN  DsdtSize,
  IN  UINTN  Port,
  OUT UINT8 **MacBuffer
  )
{
  UINTN    Offset;
  UINTN    PkgStart;
  UINTN    PkgLenBytes;
  UINTN    DataStart;
  UINTN    DeviceStart;
  UINTN    DeviceEnd;
  UINTN    BufferSizeBytes;
  UINT32   PkgLength;
  UINT64   BufferSize;
  BOOLEAN  DeviceFound;

  *MacBuffer = NULL;
  if (DsdtSize < sizeof (EFI_ACPI_DESCRIPTION_HEADER) + 15) {
    return EFI_NOT_FOUND;
  }

  //
  // Locate Device (ETHn) first so an unrelated MACn object elsewhere in the
  // DSDT cannot be mistaken for this GMAC instance.
  //
  DeviceFound = FALSE;
  DeviceStart = 0;
  DeviceEnd   = 0;
  for (Offset = sizeof (EFI_ACPI_DESCRIPTION_HEADER);
       Offset + 2 < DsdtSize;
       Offset++)
  {
    if ((Dsdt[Offset] != K3_AML_EXT_OP_PREFIX) ||
        (Dsdt[Offset + 1] != K3_AML_DEVICE_OP))
    {
      continue;
    }

    PkgStart = Offset + 2;
    if (!DecodeAmlPkgLength (
           &Dsdt[PkgStart],
           DsdtSize - PkgStart,
           &PkgLength,
           &PkgLenBytes
           ))
    {
      continue;
    }

    if ((PkgLength < PkgLenBytes + 4) ||
        (PkgLength > DsdtSize - PkgStart))
    {
      continue;
    }

    DataStart = PkgStart + PkgLenBytes;
    if (!MatchPortName (&Dsdt[DataStart], "ETH", Port))
    {
      continue;
    }

    DeviceFound = TRUE;
    DeviceStart = DataStart + 4;
    DeviceEnd   = PkgStart + PkgLength;
    break;
  }

  if (!DeviceFound) {
    return EFI_NOT_FOUND;
  }

  //
  // Search only inside Device (ETHn) for Name (MACn, Buffer (6) {...}).
  //
  for (Offset = DeviceStart; Offset + 6 <= DeviceEnd; Offset++) {
    if ((Dsdt[Offset] != K3_AML_NAME_OP) ||
        !MatchPortName (&Dsdt[Offset + 1], "MAC", Port) ||
        (Dsdt[Offset + 5] != K3_AML_BUFFER_OP))
    {
      continue;
    }

    PkgStart = Offset + 6;
    if (!DecodeAmlPkgLength (
           &Dsdt[PkgStart],
           DeviceEnd - PkgStart,
           &PkgLength,
           &PkgLenBytes
           ))
    {
      continue;
    }

    if ((PkgLength < PkgLenBytes) ||
        (PkgLength > DeviceEnd - PkgStart))
    {
      continue;
    }

    DataStart = PkgStart + PkgLenBytes;
    if (!DecodeAmlInteger (
           &Dsdt[DataStart],
           PkgLength - PkgLenBytes,
           &BufferSize,
           &BufferSizeBytes
           ))
    {
      continue;
    }

    if ((BufferSize != MAC_ADDR_SIZE) ||
        (PkgLength != PkgLenBytes + BufferSizeBytes + MAC_ADDR_SIZE))
    {
      continue;
    }

    // Avoid ambiguous replacements: each MACn must occur exactly once in ETHn.
    if (*MacBuffer != NULL) {
      *MacBuffer = NULL;
      return EFI_COMPROMISED_DATA;
    }

    *MacBuffer = &Dsdt[DataStart + BufferSizeBytes];
  }

  return (*MacBuffer != NULL) ? EFI_SUCCESS : EFI_NOT_FOUND;
}

STATIC
BOOLEAN
ReadBoardMacRange (
  OUT UINT8   BaseMac[MAC_ADDR_SIZE],
  OUT UINT16  *MacCount
  )
{
  EFI_STATUS              Status;
  PLATFORM_INFO_PROTOCOL  *PlatformInfo;
  EFI_MAC_ADDRESS         EfiMac;
  UINT8                   CountBuffer[sizeof (UINT16) + 1];

  ZeroMem (&EfiMac, sizeof (EfiMac));
  ZeroMem (BaseMac, MAC_ADDR_SIZE);
  ZeroMem (CountBuffer, sizeof (CountBuffer));
  *MacCount = 0;

  Status = gBS->LocateProtocol (
                  &gSpacemitPlatformInfoProtocolGuid,
                  NULL,
                  (VOID **)&PlatformInfo
                  );
  if (EFI_ERROR (Status) || (PlatformInfo == NULL)) {
    DEBUG ((
      DEBUG_WARN,
      "K3 GMAC ACPI: PlatformInfo unavailable (%r), leaving MACs zero\n",
      Status
      ));
    return FALSE;
  }

  //
  // Read the base MAC address from EEPROM TLV 0x24.
  //
  Status = PlatformInfo->GetPlatformInfo (
                           PlatformInfo,
                           "ethaddr",
                           &EfiMac,
                           sizeof (EfiMac)
                           );
  if (!EFI_ERROR (Status)) {
    CopyMem (BaseMac, EfiMac.Addr, MAC_ADDR_SIZE);
  }

  if (EFI_ERROR (Status) || !IsValidMac (BaseMac)) {
    DEBUG ((
      DEBUG_WARN,
      "K3 GMAC ACPI: EEPROM base MAC missing/invalid (%r)\n",
      Status
      ));
    ZeroMem (BaseMac, MAC_ADDR_SIZE);
    return FALSE;
  }

  //
  // Read the MAC count from EEPROM TLV 0x2A.
  //
  // GetTlvInfo() appends a NUL byte after the TLV data.
  // Allocate one extra byte to avoid an out-of-bounds write.
  //
  Status = PlatformInfo->GetPlatformInfo (
                           PlatformInfo,
                           "ethaddr_count",
                           CountBuffer,
                           sizeof (CountBuffer)
                           );
  if (EFI_ERROR (Status)) {
    DEBUG ((
      DEBUG_WARN,
      "K3 GMAC ACPI: EEPROM MAC count missing (%r)\n",
      Status
      ));
    return FALSE;
  }

  //
  // PlatformInfoDxe already converts the 16-bit TLV value
  // from big-endian to native byte order.
  //
  CopyMem (MacCount, CountBuffer, sizeof (*MacCount));

  DEBUG ((
    DEBUG_INFO,
    "K3 GMAC ACPI: EEPROM base MAC %02x:%02x:%02x:%02x:%02x:%02x, count=%u\n",
    BaseMac[0],
    BaseMac[1],
    BaseMac[2],
    BaseMac[3],
    BaseMac[4],
    BaseMac[5],
    (UINT32)*MacCount
    ));

  return TRUE;
}

STATIC
EFI_STATUS
EFIAPI
Fixup (
  IN     ACPI_WORKER  *This,
  IN OUT LIST_ENTRY   *TableList
  )
{
  ACPI_TABLE_LIST_ENTRY        *Entry;
  EFI_ACPI_DESCRIPTION_HEADER  *Dsdt;
  EFI_STATUS                   Status;
  UINT8                        *Targets[K3_GMAC_COUNT];
  UINT8                        Pending[K3_GMAC_COUNT][MAC_ADDR_SIZE];
  UINT8                        BaseMac[MAC_ADDR_SIZE];
  UINT8                        UseMask;
  UINT16                       MacCount;
  UINTN                        Port;
  UINT8                        Ordinal;
  BOOLEAN                      HaveRange;

  Entry = AcpiFindTableFromListBySignature (
            TableList,
            EFI_ACPI_6_6_DIFFERENTIATED_SYSTEM_DESCRIPTION_TABLE_SIGNATURE
            );
  if (Entry == NULL) {
    DEBUG ((DEBUG_WARN, "K3 GMAC ACPI: DSDT not found; skipping MAC fixup\n"));
    return EFI_SUCCESS;
  }

  Dsdt = (EFI_ACPI_DESCRIPTION_HEADER *)Entry->Table;
  if ((Dsdt == NULL) ||
      (Dsdt->Length < sizeof (*Dsdt)) ||
      (Dsdt->Length > 2 * 1024 * 1024))
  {
    DEBUG ((DEBUG_WARN, "K3 GMAC ACPI: invalid DSDT length; skipping MAC fixup\n"));
    return EFI_SUCCESS;
  }

  UseMask = PcdGet8 (PcdGmacUseMask) & K3_GMAC_MASK;
  ZeroMem (Targets, sizeof (Targets));
  ZeroMem (Pending, sizeof (Pending));

  // Validate all four template objects before changing any DSDT bytes.
  for (Port = 0; Port < K3_GMAC_COUNT; Port++) {
    Status = FindMacBuffer ((UINT8 *)Dsdt, Dsdt->Length, Port, &Targets[Port]);
    if (Status == EFI_COMPROMISED_DATA) {
      DEBUG ((DEBUG_WARN, "K3 GMAC ACPI: ambiguous MAC%u object; skipping all MAC fixups\n", (UINT32)Port));
      return EFI_SUCCESS;
    }

    if ((Status == EFI_NOT_FOUND) && ((UseMask & (1U << Port)) != 0)) {
      DEBUG ((DEBUG_WARN, "K3 GMAC ACPI: enabled ETH%u has no MAC%u Buffer(6)\n", (UINT32)Port, (UINT32)Port));
    }
  }

  HaveRange = ReadBoardMacRange (BaseMac, &MacCount);
  Ordinal   = 0;

  for (Port = 0; Port < K3_GMAC_COUNT; Port++) {
    if ((UseMask & (1U << Port)) == 0) {
      continue;
    }

    if (HaveRange && (Ordinal < MacCount) &&
        !IncrementMac (BaseMac, Ordinal, Pending[Port]))
    {
      // Do not write an invalid, wrapped or multicast address.
      ZeroMem (Pending[Port], MAC_ADDR_SIZE);
      DEBUG ((DEBUG_WARN, "K3 GMAC ACPI: derived ETH%u MAC invalid\n", (UINT32)Port));
    }

    Ordinal++;
  }

  for (Port = 0; Port < K3_GMAC_COUNT; Port++) {
    if (Targets[Port] == NULL) {
      continue;
    }

    // Zero for disabled/unallocated ports; template remains valid with no TLV.
    CopyMem (Targets[Port], Pending[Port], MAC_ADDR_SIZE);
    DEBUG ((
      DEBUG_INFO,
      "K3 GMAC ACPI: ETH%u MAC %02x:%02x:%02x:%02x:%02x:%02x\n",
      (UINT32)Port,
      Pending[Port][0], Pending[Port][1], Pending[Port][2],
      Pending[Port][3], Pending[Port][4], Pending[Port][5]
      ));
  }

  // AcpiFactoryInstallTables() recalculates ACPI checksums before installing.
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
K3AcpiDsdtGmacMacLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  mOps.GenerateTables   = NULL;
  mOps.FixupTables      = Fixup;
  mOps.ReleaseResources = NULL; // No private allocations to release.
  return AcpiWorkerRegisterInstance (&mWorker);
}

EFI_STATUS
EFIAPI
K3AcpiDsdtGmacMacLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  return AcpiWorkerDeregisterInstance (mWorker.Name);
}
