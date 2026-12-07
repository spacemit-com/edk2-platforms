/** @file
  ACPI worker: get ACPI tables from Firmware Volume

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <Protocol/FirmwareVolume2.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/AcpiWorkerPcdConfig.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>

typedef struct {
  VOID    **AcpiTables;
  UINTN   NumAcpiTables;
} ACPI_TABLES_FROM_FV_WORKER_PRIVATE;

STATIC
EFI_STATUS
LocateFwVolInstanceWithAcpiTables (
  IN  CONST   EFI_GUID                        *AcpiFileName,
  OUT         EFI_FIRMWARE_VOLUME2_PROTOCOL   **Instance
  )
{
  EFI_STATUS                          Status;
  BOOLEAN                             AcpiFileIsFound;
  EFI_HANDLE                          *HandleBuffer;
  UINTN                               NumHandles;
  UINTN                               Index;
  EFI_FIRMWARE_VOLUME2_PROTOCOL       *FwVolProtocol;
  UINTN                               FileSize;
  EFI_FV_FILETYPE                     FileType;
  EFI_FV_FILE_ATTRIBUTES              FileAttr;
  UINT32                              AuthStatus;

  AcpiFileIsFound = FALSE;

  if (AcpiFileName == NULL || Instance == NULL) {
    Status = EFI_INVALID_PARAMETER;
    goto Out;
  }

  //
  // Locate Firmware Volume2 Protocol.
  //
  Status = gBS->LocateHandleBuffer (ByProtocol,
                                    &gEfiFirmwareVolume2ProtocolGuid,
                                    NULL,
                                    &NumHandles,
                                    &HandleBuffer);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to locate Firmware Volume2 Protocol\n", __func__));
    goto Out;
  }

  //
  // Look for FV with ACPI storage file.
  //
  for (Index = 0; Index < NumHandles; Index++) {
    //
    // Get the protocol on this handle.
    // This should not fail because of LocateHandleBuffer.
    //
    Status = gBS->HandleProtocol (HandleBuffer[Index],
                                  &gEfiFirmwareVolume2ProtocolGuid,
                                  (VOID **) &FwVolProtocol);
    if (Status != EFI_SUCCESS) {
      goto FreeHandleBuffer;
    }

    //
    // See if it has the ACPI storage file.
    //
    Status = FwVolProtocol->ReadFile (FwVolProtocol,
                                      AcpiFileName,
                                      NULL,
                                      &FileSize,
                                      &FileType,
                                      &FileAttr,
                                      &AuthStatus);
    if (Status == EFI_SUCCESS) {
      AcpiFileIsFound = TRUE;
      break;
    }
  }

  if (AcpiFileIsFound) {
    *Instance = FwVolProtocol;
    Status = EFI_SUCCESS;
  } else {
    Status = EFI_NOT_FOUND;
  }

FreeHandleBuffer:
  gBS->FreePool (HandleBuffer);
Out:
  return Status;
}

STATIC
EFI_STATUS
EFIAPI
AcpiTablesFromFvOpGenerateTables (
  IN    ACPI_WORKER     *This,
  OUT   VOID            ***Tables,
  OUT   UINTN           *NumTables
  )
{
  EFI_STATUS                          Status;
  ACPI_TABLES_FROM_FV_WORKER_PRIVATE  *Private;
  ACPI_WORKER_PCD_TABLE_FILES         *AcpiFiles;
  UINTN                               FileIndex;
  UINTN                               NumAcpiTables;
  EFI_GUID                            *FileName;

  EFI_FIRMWARE_VOLUME2_PROTOCOL       *FwVolProtocol;
  UINTN                               SecInstance;
  EFI_ACPI_COMMON_HEADER              *TableRead;
  UINTN                               SecSize;
  UINT32                              AuthStatus;
  LIST_ENTRY                          AcpiTableList;
  ACPI_TABLE_LIST_ENTRY               *AcpiTableEntry;
  LIST_ENTRY                          *Entry;
  LIST_ENTRY                          *NextEntry;
  UINTN                               Index;

  if (This == NULL || Tables == NULL || NumTables == NULL) {
    Status = EFI_INVALID_PARAMETER;
    goto Out;
  }

  Private = (ACPI_TABLES_FROM_FV_WORKER_PRIVATE *) This->Private;

  //
  // Get the Firmware File names (GUIDs) of ACPI storage files.
  //
  AcpiFiles = (ACPI_WORKER_PCD_TABLE_FILES *) PcdGetPtr (PcdAcpiWorkerTableFiles);
  if (AcpiFiles == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get PcdAcpiWorkerTableFiles\n", __func__));
    goto Out;
  }

  InitializeListHead (&AcpiTableList);
  NumAcpiTables = 0;

  for (FileIndex = 0; FileIndex < AcpiFiles->Num; FileIndex++) {
    FileName = &AcpiFiles->File[FileIndex];

    //
    // Locate the Firmware Volume Protocol instance of this ACPI storage file.
    //
    Status = LocateFwVolInstanceWithAcpiTables (FileName, &FwVolProtocol);
    if (Status == EFI_NOT_FOUND) {
      continue;
    } else if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to locate FV instance with ACPI tables\n", __func__));
      goto Out;
    }

    DEBUG ((DEBUG_INFO, "%a: Read ACPI tables from Firmware File %g\n", __func__, FileName));

    //
    // Read tables from this storage file.
    //
    SecInstance = 0;
    while (Status == EFI_SUCCESS) {
      //
      // Set TableRead to NULL, ensure this buffer will be allocated by
      // ReadSection() via Boot Services.
      //
      TableRead = NULL;

      Status = FwVolProtocol->ReadSection (FwVolProtocol,
                                           FileName,
                                           EFI_SECTION_RAW,
                                           SecInstance,
                                           (VOID **) &TableRead,
                                           &SecSize,
                                           &AuthStatus);
      if (Status != EFI_SUCCESS) {
        break;
      }

      //
      // Insert the ACPI table read into the temporary list.
      //
      AcpiTableEntry = AllocateZeroPool (sizeof (ACPI_TABLE_LIST_ENTRY));
      if (AcpiTableEntry == NULL) {
        DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for ACPI_TABLE_LIST_ENTRY\n", __func__));
        Status = EFI_OUT_OF_RESOURCES;
        goto FreeAcpiTableList;
      }
      AcpiTableEntry->Table = TableRead;
      InsertTailList (&AcpiTableList, &AcpiTableEntry->Link);
      NumAcpiTables++;

      SecInstance++;
    }
  }

  //
  // Allocate an array to store the ACPI tables.
  //
  Private->AcpiTables = AllocateZeroPool (sizeof (VOID *) * NumAcpiTables);
  if (Private->AcpiTables == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to allocate memory for array to store ACPI tables\n", __func__));
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrFreeAcpiTables;
  }

  //
  // Save the ACPI tables into the array.
  //
  Index = 0;
  BASE_LIST_FOR_EACH (Entry, &AcpiTableList) {
    AcpiTableEntry = LIST_ENTRY_TO_ACPI_TABLE_LIST_ENTRY (Entry);
    Private->AcpiTables[Index] = AcpiTableEntry->Table;
    Index++;
  }
  Private->NumAcpiTables = NumAcpiTables;

  *Tables = Private->AcpiTables;
  *NumTables = Private->NumAcpiTables;

  Status = EFI_SUCCESS;
  //
  // On success, we should keep the ACPI table buffers allocated by
  // ReadSection() alive and only release the temporary list itself.
  //
  goto FreeAcpiTableList;

ErrFreeAcpiTables:
  //
  // Release the ACPI table buffers allocated by ReadSection().
  //
  BASE_LIST_FOR_EACH (Entry, &AcpiTableList) {
    AcpiTableEntry = LIST_ENTRY_TO_ACPI_TABLE_LIST_ENTRY (Entry);
    FreePool (AcpiTableEntry->Table);
  }
FreeAcpiTableList:
  //
  // Release the temporary list.
  //
  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &AcpiTableList) {
    AcpiTableEntry = LIST_ENTRY_TO_ACPI_TABLE_LIST_ENTRY (Entry);
    RemoveEntryList (Entry);
    FreePool (AcpiTableEntry);
  }
Out:
  return Status;
}

STATIC
EFI_STATUS
EFIAPI
AcpiTablesFromFvOpReleaseResources (
  IN    ACPI_WORKER     *This
  )
{
  ACPI_TABLES_FROM_FV_WORKER_PRIVATE  *Private;
  UINTN                               Index;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_TABLES_FROM_FV_WORKER_PRIVATE *) This->Private;

  if (Private->AcpiTables != NULL) {
    for (Index = 0; Index < Private->NumAcpiTables; Index++) {
      // Free memory allocated by ReadSection().
      gBS->FreePool (Private->AcpiTables[Index]);
    }
    // Free memory of the array itself.
    FreePool (Private->AcpiTables);

    Private->AcpiTables = NULL;
    Private->NumAcpiTables = 0;
  }

  return EFI_SUCCESS;
}

STATIC ACPI_WORKER_OPS mAcpiTablesFromFvWorkerOps = {
  .GenerateTables       = AcpiTablesFromFvOpGenerateTables,
  .FixupTables          = NULL,
  .ReleaseResources     = AcpiTablesFromFvOpReleaseResources,
};

STATIC ACPI_TABLES_FROM_FV_WORKER_PRIVATE mAcpiTablesFromFvWorkerPrivate = {
  .AcpiTables       = NULL,
  .NumAcpiTables    = 0,
};

STATIC ACPI_WORKER mAcpiTablesFromFvWorker = {
  .Name     = "AcpiTablesFromFv",
  .Ops      = &mAcpiTablesFromFvWorkerOps,
  .Private  = &mAcpiTablesFromFvWorkerPrivate,
};

/**
  Constructor to do initializations.

  @param  ImageHandle   The image handle.
  @param  SystemTable   The system table.

  @retval EFI_SUCCESS   Succeed.
  @retval Other         Return error status.

**/
EFI_STATUS
EFIAPI
AcpiTablesFromFvLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS    Status;

  Status = AcpiWorkerRegisterInstance (&mAcpiTablesFromFvWorker);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to register ACPI worker \"%a\"\n",
            __func__, mAcpiTablesFromFvWorker.Name));
    return Status;
  }

  return EFI_SUCCESS;
}

/**
  Destructor to free resources.

  @param  ImageHandle   The image handle.
  @param  SystemTable   The system table.

  @retval EFI_SUCCESS   Always returns EFI_SUCCESS.

**/
EFI_STATUS
EFIAPI
AcpiTablesFromFvLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS    Status;

  Status = AcpiWorkerDeregisterInstance (mAcpiTablesFromFvWorker.Name);
  if (Status != EFI_SUCCESS){
    DEBUG ((DEBUG_ERROR, "%a: Failed to deregister ACPI worker \"%a\"\n",
            __func__, mAcpiTablesFromFvWorker.Name));
  }

  return EFI_SUCCESS;
}
