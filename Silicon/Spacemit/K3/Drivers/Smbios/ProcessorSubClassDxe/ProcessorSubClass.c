/** @file
*  SMBIOS Processor Information for SpacemiT K3.
*  Fixed topology: 4 clusters, 16 cores total (8xX100 + 8xA100).
*  - Clusters 0-1: 4 X100 cores each (64K I$, 64K D$, 4MB L2 per cluster)
*  - Clusters 2-3: 4 A100 cores each (32K I$, 32K D$, 1MB L2 per cluster)
*
*  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include "ProcessorSubClass.h"

STATIC EFI_SMBIOS_PROTOCOL  *mSmbios = NULL;

//
// Per-cluster cache sizes in KB
//
STATIC CONST K3_CACHE_SIZE  mX100ClusterCache = { 64, 64, 4096 };
STATIC CONST K3_CACHE_SIZE  mA100ClusterCache = { 32, 32, 1024 };

//
// CacheConfiguration field (SMBIOS Type 7 spec):
//   bits [2:0] = Cache Level - 1 (L1=0, L2=1)
//   bit  [3]   = Socketed (0 = not socketed)
//   bit  [4]   = Reserved (0)
//   bits [6:5] = Location (00 = internal)
//   bit  [7]   = Enabled (1 = enabled)
//   bits [9:8] = Operational Mode (00 = write-through)
//
#define CACHE_CONFIG(Level)  ((UINT16)((((Level) - 1) & 0x7) | (1 << 7)))

STATIC
EFI_STATUS
AddCacheRecord (
  IN CONST CHAR8         *SocketDesignation,
  IN UINT8               CacheLevel,
  IN UINT32              SizeKB,
  IN CACHE_TYPE_DATA     CacheType,
  OUT EFI_SMBIOS_HANDLE  *CacheHandle
  )
{
  SMBIOS_TABLE_TYPE7  *Type7Record;
  UINTN               DesignLen;
  UINTN               TableSize;
  CHAR8               *OptionalStrStart;
  EFI_STATUS          Status;

  DesignLen = AsciiStrLen (SocketDesignation);
  TableSize = sizeof (SMBIOS_TABLE_TYPE7) + DesignLen + 1 + 1;

  Type7Record = AllocateZeroPool (TableSize);
  if (Type7Record == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Type7Record->Hdr.Type   = EFI_SMBIOS_TYPE_CACHE_INFORMATION;
  Type7Record->Hdr.Length = sizeof (SMBIOS_TABLE_TYPE7);
  Type7Record->Hdr.Handle = 0;

  Type7Record->SocketDesignation  = 1;
  Type7Record->CacheConfiguration = CACHE_CONFIG (CacheLevel);
  //
  // SMBIOS Type 7 size encoding: bit 15/31 selects granularity.
  //   0 = 1K granularity (value in KB, max 0x7FFF KB)
  //   1 = 64K granularity (value in 64K units, max ~2047 MB)
  //
  if ((SizeKB >> 15) == 0) {
    Type7Record->MaximumCacheSize  = (UINT16)SizeKB;
    Type7Record->MaximumCacheSize2 = SizeKB;
  } else {
    Type7Record->MaximumCacheSize  = (UINT16)((SizeKB >> 6) | BIT15);
    Type7Record->MaximumCacheSize2 = (SizeKB >> 6) | BIT31;
  }

  Type7Record->InstalledSize                 = Type7Record->MaximumCacheSize;
  Type7Record->InstalledSize2                = Type7Record->MaximumCacheSize2;
  Type7Record->SupportedSRAMType.Synchronous = 1;
  Type7Record->CurrentSRAMType.Synchronous   = 1;
  Type7Record->CacheSpeed                    = 0;
  Type7Record->ErrorCorrectionType           = CacheErrorNone;
  Type7Record->SystemCacheType               = CacheType;
  Type7Record->Associativity                 = CacheAssociativity8Way;

  OptionalStrStart = (CHAR8 *)(Type7Record + 1);
  CopyMem (OptionalStrStart, SocketDesignation, DesignLen + 1);

  *CacheHandle = SMBIOS_HANDLE_PI_RESERVED;
  Status       = mSmbios->Add (mSmbios, NULL, CacheHandle, (EFI_SMBIOS_TABLE_HEADER *)Type7Record);

  FreePool (Type7Record);
  return Status;
}

STATIC
EFI_STATUS
AddProcessorRecord (
  IN  UINT32             CoreCount,
  IN  UINT32             MaxSpeed,
  IN  UINT32             CurrentSpeed,
  IN  CONST CHAR8        *SocketDesignation,
  IN  CONST CHAR8        *PartNumber,
  IN  EFI_SMBIOS_HANDLE  L1ICacheHandle,
  IN  EFI_SMBIOS_HANDLE  L2CacheHandle,
  OUT EFI_SMBIOS_HANDLE  *ProcessorHandle
  )
{
  STATIC CONST CHAR8  Manufacturer[] = "SpacemiT";
  CHAR8               Version[32];
  CHAR8               SerialNumber[32];
  CHAR8               AssetTag[32];

  SMBIOS_TABLE_TYPE4  *Type4Record;
  UINTN               SocketLen;
  UINTN               VersionLen;
  UINTN               SerialNumLen;
  UINTN               AssetTagLen;
  UINTN               PartNumberLen;
  UINTN               TableSize;
  CHAR8               *OptionalStrStart;
  EFI_STATUS          Status;

  AsciiSPrint (Version, sizeof (Version), "K3 %a (%u cores)", PartNumber, CoreCount);
  AsciiSPrint (SerialNumber, sizeof (SerialNumber), "SpacemiT %a", PartNumber);
  AsciiSPrint (AssetTag, sizeof (AssetTag), "SpacemiT");

  SocketLen     = AsciiStrLen (SocketDesignation);
  VersionLen    = AsciiStrLen (Version);
  SerialNumLen  = AsciiStrLen (SerialNumber);
  AssetTagLen   = AsciiStrLen (AssetTag);
  PartNumberLen = AsciiStrLen (PartNumber);

  //
  // Type 4 Hdr.Length covers only the formatted area (no RISC-V specific data).
  // RISC-V processor-specific data goes in a separate Type 44 record.
  //
  TableSize = sizeof (SMBIOS_TABLE_TYPE4) +
              SocketLen + 1 +
              sizeof (Manufacturer) +
              VersionLen + 1 +
              SerialNumLen + 1 +
              AssetTagLen + 1 +
              PartNumberLen + 1 +
              1;

  Type4Record = AllocateZeroPool (TableSize);
  if (Type4Record == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Type4Record->Hdr.Type   = EFI_SMBIOS_TYPE_PROCESSOR_INFORMATION;
  Type4Record->Hdr.Length = sizeof (SMBIOS_TABLE_TYPE4);
  Type4Record->Hdr.Handle = 0;

  Type4Record->Socket                = 1;
  Type4Record->ProcessorType         = CentralProcessor;
  Type4Record->ProcessorFamily       = ProcessorFamilyIndicatorFamily2;
  Type4Record->ProcessorManufacturer = 2;
  Type4Record->ProcessorVersion      = 3;
  Type4Record->ExternalClock         = 0;
  Type4Record->MaxSpeed              = MaxSpeed;
  Type4Record->CurrentSpeed          = CurrentSpeed;
  //
  // Status: bit[6]=Socket Populated=1, bits[2:0]=CPU Status=001 (Enabled)
  //
  Type4Record->Status                   = 0x41;
  Type4Record->ProcessorUpgrade         = ProcessorUpgradeUnknown;
  Type4Record->L1CacheHandle            = L1ICacheHandle;
  Type4Record->L2CacheHandle            = L2CacheHandle;
  Type4Record->L3CacheHandle            = 0xFFFF;
  Type4Record->SerialNumber             = 4;
  Type4Record->AssetTag                 = 5;
  Type4Record->PartNumber               = 6;
  Type4Record->CoreCount                = (CoreCount <= 0xFF) ? (UINT8)CoreCount : 0xFF;
  Type4Record->EnabledCoreCount         = Type4Record->CoreCount;
  Type4Record->ThreadCount              = Type4Record->CoreCount;
  Type4Record->ProcessorCharacteristics = BIT2 | BIT3;
  Type4Record->ProcessorFamily2         = ProcessorFamilyRiscVRV64;
  Type4Record->CoreCount2               = (UINT16)CoreCount;
  Type4Record->EnabledCoreCount2        = (UINT16)CoreCount;
  Type4Record->ThreadCount2             = (UINT16)CoreCount;

  OptionalStrStart = (CHAR8 *)(Type4Record + 1);
  CopyMem (OptionalStrStart, SocketDesignation, SocketLen + 1);
  OptionalStrStart += SocketLen + 1;
  CopyMem (OptionalStrStart, Manufacturer, sizeof (Manufacturer));
  OptionalStrStart += sizeof (Manufacturer);
  CopyMem (OptionalStrStart, Version, VersionLen + 1);
  OptionalStrStart += VersionLen + 1;
  CopyMem (OptionalStrStart, SerialNumber, SerialNumLen + 1);
  OptionalStrStart += SerialNumLen + 1;
  CopyMem (OptionalStrStart, AssetTag, AssetTagLen + 1);
  OptionalStrStart += AssetTagLen + 1;
  CopyMem (OptionalStrStart, PartNumber, PartNumberLen + 1);

  *ProcessorHandle = SMBIOS_HANDLE_PI_RESERVED;
  Status           = mSmbios->Add (
                                mSmbios,
                                NULL,
                                ProcessorHandle,
                                (EFI_SMBIOS_TABLE_HEADER *)Type4Record
                                );

  FreePool (Type4Record);
  return Status;
}

STATIC
EFI_STATUS
AddProcessorSpecificRecord (
  IN EFI_SMBIOS_HANDLE  ProcessorHandle,
  IN UINTN              HartId
  )
{
  SMBIOS_TABLE_TYPE44                    *Type44Record;
  SMBIOS_RISC_V_PROCESSOR_SPECIFIC_DATA  *RiscVData;
  UINTN                                  TableSize;
  EFI_STATUS                             Status;
  EFI_SMBIOS_HANDLE                      Handle;

  //
  // Hdr.Length covers the formatted area: SMBIOS_TABLE_TYPE44 (which includes
  // one PROCESSOR_SPECIFIC_BLOCK with its Length and ProcessorArchType bytes),
  // plus the RISC-V payload that immediately follows.
  //
  TableSize = sizeof (SMBIOS_TABLE_TYPE44) +
              sizeof (SMBIOS_RISC_V_PROCESSOR_SPECIFIC_DATA) +
              2;  // double-null terminator (SMBIOS string area is always null-terminated with a trailing null)

  Type44Record = AllocateZeroPool (TableSize);
  if (Type44Record == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Type44Record->Hdr.Type   = EFI_SMBIOS_TYPE_PROCESSOR_ADDITIONAL_INFORMATION;
  Type44Record->Hdr.Length = (UINT8)(sizeof (SMBIOS_TABLE_TYPE44) +
                                     sizeof (SMBIOS_RISC_V_PROCESSOR_SPECIFIC_DATA));
  Type44Record->Hdr.Handle = 0;
  Type44Record->RefHandle  = ProcessorHandle;

  Type44Record->ProcessorSpecificBlock.Length            = sizeof (SMBIOS_RISC_V_PROCESSOR_SPECIFIC_DATA);
  Type44Record->ProcessorSpecificBlock.ProcessorArchType = ProcessorSpecificBlockArchTypeRiscVRV64;

  //
  // RISC-V payload follows immediately after PROCESSOR_SPECIFIC_BLOCK header,
  // which is the last field in SMBIOS_TABLE_TYPE44.
  //
  RiscVData = (SMBIOS_RISC_V_PROCESSOR_SPECIFIC_DATA *)(&Type44Record->ProcessorSpecificBlock + 1);

  RiscVData->Revision = SMBIOS_RISC_V_PROCESSOR_SPECIFIC_DATA_REVISION;
  RiscVData->Length   = sizeof (SMBIOS_RISC_V_PROCESSOR_SPECIFIC_DATA);

  RiscVData->HartId.Value64_L = (UINT64)HartId;
  RiscVData->HartId.Value64_H = 0;
  RiscVData->BootHartId       = (HartId == 0) ? 1 : 0;

  SbiGetMachineVendorId ((UINTN *)&RiscVData->MachineVendorId.Value64_L);
  SbiGetMachineArchId ((UINTN *)&RiscVData->MachineArchId.Value64_L);
  SbiGetMachineImplId ((UINTN *)&RiscVData->MachineImplId.Value64_L);

  RiscVData->InstSetSupported       = 0;
  RiscVData->PrivilegeModeSupported =
    SMBIOS_RISC_V_PSD_MACHINE_MODE_SUPPORTED    |
    SMBIOS_RISC_V_PSD_SUPERVISOR_MODE_SUPPORTED |
    SMBIOS_RISC_V_PSD_USER_MODE_SUPPORTED;

  RiscVData->HartXlen           = RegisterLen64;
  RiscVData->MachineModeXlen    = RegisterLen64;
  RiscVData->SupervisorModeXlen = RegisterLen64;
  RiscVData->UserModeXlen       = RegisterLen64;

  Handle = SMBIOS_HANDLE_PI_RESERVED;
  Status = mSmbios->Add (
                      mSmbios,
                      NULL,
                      &Handle,
                      (EFI_SMBIOS_TABLE_HEADER *)Type44Record
                      );

  FreePool (Type44Record);
  return Status;
}

EFI_STATUS
EFIAPI
ProcessorSubClassEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS         Status;
  EFI_SMBIOS_HANDLE  L1ICacheHandle;
  EFI_SMBIOS_HANDLE  L1DCacheHandle;
  EFI_SMBIOS_HANDLE  L2CacheHandle;
  EFI_SMBIOS_HANDLE  ProcessorHandle;
  EFI_SMBIOS_HANDLE  X100L1ICacheHandle;
  EFI_SMBIOS_HANDLE  X100L2CacheHandle;
  EFI_SMBIOS_HANDLE  A100L1ICacheHandle;
  EFI_SMBIOS_HANDLE  A100L2CacheHandle;
  UINT32             HartCount;
  UINTN              ClusterIdx;
  CHAR8              Label[32];

  Status = gBS->LocateProtocol (&gEfiSmbiosProtocolGuid, NULL, (VOID **)&mSmbios);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  HartCount = PcdGet32 (PcdHartCount);
  if ((HartCount != 8) && (HartCount != 16)) {
    DEBUG ((DEBUG_WARN, "Invalid PcdHartCount=%d, defaulting to 16\n", HartCount));
    HartCount = 16;
  }

  //
  // X100 clusters (always present)
  //
  for (ClusterIdx = 0; ClusterIdx < 2; ClusterIdx++) {
    AsciiSPrint (Label, sizeof (Label), "X100-Cluster%u L1I", (UINT32)ClusterIdx);
    Status = AddCacheRecord (Label, 1, mX100ClusterCache.L1ICache, CacheTypeInstruction, &L1ICacheHandle);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "Failed to add %a: %r\n", Label, Status));
      return Status;
    }

    AsciiSPrint (Label, sizeof (Label), "X100-Cluster%u L1D", (UINT32)ClusterIdx);
    Status = AddCacheRecord (Label, 1, mX100ClusterCache.L1DCache, CacheTypeData, &L1DCacheHandle);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "Failed to add %a: %r\n", Label, Status));
      return Status;
    }

    AsciiSPrint (Label, sizeof (Label), "X100-Cluster%u L2", (UINT32)ClusterIdx);
    Status = AddCacheRecord (Label, 2, mX100ClusterCache.L2Cache, CacheTypeUnified, &L2CacheHandle);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "Failed to add %a: %r\n", Label, Status));
      return Status;
    }

    if (ClusterIdx == 0) {
      //
      // Keep cluster 0's cache handles as the representative topology for the
      // X100 processor (all X100 clusters share the same cache geometry).
      //
      X100L1ICacheHandle = L1ICacheHandle;
      X100L2CacheHandle  = L2CacheHandle;
    }
  }

  //
  // A100 clusters (present only when HartCount=16)
  //
  if (HartCount == 16) {
    for (ClusterIdx = 2; ClusterIdx < 4; ClusterIdx++) {
      AsciiSPrint (Label, sizeof (Label), "A100-Cluster%u L1I", (UINT32)ClusterIdx);
      Status = AddCacheRecord (Label, 1, mA100ClusterCache.L1ICache, CacheTypeInstruction, &L1ICacheHandle);
      if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "Failed to add %a: %r\n", Label, Status));
        return Status;
      }

      AsciiSPrint (Label, sizeof (Label), "A100-Cluster%u L1D", (UINT32)ClusterIdx);
      Status = AddCacheRecord (Label, 1, mA100ClusterCache.L1DCache, CacheTypeData, &L1DCacheHandle);
      if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "Failed to add %a: %r\n", Label, Status));
        return Status;
      }

      AsciiSPrint (Label, sizeof (Label), "A100-Cluster%u L2", (UINT32)ClusterIdx);
      Status = AddCacheRecord (Label, 2, mA100ClusterCache.L2Cache, CacheTypeUnified, &L2CacheHandle);
      if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "Failed to add %a: %r\n", Label, Status));
        return Status;
      }

      if (ClusterIdx == 2) {
        //
        // Keep cluster 2's cache handles as the representative topology for the
        // A100 processor (all A100 clusters share the same cache geometry).
        //
        A100L1ICacheHandle = L1ICacheHandle;
        A100L2CacheHandle  = L2CacheHandle;
      }
    }
  }

  //
  // Type 4 Processor records. The SoC has two core types with different cache
  // topologies, so emit one record per type: X100 (always present) and A100
  // (present only when HartCount == 16). Each record references its own
  // cluster's cache handles (Type 4 supports only one L1/L2 handle per level).
  //
  Status = AddProcessorRecord (
             8,
             2400,
             2000,
             "CPU0",
             "X100",
             X100L1ICacheHandle,
             X100L2CacheHandle,
             &ProcessorHandle
             );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Failed to add X100 Processor record: %r\n", Status));
    return Status;
  }

  //
  // Type 44 RISC-V Processor Specific Data for the X100 boot hart (hart 0).
  //
  Status = AddProcessorSpecificRecord (ProcessorHandle, 0);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Failed to add X100 Type 44 record: %r\n", Status));
  }

  if (HartCount == 16) {
    Status = AddProcessorRecord (
               8,
               2000,
               1800,
               "CPU1",
               "A100",
               A100L1ICacheHandle,
               A100L2CacheHandle,
               &ProcessorHandle
               );
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "Failed to add A100 Processor record: %r\n", Status));
      return Status;
    }

    //
    // Type 44 RISC-V Processor Specific Data for the first A100 hart (hart 8).
    //
    Status = AddProcessorSpecificRecord (ProcessorHandle, 8);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "Failed to add A100 Type 44 record: %r\n", Status));
    }
  }

  return EFI_SUCCESS;
}
