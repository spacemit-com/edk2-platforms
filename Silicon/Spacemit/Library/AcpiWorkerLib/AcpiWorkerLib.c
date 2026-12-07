/** @file
  ACPI worker library

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AcpiHelperLib.h>
#include <Library/AmlLib/AmlLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtGatherLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>

#include <Library/AcpiWorkerLib.h>
#include <Library/AcpiWorkerPcdConfig.h>

//
// Global information among all ACPI workers
//
typedef struct {
  //
  // FDT base address.
  //
  CONST VOID    *Fdt;

  //
  // A list of ACPI_WORKER_CPU_INFO.
  //
  LIST_ENTRY    CpuInfoList;

  //
  // The next available GSI (Global System Interrupt) number that can be
  // assigned to a interrupt controller.
  //
  UINTN         NextAvailGsi;

  //
  // A list of ACPI_WORKER_INTC_INFO.
  //
  LIST_ENTRY    IntcInfoList;

  //
  // Pointer to the PCD mappings between FDT paths and ASL paths.
  //
  ACPI_WORKER_PCD_FDT_ASL_PATH_MAPPINGS   *PcdFdtAslPathMappings;
} ACPI_WORKER_GLOBAL;

STATIC ACPI_WORKER_GLOBAL   mAcpiWorkerGlobal;

STATIC LIST_ENTRY mAcpiWorkerList = INITIALIZE_LIST_HEAD_VARIABLE (mAcpiWorkerList);

typedef struct {
  LIST_ENTRY            Link;
  UINT32                Signature;
  UINT8                 OemId[6];
  UINT64                OemTableId;
  AML_ROOT_NODE_HANDLE  RootNode;
  UINTN                 RefCount;
} ACPI_WORKER_AML_CACHE_ENTRY;

STATIC LIST_ENTRY mAcpiWorkerAmlCacheList = INITIALIZE_LIST_HEAD_VARIABLE (mAcpiWorkerAmlCacheList);

/**
  Find the first ACPI_TABLE_LIST_ENTRY matches the given signature from a list.

  @param  TableList   A list of ACPI_TABLE_LIST_ENTRY.
  @param  Signature   The ACPI table signature to search for.

  @retval A pointer to the ACPI_TABLE_LIST_ENTRY found on success,
          otherwise NULL on failure.

**/
ACPI_TABLE_LIST_ENTRY *
EFIAPI
AcpiFindTableFromListBySignature (
  IN CONST  LIST_ENTRY  *TableList,
  IN        UINT32      Signature
  )
{
  LIST_ENTRY                *Entry;
  ACPI_TABLE_LIST_ENTRY     *AcpiTableListEntry;
  EFI_ACPI_COMMON_HEADER    *AcpiTable;

  BASE_LIST_FOR_EACH (Entry, TableList) {
    AcpiTableListEntry = LIST_ENTRY_TO_ACPI_TABLE_LIST_ENTRY (Entry);

    AcpiTable = (EFI_ACPI_COMMON_HEADER *) AcpiTableListEntry->Table;
    if (AcpiTable == NULL) {
      continue;
    }
    if (AcpiTable->Signature == Signature) {
      return AcpiTableListEntry;
    }
  }

  return NULL;
}

/**
  Register an ACPI worker instance.

  @param  Worker        Pointer to the ACPI worker to be registered.

  @retval EFI_SUCCESS   Succeed.
  @retval Other         Return error status.

**/
EFI_STATUS
EFIAPI
AcpiWorkerRegisterInstance (
  IN OUT  ACPI_WORKER   *Worker
  )
{
  if (Worker == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  InsertTailList (&mAcpiWorkerList, &Worker->Link);

  return EFI_SUCCESS;
}

/**
  Deregister an ACPI worker instance.

  @param  Name            Name of the ACPI worker to be deregistered.

  @retval EFI_SUCCESS     Succeed.
  @retval EFI_NOT_FOUND   ACPI worker with this name not found.
  @retval Other           Return error status.

**/
EFI_STATUS
EFIAPI
AcpiWorkerDeregisterInstance (
  IN CONST  CHAR8   *Name
  )
{
  LIST_ENTRY      *Entry;
  LIST_ENTRY      *NextEntry;
  ACPI_WORKER     *Worker;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &mAcpiWorkerList) {
    Worker = LIST_ENTRY_TO_ACPI_WORKER (Entry);

    if (0 == AsciiStrCmp (Worker->Name, Name)) {
      RemoveEntryList (Entry);
      return EFI_SUCCESS;
    }
  }

  return EFI_NOT_FOUND;
}

