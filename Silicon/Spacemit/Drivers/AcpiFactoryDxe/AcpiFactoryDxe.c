/** @file
  ACPI Factory DXE Driver, to generate and install ACPI tables.

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Protocol/AcpiTable.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>

#define DEBUG_PRINT_ACPI_HEADER(DebugLevel, PrefixStr, AcpiHeader, SuffixStr, ...)    \
  DEBUG ((                                                                            \
    DebugLevel,                                                                       \
    "%a: " PrefixStr "ACPI table: %c%c%c%c (Length: 0x%x)" SuffixStr,                 \
    __func__,                                                                         \
    ((AcpiHeader)->Signature & 0xff),                                                 \
    (((AcpiHeader)->Signature >> 8) & 0xff),                                          \
    (((AcpiHeader)->Signature >> 16) & 0xff),                                         \
    (((AcpiHeader)->Signature >> 24) & 0xff),                                         \
    (AcpiHeader)->Length,                                                             \
    ##__VA_ARGS__                                                                     \
    ))

STATIC
EFI_STATUS
AcpiFactoryExecuteGenerateTables (
  IN CONST  LIST_ENTRY    *AcpiWorkerList,
  IN OUT    LIST_ENTRY    *AcpiTableList
  )
{
  EFI_STATUS                Status;
  BOOLEAN                   OnceFailed;
  LIST_ENTRY                *Entry;
  ACPI_WORKER               *AcpiWorker;
  VOID                      **AcpiTables;
  UINTN                     NumAcpiTables;
  ACPI_TABLE_LIST_ENTRY     *AcpiTableListEntry;
  UINTN                     Index;

  OnceFailed = FALSE;

  BASE_LIST_FOR_EACH (Entry, AcpiWorkerList) {
    AcpiWorker = LIST_ENTRY_TO_ACPI_WORKER (Entry);

    if (AcpiWorker->Ops == NULL || AcpiWorker->Ops->GenerateTables == NULL) {
      continue;
    }

    DEBUG ((DEBUG_INFO, "ACPI worker [%a]: GenerateTables()\n", AcpiWorker->Name));

    Status = AcpiWorker->Ops->GenerateTables (AcpiWorker, &AcpiTables, &NumAcpiTables);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: ACPI worker [%a]: GenerateTables() error: %r\n",
              __func__, AcpiWorker->Name, Status));
      OnceFailed = TRUE;
      continue;
    }

    //
    // Insert the generated ACPI tables into the ACPI table list.
    // The memory of the list entries themselves will be released after ACPI
    // tables are installed.
    //
    for (Index = 0; Index < NumAcpiTables; Index++) {
      AcpiTableListEntry = AllocateZeroPool (sizeof (ACPI_TABLE_LIST_ENTRY));
      if (AcpiTableListEntry == NULL) {
        DEBUG ((DEBUG_ERROR,
                "%a: Failed to allocate memory for table entry %u of ACPI worker [%a]\n",
                __func__,
                Index,
                AcpiWorker->Name));
        OnceFailed = TRUE;
        continue;
      }
      AcpiTableListEntry->Table = AcpiTables[Index];
      InsertTailList (AcpiTableList, &AcpiTableListEntry->Link);
    }
  }

  return OnceFailed ? EFI_UNSUPPORTED : EFI_SUCCESS;
}

STATIC
EFI_STATUS
AcpiFactoryExecuteFixupTables (
  IN CONST  LIST_ENTRY    *AcpiWorkerList,
  IN OUT    LIST_ENTRY    *AcpiTableList
  )
{
  EFI_STATUS                Status;
  BOOLEAN                   OnceFailed;
  LIST_ENTRY                *Entry;
  ACPI_WORKER               *AcpiWorker;

  OnceFailed = FALSE;

  BASE_LIST_FOR_EACH (Entry, AcpiWorkerList) {
    AcpiWorker = LIST_ENTRY_TO_ACPI_WORKER (Entry);

    if (AcpiWorker->Ops == NULL || AcpiWorker->Ops->FixupTables == NULL) {
      continue;
    }

    DEBUG ((DEBUG_INFO, "ACPI worker [%a]: FixupTables()\n", AcpiWorker->Name));

    Status = AcpiWorker->Ops->FixupTables (AcpiWorker, AcpiTableList);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: ACPI worker [%a]: FixupTables() error: %r\n",
              __func__, AcpiWorker->Name, Status));
      OnceFailed = TRUE;
      continue;
    }
  }

  return OnceFailed ? EFI_UNSUPPORTED : EFI_SUCCESS;
}

STATIC
EFI_STATUS
AcpiFactoryExecuteReleaseResources (
  IN CONST  LIST_ENTRY    *AcpiWorkerList
  )
{
  EFI_STATUS                Status;
  BOOLEAN                   OnceFailed;
  LIST_ENTRY                *Entry;
  ACPI_WORKER               *AcpiWorker;

  OnceFailed = FALSE;

  BASE_LIST_FOR_EACH (Entry, AcpiWorkerList) {
    AcpiWorker = LIST_ENTRY_TO_ACPI_WORKER (Entry);

    if (AcpiWorker->Ops == NULL || AcpiWorker->Ops->ReleaseResources == NULL) {
      continue;
    }

    DEBUG ((DEBUG_INFO, "ACPI worker [%a]: ReleaseResources()\n", AcpiWorker->Name));

    Status = AcpiWorker->Ops->ReleaseResources (AcpiWorker);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: ACPI worker [%a]: ReleaseResources() error: %r\n",
              __func__, AcpiWorker->Name, Status));
      OnceFailed = TRUE;
      continue;
    }
  }

  return OnceFailed ? EFI_UNSUPPORTED : EFI_SUCCESS;
}

STATIC
EFI_STATUS
AcpiTableUpdateChecksum (
  IN OUT  UINT8   *TableBuffer,
  IN      UINTN   Size
  )
{
  UINTN   ChecksumOffset;

  if (TableBuffer == NULL || Size == 0) {
    return EFI_INVALID_PARAMETER;
  }

  ChecksumOffset = OFFSET_OF (EFI_ACPI_DESCRIPTION_HEADER, Checksum);

  //
  // Set checksum to 0 first.
  //
  TableBuffer[ChecksumOffset] = 0;

  //
  // Update checksum value.
  //
  TableBuffer[ChecksumOffset] = CalculateCheckSum8 (TableBuffer, Size);

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
AcpiFactoryInstallTables (
  IN CONST  LIST_ENTRY    *AcpiTableList
  )
{
  EFI_STATUS                  Status;
  EFI_ACPI_TABLE_PROTOCOL     *AcpiTableProtocol;
  LIST_ENTRY                  *Entry;
  ACPI_TABLE_LIST_ENTRY       *AcpiTableListEntry;
  EFI_ACPI_COMMON_HEADER      *AcpiTable;
  UINTN                       AcpiTableSize;
  UINTN                       AcpiTableKey;

  Status = gBS->LocateProtocol (&gEfiAcpiTableProtocolGuid, NULL, (VOID **) &AcpiTableProtocol);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to locate ACPI Table Protocol\n", __func__));
    return EFI_UNSUPPORTED;
  }

  BASE_LIST_FOR_EACH (Entry, AcpiTableList) {
    AcpiTableListEntry = LIST_ENTRY_TO_ACPI_TABLE_LIST_ENTRY (Entry);

    AcpiTable = (EFI_ACPI_COMMON_HEADER *) AcpiTableListEntry->Table;
    AcpiTableSize = AcpiTable->Length;

    Status = AcpiTableUpdateChecksum ((UINT8 *) AcpiTable, AcpiTableSize);
    if (Status != EFI_SUCCESS) {
      DEBUG_PRINT_ACPI_HEADER (DEBUG_ERROR, "Failed to update checksum of ", AcpiTable, "\n");
      return Status;
    }

    DEBUG_PRINT_ACPI_HEADER (DEBUG_INFO, "Install ", AcpiTable, "\n");

    Status = AcpiTableProtocol->InstallAcpiTable (AcpiTableProtocol,
                                                  AcpiTable,
                                                  AcpiTableSize,
                                                  &AcpiTableKey);
    if (Status != EFI_SUCCESS) {
      DEBUG_PRINT_ACPI_HEADER (DEBUG_ERROR, "Failed to install ", AcpiTable, "\n");
      return Status;
    }
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
AcpiFactoryDxeEntryPoint (
  IN EFI_HANDLE         ImageHandle,
  IN EFI_SYSTEM_TABLE   *SystemTable
  )
{
  EFI_STATUS                  ReleaseStatus;
  EFI_STATUS                  Status;
  CONST LIST_ENTRY            *AcpiWorkerList;
  LIST_ENTRY                  AcpiTableList;
  LIST_ENTRY                  *Entry;
  LIST_ENTRY                  *NextEntry;
  ACPI_TABLE_LIST_ENTRY       *AcpiTableListEntry;

  AcpiWorkerList = AcpiWorkerGetList ();
  if (AcpiWorkerList == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get the list of ACPI workers\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto Out;
  }

  InitializeListHead (&AcpiTableList);

  Status = AcpiFactoryExecuteGenerateTables (AcpiWorkerList, &AcpiTableList);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: GenerateTables() of some ACPI workers failed\n", __func__));
    goto ReleaseResources;
  }

  Status = AcpiFactoryExecuteFixupTables (AcpiWorkerList, &AcpiTableList);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: FixupTables() of some ACPI workers failed\n", __func__));
    goto ReleaseResources;
  }

  Status = AcpiFactoryInstallTables (&AcpiTableList);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to install ACPI tables\n", __func__));
    goto ReleaseResources;
  }

  Status = EFI_SUCCESS;

ReleaseResources:
  // ASSERT() if failed to install ACPI tables.
  ASSERT_EFI_ERROR (Status);

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &AcpiTableList) {
    AcpiTableListEntry = LIST_ENTRY_TO_ACPI_TABLE_LIST_ENTRY (Entry);
    RemoveEntryList (Entry);
    FreePool (AcpiTableListEntry);
  }
  ReleaseStatus = AcpiFactoryExecuteReleaseResources (AcpiWorkerList);
  if (ReleaseStatus != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: ReleaseResources() of some ACPI workers failed\n", __func__));
    if (Status == EFI_SUCCESS) {
      Status = ReleaseStatus;
    }
  }
Out:
  return Status;
}
