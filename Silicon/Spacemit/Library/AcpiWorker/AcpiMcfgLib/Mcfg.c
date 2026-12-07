/** @file
  ACPI worker: generate MCFG

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <IndustryStandard/MemoryMappedConfigurationSpaceAccessTable.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>

#include "AcpiMcfgLib.h"

EFI_STATUS
EFIAPI
McfgConstruct (
  IN OUT    VOID                        *Mcfg,
  IN        UINTN                       McfgSize,
  IN CONST  ACPI_MCFG_WORKER_PRIVATE    *Private
  )
{
  EFI_ACPI_MEMORY_MAPPED_CONFIGURATION_BASE_ADDRESS_TABLE_HEADER                          *McfgHeader;
  EFI_ACPI_DESCRIPTION_HEADER                                                             *AcpiHeader;
  EFI_ACPI_MEMORY_MAPPED_ENHANCED_CONFIGURATION_SPACE_BASE_ADDRESS_ALLOCATION_STRUCTURE   *McfgStruct;
  UINTN                                                                                   ConfigIndex;
  PCI_ROOT_BRIDGE_RESOURCE_CONFIG_DATA                                                    *Config;

  McfgHeader = (EFI_ACPI_MEMORY_MAPPED_CONFIGURATION_BASE_ADDRESS_TABLE_HEADER *) Mcfg;
  AcpiHeader = &McfgHeader->Header;

  //
  // ACPI header
  //
  AcpiHeader->Signature =
    EFI_ACPI_6_6_PCI_EXPRESS_MEMORY_MAPPED_CONFIGURATION_SPACE_BASE_ADDRESS_DESCRIPTION_TABLE_SIGNATURE;
  AcpiHeader->Length = McfgSize;
  AcpiHeader->Revision = EFI_ACPI_MEMORY_MAPPED_CONFIGURATION_SPACE_ACCESS_TABLE_REVISION;
  // The actual checksum will be calculated before the ACPI table is installed in AcpiFactoryDxe.
  AcpiHeader->Checksum = 0;
  CopyMem ((VOID *) AcpiHeader->OemId,
           PcdGetPtr (PcdAcpiDefaultOemId),
           MIN (PcdGetSize (PcdAcpiDefaultOemId), sizeof (AcpiHeader->OemId)));
  AcpiHeader->OemTableId = PcdGet64 (PcdAcpiDefaultOemTableId);
  AcpiHeader->OemRevision = PcdGet32 (PcdAcpiDefaultOemRevision);
  AcpiHeader->CreatorId = PcdGet32 (PcdAcpiDefaultCreatorId);
  AcpiHeader->CreatorRevision = PcdGet32 (PcdAcpiDefaultCreatorRevision);

  //
  // MCFG fields before structures
  //
  McfgHeader->Reserved = EFI_ACPI_RESERVED_QWORD;

  //
  // MCFG structures
  //
  McfgStruct = Mcfg + sizeof (EFI_ACPI_MEMORY_MAPPED_CONFIGURATION_BASE_ADDRESS_TABLE_HEADER);
  for (ConfigIndex = 0; ConfigIndex < Private->PciRbResConfig->ArrayNum; ConfigIndex++) {
    Config = &Private->PciRbResConfig->ArrayData[ConfigIndex];

    if (!Config->IsEnabled) {
      continue;
    }

    McfgStruct->BaseAddress = Config->ConfigBase;
    McfgStruct->PciSegmentGroupNumber = Config->Segment;
    McfgStruct->StartBusNumber = Config->BusBase;
    McfgStruct->EndBusNumber = Config->BusLimit;
    McfgStruct->Reserved = EFI_ACPI_RESERVED_DWORD;

    McfgStruct++;
  }

  return EFI_SUCCESS;
}