/**
  Get the list in which ACPI workers are registered.

  @param    VOID

  @retval   Pointer to the list on success, otherwise NULL on failure.

**/
CONST
LIST_ENTRY *
EFIAPI
AcpiWorkerGetList (
  VOID
  )
{
  return &mAcpiWorkerList;
}

/**
  Get base address of FDT.

  @retval Base address of FDT on success, otherwise NULL on failure.

**/
CONST
VOID *
EFIAPI
AcpiWorkerGetFdtBase (
  VOID
  )
{
  return mAcpiWorkerGlobal.Fdt;
}

/**
  Construct a AML name with a base string and a hexadecimal suffix value.

  The constructed AML name has the format "[Base][Suffix]\0" (5 bytes long),
  in which "[Base]" part can be 1 to 4 bytes long with any legal character in
  AML name conventions, and "[Suffix]" part can be 0 to 3 bytes long with
  hexadecimal digit characters ('0' ~ 'F').

  For example, the constructed AML name may be "CPU0\0", "PCIB\0", "PC0A\0",
  "C_P3\0", etc.

  @param  BaseStr       The string to be the "[Base]" part.
  @param  BaseLen       Length of the "[Base]" part in bytes
  @param  SuffixVal     The value to be the "[Suffix]" part.
  @param  AmlName       A buffer to store the constructed AML name string.
                        It must be at least 5 bytes long.

  @retval EFI_SUCCESS   Succeed.
  @retval Other         Return error status.

**/
EFI_STATUS
EFIAPI
AcpiWorkerConstructAmlName(
  IN CONST  CHAR8     *BaseStr,
  IN        UINTN     BaseLen,
  IN        UINTN     SuffixVal,
  IN OUT    CHAR8     *AmlName
  )
{
  UINTN   SuffixLen;
  UINTN   ValMax;
  UINTN   Index;

  if (BaseLen < 1 || BaseLen > AML_NAME_SEG_SIZE) {
    return EFI_INVALID_PARAMETER;
  }
  SuffixLen = AML_NAME_SEG_SIZE - BaseLen;

  if (SuffixLen > 0) {
    ValMax = 1;
    ValMax <<= (SuffixLen * 4);

    if (SuffixVal >= ValMax) {
      return EFI_INVALID_PARAMETER;
    }
  }

  CopyMem (AmlName, BaseStr, BaseLen);

  for (Index = 0; Index < SuffixLen; Index++) {
    AmlName[AML_NAME_SEG_SIZE - Index - 1] =
      AsciiFromHex ((SuffixVal >> (4 * Index)) & 0xf);
  }

  AmlName[AML_NAME_SEG_SIZE] = '\0';

  return EFI_SUCCESS;
}

/**
  Register information of a CPU.

  @param  Id          CPU ID.
  @param  AslPath     Full path of the CPU device object in ACPI namespace.
  @param  IsEnabled   Whether the CPU is enabled.

  @retval Pointer to the CPU information on success, otherwise NULL on failure.

**/
ACPI_WORKER_CPU_INFO *
EFIAPI
AcpiWorkerRegisterCpuInfo (
  IN        UINTN     Id,
  IN CONST  CHAR8     *AslPath,
  IN        BOOLEAN   IsEnabled
  )
{
  ACPI_WORKER_GLOBAL      *Global;
  ACPI_WORKER_CPU_INFO    *Info;

  Global = &mAcpiWorkerGlobal;

  Info = AllocateZeroPool (sizeof (ACPI_WORKER_CPU_INFO));
  if (Info == NULL) {
    return NULL;
  }

  Info->Id = Id;
  Info->AslPath = AslPath;
  Info->IsEnabled = IsEnabled;

  InsertTailList (&Global->CpuInfoList, &Info->Link);

  DEBUG ((DEBUG_INFO, "%a: Id: %u, AslPath: %a, IsEnabled: %d\n",
          __func__, Id, AslPath, IsEnabled));

  return Info;
}

