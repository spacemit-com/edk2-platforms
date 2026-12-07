/** @file
  Provides interfaces about gathering information from FDT.

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtLib.h>
#include <Library/HobLib.h>
#include <Library/MemoryAllocationLib.h>

#include <Library/FdtGatherLib.h>

// Helper macro to get the FDT_GATHER_ENTITY instance from its LIST_ENTRY member.
#define LIST_ENTRY_TO_FDT_GATHER_ENTITY(Entry)   \
  BASE_CR (Entry, FDT_GATHER_ENTITY, Link)

STATIC LIST_ENTRY mFdtGatherEntityList = INITIALIZE_LIST_HEAD_VARIABLE (mFdtGatherEntityList);

/**
  Get FDT base address form HOB.

  @param    VOID

  @retval   The FDT base address on success, otherwise NULL on failure.

**/
VOID *
EFIAPI
FdtGetBaseFromHob (
  VOID
  )
{
  VOID    *Hob;
  VOID    *FdtBase;

  Hob = GetFirstGuidHob (&gFdtHobGuid);
  if ((Hob == NULL) || (GET_GUID_HOB_DATA_SIZE (Hob) != sizeof (UINT64))) {
    DEBUG ((DEBUG_ERROR, "%a: FDT HOB not found\n", __func__));
    return NULL;
  }

  FdtBase = (VOID *)(*((UINT64 *) GET_GUID_HOB_DATA (Hob)));

  if (0 != FdtCheckHeader (FdtBase)) {
    DEBUG ((DEBUG_ERROR, "%a: Not valid FDT at 0x%p\n", __func__, FdtBase));
    return NULL;
  }

  return FdtBase;
}

/**
  Register a FDT_GATHER entity.

  @param  Name          Entity name (Unicode string).
  @param  Ops           Pointer to entity operations.
  @param  Private       Pointer to entity private data.

  @retval EFI_SUCCESS   Succeed.
  @retval Other         Return error status.

**/
EFI_STATUS
EFIAPI
FdtGatherRegisterEntity (
  IN CONST  CHAR16                *Name,
  IN        FDT_GATHER_OPS        *Ops,
  IN        VOID                  *Private
  )
{
  EFI_STATUS                Status;
  FDT_GATHER_ENTITY     *Entity;

  if (Name == NULL || Ops == NULL) {
    Status = EFI_INVALID_PARAMETER;
    goto ErrOut;
  }

  Entity = (FDT_GATHER_ENTITY *) AllocateZeroPool (sizeof (FDT_GATHER_ENTITY));
  if (Entity == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto ErrOut;
  }

  Entity->Name = Name;
  Entity->Ops = Ops;
  Entity->Private = Private;

  InsertTailList (&mFdtGatherEntityList, &Entity->Link);

  return EFI_SUCCESS;

ErrOut:
  return Status;
}

/**
  Deregister a FDT_GATHER entity.

  @param  Name            Entity name (Unicode string).

  @retval EFI_SUCCESS     Succeed.
  @retval EFI_NOT_FOUND   Entity with this name not found.
  @retval Other           Return error status.

**/
EFI_STATUS
EFIAPI
FdtGatherDeregisterEntity (
  IN CONST  CHAR16    *Name
  )
{
  LIST_ENTRY              *Entry;
  LIST_ENTRY              *NextEntry;
  FDT_GATHER_ENTITY       *Entity;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &mFdtGatherEntityList) {
    Entity = LIST_ENTRY_TO_FDT_GATHER_ENTITY (Entry);

    if (0 == StrCmp (Entity->Name, Name)) {
      RemoveEntryList (Entry);
      FreePool (Entity);
      return EFI_SUCCESS;
    }
  }

  return EFI_NOT_FOUND;
}

/**
  Iterate all FDT_GATHER entites and execute each GetInfo() of them.

  @param  FdtBase         FDT base address.

  @retval EFI_SUCCESS     Succeed.
  @retval Other           Return error status.

**/
EFI_STATUS
EFIAPI
FdtGatherExecuteGetInfo (
  IN CONST  VOID    *FdtBase
  )
{
  EFI_STATUS              Status;
  LIST_ENTRY              *Entry;
  FDT_GATHER_ENTITY       *Entity;
  BOOLEAN                 OnceFailed;

  OnceFailed = FALSE;

  BASE_LIST_FOR_EACH (Entry, &mFdtGatherEntityList) {
    Entity = LIST_ENTRY_TO_FDT_GATHER_ENTITY (Entry);

    if (Entity->Ops == NULL || Entity->Ops->GetInfo == NULL) {
      continue;
    }

    Status = Entity->Ops->GetInfo (Entity, FdtBase);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_WARN, "%a: FDT_GATHER entity %s: GetInfo error: %d\n",
              __func__, Entity->Name, Status));
      OnceFailed = TRUE;
    }
  }

  return OnceFailed ? EFI_UNSUPPORTED : EFI_SUCCESS;
}