/**
  Get the list in which the CPU information is registered.

  @param    VOID

  @retval   Pointer to the list on success, otherwise NULL on failure.

**/
CONST
LIST_ENTRY *
EFIAPI
AcpiWorkerCpuInfoList (
  VOID
  )
{
  return &mAcpiWorkerGlobal.CpuInfoList;
}

/**
  Register information of an interrupt controller.

  @param  FdtIntcNodeOffset   FDT node offset of the interrupt controller.
                              It can be -1 that means there is no corresponding
                              FDT node.
  @param  AslPath             Full path of the interrupt controller device
                              object in ACPI namespace.
  @param  NumIrqs             Number of interrupts that the interrupt controller
                              supports.

  @retval Pointer to the interrupt controller information on success,
          otherwise NULL on failure.

**/
ACPI_WORKER_INTC_INFO *
EFIAPI
AcpiWorkerRegisterIntcInfo (
  IN        INTN      FdtNodeOffset,
  IN CONST  CHAR8     *AslPath,
  IN        UINTN     NumIrqs
  )
{
  ACPI_WORKER_GLOBAL      *Global;
  ACPI_WORKER_INTC_INFO   *Info;
  UINTN                   Gsi;

  Global = &mAcpiWorkerGlobal;

  Info = AllocateZeroPool (sizeof (ACPI_WORKER_INTC_INFO));
  if (Info == NULL) {
    return NULL;
  }

  Gsi = Global->NextAvailGsi;
  Global->NextAvailGsi += NumIrqs;

  Info->FdtNodeOffset = FdtNodeOffset;
  Info->AslPath = AslPath;
  Info->GsiBase = Gsi;
  Info->NumIrqs = NumIrqs;

  InsertTailList (&Global->IntcInfoList, &Info->Link);

  DEBUG ((DEBUG_INFO,
          "%a: FdtNodeOffset: %d, AslPath: %a, GsiBase: %u, NumIrqs: %u\n",
          __func__,
          FdtNodeOffset,
          AslPath,
          Gsi,
          NumIrqs));

  return Info;
}

/**
  Get the list in which the interrupt controller information is registered.

  @param    VOID

  @retval   Pointer to the list on success, otherwise NULL on failure.

**/
CONST
LIST_ENTRY *
EFIAPI
AcpiWorkerIntcInfoList (
  VOID
  )
{
  return &mAcpiWorkerGlobal.IntcInfoList;
}

/**
  Find the information of a matching interrupt controller by its FDT node offset.

  @param  FdtNodeOffset     FDT node offset of the interrupt controller.

  @retval Pointer to the interrupt controller information on success,
          otherwise NULL on failure.

**/
ACPI_WORKER_INTC_INFO *
EFIAPI
AcpiWorkerFindIntcInfoByFdtNodeOffset (
  IN  INTN    FdtNodeOffset
  )
{
  LIST_ENTRY              *Entry;
  ACPI_WORKER_INTC_INFO   *Info;

  BASE_LIST_FOR_EACH (Entry, &mAcpiWorkerGlobal.IntcInfoList) {
    Info = LIST_ENTRY_TO_ACPI_WORKER_INTC_INFO (Entry);

    if (Info->FdtNodeOffset == FdtNodeOffset) {
      return Info;
    }
  }

  return NULL;
}

/**
  Find the matching ASL path of a FDT path from PCD.

  @param  FdtPath       A full FDT path.

  @retval The matching ASL path on success, otherwise NULL on failure.

**/
CONST
CHAR8 *
EFIAPI
AcpiWorkerPcdFindAslPathByFdtPath (
  IN CONST  CHAR8   *FdtPath
  )
{
  ACPI_WORKER_PCD_FDT_ASL_PATH_MAPPINGS   *Mappings;
  UINTN                                   Index;

  if (FdtPath == NULL) {
    return NULL;
  }

  Mappings = mAcpiWorkerGlobal.PcdFdtAslPathMappings;

  for (Index = 0; Index < Mappings->Num; Index++) {
    if (0 == AsciiStrCmp (Mappings->Data[Index].FdtPath, FdtPath)) {
      DEBUG ((DEBUG_INFO,
              "%a: Matching path found: FDT: %a, AML: %a\n",
              __func__,
              Mappings->Data[Index].FdtPath,
              Mappings->Data[Index].AslPath));
      return Mappings->Data[Index].AslPath;
    }
  }

  return NULL;
}

/**
  Find the matching FDT path of a ASL path from PCD.

  @param  AslPath       A full ASL path.

  @retval The matching FDT path on success, otherwise NULL on failure.

**/
CONST
CHAR8 *
EFIAPI
AcpiWorkerPcdFindFdtPathByAslPath (
  IN CONST  CHAR8   *AslPath
  )
{
  ACPI_WORKER_PCD_FDT_ASL_PATH_MAPPINGS   *Mappings;
  UINTN                                   Index;

  if (AslPath == NULL) {
    return NULL;
  }

  Mappings = mAcpiWorkerGlobal.PcdFdtAslPathMappings;

  for (Index = 0; Index < Mappings->Num; Index++) {
    if (0 == AsciiStrCmp (Mappings->Data[Index].AslPath, AslPath)) {
      DEBUG ((DEBUG_INFO,
              "%a: Matching path found: FDT: %a, AML: %a\n",
              __func__,
              Mappings->Data[Index].FdtPath,
              Mappings->Data[Index].AslPath));
      return Mappings->Data[Index].FdtPath;
    }
  }

  return NULL;
}

/**
  Check whether an AML table matches a cache entry.

  @param  Table       ACPI Header to compare.
  @param  CacheEntry  Cache entry whose identity is compared.

  @retval TRUE   The table identities match.
  @retval FALSE  The table identities do not match.

**/
STATIC
BOOLEAN
AcpiWorkerAmlTableMatches (
  IN CONST  EFI_ACPI_DESCRIPTION_HEADER  *Table,
  IN CONST  ACPI_WORKER_AML_CACHE_ENTRY  *CacheEntry
  )
{
  return (BOOLEAN) (
           (Table->Signature == CacheEntry->Signature) &&
           (CompareMem (Table->OemId, CacheEntry->OemId, sizeof (CacheEntry->OemId)) == 0) &&
           (Table->OemTableId == CacheEntry->OemTableId)
           );
}

/**
  Find the cache entry for an AML table.

  @param  Table  ACPI Header identifying the AML table.

  @retval A pointer to the matching cache entry, or NULL when not cached.

**/
STATIC
ACPI_WORKER_AML_CACHE_ENTRY *
AcpiWorkerAmlFindCacheEntry (
  IN CONST  EFI_ACPI_DESCRIPTION_HEADER  *Table
  )
{
  LIST_ENTRY                    *Entry;
  ACPI_WORKER_AML_CACHE_ENTRY   *CacheEntry;

  BASE_LIST_FOR_EACH (Entry, &mAcpiWorkerAmlCacheList) {
    CacheEntry = BASE_CR (Entry, ACPI_WORKER_AML_CACHE_ENTRY, Link);
    if (AcpiWorkerAmlTableMatches (Table, CacheEntry)) {
      return CacheEntry;
    }
  }

  return NULL;
}

/**
  Find the cache entry for a RootNode.

  @param  RootNode  RootNode identifying the cache entry.

  @retval A pointer to the matching cache entry, or NULL when not cached.

**/
STATIC
ACPI_WORKER_AML_CACHE_ENTRY *
AcpiWorkerAmlFindCacheEntryByRootNode (
  IN CONST  VOID  *RootNode
  )
{
  LIST_ENTRY                    *Entry;
  ACPI_WORKER_AML_CACHE_ENTRY   *CacheEntry;

  BASE_LIST_FOR_EACH (Entry, &mAcpiWorkerAmlCacheList) {
    CacheEntry = BASE_CR (Entry, ACPI_WORKER_AML_CACHE_ENTRY, Link);
    if (CacheEntry->RootNode == (AML_ROOT_NODE_HANDLE) RootNode) {
      return CacheEntry;
    }
  }

  return NULL;
}

/**
  Check whether a table identity may be used for an AML cache entry.

  @param  Table  ACPI Header identifying the AML table.

  @retval TRUE   The table is a DSDT or SSDT with a complete Header.
  @retval FALSE  The table cannot be used as a cache key.

**/
STATIC
BOOLEAN
AcpiWorkerAmlTableIsValid (
  IN CONST  EFI_ACPI_DESCRIPTION_HEADER  *Table
  )
{
  return (BOOLEAN) (
           (Table->Length >= sizeof (EFI_ACPI_DESCRIPTION_HEADER)) &&
           ((Table->Signature == EFI_ACPI_6_6_DIFFERENTIATED_SYSTEM_DESCRIPTION_TABLE_SIGNATURE) ||
            (Table->Signature == EFI_ACPI_6_6_SECONDARY_SYSTEM_DESCRIPTION_TABLE_SIGNATURE))
           );
}

/**
  Get the cached RootNode for an AML table.

  Parse the table and cache the RootNode when the table is used for the first
  time. A cached RootNode remains valid until all acquired references are
  released.

  @param  Table     ACPI Header identifying the AML table.
  @param  RootNode  Receives the cached RootNode on success.

  @retval EFI_SUCCESS           The RootNode was found or parsed successfully.
  @retval EFI_INVALID_PARAMETER A parameter is invalid or the table is not a
                                DSDT/SSDT.
  @retval EFI_OUT_OF_RESOURCES  Required memory could not be allocated.
  @retval Other                 The AML table could not be parsed.

**/
EFI_STATUS
EFIAPI
AcpiWorkerAmlGetRootNode (
  IN  EFI_ACPI_DESCRIPTION_HEADER  *Table,
  OUT VOID                         **RootNode
  )
{
  ACPI_WORKER_AML_CACHE_ENTRY   *CacheEntry;
  AML_ROOT_NODE_HANDLE          LocalRoot;
  EFI_STATUS                    Status;

  if ((Table == NULL) || (RootNode == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  *RootNode = NULL;

  if (!AcpiWorkerAmlTableIsValid (Table)) {
    return EFI_INVALID_PARAMETER;
  }

  CacheEntry = AcpiWorkerAmlFindCacheEntry (Table);
  if (CacheEntry != NULL) {
    if (CacheEntry->RefCount == MAX_UINTN) {
      return EFI_OUT_OF_RESOURCES;
    }

    CacheEntry->RefCount++;
    *RootNode = CacheEntry->RootNode;
    return EFI_SUCCESS;
  }

  CacheEntry = AllocateZeroPool (sizeof (*CacheEntry));
  if (CacheEntry == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  LocalRoot = NULL;
  Status = AmlParseDefinitionBlock (Table, &LocalRoot);
  if (EFI_ERROR (Status)) {
    FreePool (CacheEntry);
    return Status;
  }

  if (LocalRoot == NULL) {
    FreePool (CacheEntry);
    return EFI_DEVICE_ERROR;
  }

  CacheEntry->Signature = Table->Signature;
  CopyMem (CacheEntry->OemId, Table->OemId, sizeof (CacheEntry->OemId));
  CacheEntry->OemTableId = Table->OemTableId;
  CacheEntry->RootNode = LocalRoot;
  CacheEntry->RefCount = 1;
  InsertTailList (&mAcpiWorkerAmlCacheList, &CacheEntry->Link);
  *RootNode = LocalRoot;

  return EFI_SUCCESS;
}

/**
  Release a cached RootNode.

  Release one reference to the RootNode. The RootNode and its cache entry are
  deleted when the last reference is released. RootNode is set to NULL when the
  function returns, including when it is NULL on entry.

  @param  RootNode  Pointer to the RootNode to release.

**/
VOID
EFIAPI
AcpiWorkerAmlReleaseRootNode (
  IN OUT VOID  **RootNode
  )
{
  ACPI_WORKER_AML_CACHE_ENTRY   *CacheEntry;

  if ((RootNode == NULL) || (*RootNode == NULL)) {
    return;
  }

  CacheEntry = AcpiWorkerAmlFindCacheEntryByRootNode (*RootNode);
  if ((CacheEntry == NULL) || (CacheEntry->RefCount == 0)) {
    *RootNode = NULL;
    return;
  }

  CacheEntry->RefCount--;
  if (CacheEntry->RefCount == 0) {
    AmlDeleteTree (CacheEntry->RootNode);
    RemoveEntryList (&CacheEntry->Link);
    FreePool (CacheEntry);
  }

  *RootNode = NULL;
}

/**
  Get AML nodes of the template objects in an ACPI AML tree.

  @param  RootNode            (AML_ROOT_NODE_HANDLE) Root node of the tree.
  @param  TplNamespacePath    Full ASL path of the namespace that the template
                              objects are located in.
  @param  PcdTplObjs          Name of the template objects to get, specified by
                              PCD.
  @param  TplObjNodes         (AML_OBJECT_NODE_HANDLE **) Pointer to an array
                              that stores the template object nodes got. This
                              array should be released via FreePool() when it
                              is no longed used.
  @param  NumTplObjNodes      Number of the template object nodes got.

  @retval EFI_SUCCESS         Succeed.
  @retval Other               Return error status.

**/
EFI_STATUS
EFIAPI
AcpiWorkerAmlGetTemplateObjectNodes (
  IN        VOID                                *RootNode,
  IN CONST  CHAR8                               *TplNamespacePath,
  IN CONST  ACPI_WORKER_PCD_TEMPLATE_OBJECTS    *PcdTplObjs,
  OUT       VOID                                *TplObjNodes,
  OUT       UINTN                               *NumTplObjNodes
  )
{
  EFI_STATUS                  Status;
  UINTN                       NamespacePathLen;
  UINTN                       ObjPathSize;
  CHAR8                       *ObjPath;
  AML_OBJECT_NODE_HANDLE      *ObjNodes;
  UINTN                       NumObjNodes;
  UINTN                       Index;
  AML_OBJECT_NODE_HANDLE      ObjNode;

  if (PcdTplObjs == NULL ||
      TplNamespacePath == NULL ||
      TplObjNodes == NULL ||
      NumTplObjNodes == NULL) {
    Status = EFI_INVALID_PARAMETER;
    goto Out;
  }

  if (PcdTplObjs->Num == 0) {
    *((AML_OBJECT_NODE_HANDLE **) TplObjNodes) = NULL;
    *NumTplObjNodes = 0;
    Status = EFI_SUCCESS;
    goto Out;
  }

  NamespacePathLen = AsciiStrLen (TplNamespacePath);
  ObjPathSize = NamespacePathLen + 1 + AML_NAME_SEG_SIZE + 1;   // namespace + '.' + object + '\0'
  ObjPath = AllocateZeroPool (ObjPathSize);
  if (ObjPath == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Out;
  }
  CopyMem (ObjPath, TplNamespacePath, NamespacePathLen);
  ObjPath[NamespacePathLen] = '.';
  ObjPath[ObjPathSize - 1] = '\0';

  ObjNodes = AllocateZeroPool (sizeof (AML_OBJECT_NODE_HANDLE) * PcdTplObjs->Num);
  if (ObjNodes == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto FreeObjPath;
  }

  NumObjNodes = 0;
  for (Index = 0; Index < PcdTplObjs->Num; Index++) {
    CopyMem (ObjPath + NamespacePathLen + 1, PcdTplObjs->Data[Index].Name, AML_NAME_SEG_SIZE);

    Status = AmlFindNode ((AML_ROOT_NODE_HANDLE) RootNode, ObjPath, &ObjNode);
    if (Status != EFI_SUCCESS) {
      continue;
    }

    ObjNodes[NumObjNodes] = ObjNode;
    NumObjNodes++;
  }

  *((AML_OBJECT_NODE_HANDLE **) TplObjNodes) = ObjNodes;
  *NumTplObjNodes = NumObjNodes;

  Status = EFI_SUCCESS;

FreeObjPath:
  FreePool (ObjPath);
Out:
  return Status;
}

/**
  Add template object nodes to an ACPI AML object node.

  @param  TargetNode        (AML_ROOT_NODE_HANDLE) Target node to be added to.
  @param  TplObjNodes       (AML_ROOT_NODE_HANDLE *) An array storing the
                            template object nodes.
  @param  NumTplObjNodes    Number of the template object nodes.

  @retval EFI_SUCCESS       Succeed.
  @retval Other             Return error status.

**/
EFI_STATUS
EFIAPI
AcpiWorkerAmlAddTemplateObjectsToNode (
  IN        VOID      *TargetNode,
  IN CONST  VOID      *TplObjNodes,
  IN        UINTN     NumTplObjNodes
  )
{
  EFI_STATUS                Status;
  UINTN                     Index;
  AML_OBJECT_NODE_HANDLE    ObjNodeCloned;

  for (Index = 0; Index < NumTplObjNodes; Index++) {
    Status = AmlCloneTree (((AML_ROOT_NODE_HANDLE *) TplObjNodes)[Index], &ObjNodeCloned);
    if (Status != EFI_SUCCESS) {
      return Status;
    }

    Status = AmlAttachNode ((AML_ROOT_NODE_HANDLE) TargetNode, ObjNodeCloned);
    if (Status != EFI_SUCCESS) {
      // Release the object just cloned.
      AmlDeleteTree (ObjNodeCloned);
      return Status;
    }
  }
   return EFI_SUCCESS;
}

/**
  Remove the AML node of the template namespace in an ACPI AML tree.

  @param  RootNode            (AML_ROOT_NODE_HANDLE) Root node of the tree.
  @param  TplNamespacePath    Full ASL path of the template namespace.

  @retval EFI_SUCCESS         Succeed.
  @retval Other               Return error status.

**/
EFI_STATUS
EFIAPI
AcpiWorkerAmlRemoveTemplateNamespaceNode (
  IN        VOID      *RootNode,
  IN CONST  CHAR8     *TplNamespacePath
  )
{
  EFI_STATUS                Status;
  AML_OBJECT_NODE_HANDLE    ObjNode;

  Status = AmlFindNode ((AML_ROOT_NODE_HANDLE) RootNode, TplNamespacePath, &ObjNode);
  if (Status != EFI_SUCCESS) {
    //
    // Regardless of whether the node is found or not, or other errors,
    // return SUCCESS here.
    //
    return EFI_SUCCESS;
  }

  Status = AmlDetachNode (ObjNode);
  if (Status != EFI_SUCCESS) {
    return Status;
  }

  Status = AmlDeleteTree (ObjNode);
  if (Status != EFI_SUCCESS) {
    return Status;
  }

  return EFI_SUCCESS;
}

/**
  Constructor to do initializations.

  @param  ImageHandle   The image handle.
  @param  SystemTable   The system table.

  @retval EFI_SUCCESS   Succeed.
  @retval Other         Return error status.

**/
EFI_STATUS
EFIAPI
AcpiWorkerLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  VOID    *Fdt;

  Fdt = FdtGetBaseFromHob ();
  if (Fdt == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get FDT base from HOB\n", __func__));
    return EFI_UNSUPPORTED;
  }

  mAcpiWorkerGlobal.Fdt = Fdt;
  InitializeListHead (&mAcpiWorkerGlobal.CpuInfoList);
  mAcpiWorkerGlobal.NextAvailGsi = 0;
  InitializeListHead (&mAcpiWorkerGlobal.IntcInfoList);

  mAcpiWorkerGlobal.PcdFdtAslPathMappings =
    (ACPI_WORKER_PCD_FDT_ASL_PATH_MAPPINGS *) PcdGetPtr (PcdAcpiWorkerFdtAslPathMappings);
  if (mAcpiWorkerGlobal.PcdFdtAslPathMappings == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get PcdAcpiWorkerFdtAslPathMappings\n", __func__));
    return EFI_UNSUPPORTED;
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
AcpiWorkerLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  LIST_ENTRY                    *Entry;
  LIST_ENTRY                    *NextEntry;
  ACPI_WORKER_AML_CACHE_ENTRY   *CacheEntry;
  ACPI_WORKER_CPU_INFO          *CpuInfo;
  ACPI_WORKER_INTC_INFO         *IntcInfo;

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &mAcpiWorkerAmlCacheList) {
    CacheEntry = BASE_CR (Entry, ACPI_WORKER_AML_CACHE_ENTRY, Link);
    AmlDeleteTree (CacheEntry->RootNode);
    RemoveEntryList (Entry);
    FreePool (CacheEntry);
  }

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &mAcpiWorkerGlobal.CpuInfoList) {
    CpuInfo = LIST_ENTRY_TO_ACPI_WORKER_CPU_INFO (Entry);
    RemoveEntryList (Entry);
    FreePool (CpuInfo);
  }

  BASE_LIST_FOR_EACH_SAFE (Entry, NextEntry, &mAcpiWorkerGlobal.IntcInfoList) {
    IntcInfo = LIST_ENTRY_TO_ACPI_WORKER_INTC_INFO (Entry);
    RemoveEntryList (Entry);
    FreePool (IntcInfo);
  }

  return EFI_SUCCESS;
}
