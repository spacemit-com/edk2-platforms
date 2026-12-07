/** @file
  ACPI worker library

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __ACPI_WORKER_LIB_H__
#define __ACPI_WORKER_LIB_H__

#include <Base.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AcpiWorkerPcdConfig.h>

///
/// AML conventions in AcpiWorkerLib
///

// Processor Container Device name
#define ACPI_WORKER_AML_PROCESSOR_CONTAINER_DEV_NAME_BASE     "CL"  // "CLxx", "xx" can be "00" ~ "FF"
// Processor Device name
#define ACPI_WORKER_AML_PROCESSOR_DEV_NAME_BASE               "CP"  // "CPxx", "xx" can be "00" ~ "FF"
// Interrupt controller Device name
#define ACPI_WORKER_AML_INTC_DEV_NAME_BASE                    "IC"  // "ICxx", "xx" can be "00" ~ "FF"
// IOMMU Device name
#define ACPI_WORKER_AML_IOMMU_DEV_NAME_BASE                   "IO"  // "IOxx", "xx" can be "00" ~ "FF"
// PCI Interrupt Link Device name
#define ACPI_WORKER_AML_PCI_IRQ_LINK_DEV_NAME_BASE            "LN"  // "LNxx", "xx" can be "00" ~ "FF"
// PCI Host Bridge Device name
#define ACPI_WORKER_AML_PCI_HOST_BRIDGE_DEV_NAME_BASE         "PC"  // "PCxx", "xx" can be "00" ~ "FF"

//
// Helper macro to construct _UID of a Processor Container Device
//
// - Bits[31:24]: Hierarchy level. Starting from 1, top-down incremental.
// - Bits[23:0] : Device index in this hierarchy level.
//
#define ACPI_WORKER_AML_PROCESSOR_CONTAINER_UID(HierarchyLevel, Index)  \
  ((((HierarchyLevel) & 0xff) << 24) | ((Index) & 0xffffff))

///
/// Path of the namespaces that the template objects are located in.
///
/// There is corresponding PcdAcpiWorkerTemplateObjectsXXX for each of these namespaces,
/// e.g. PcdAcpiWorkerTemplateObjectsCpu and PcdAcpiWorkerTemplateObjectsPci, which
/// specifies which objects in the template namespace will be cloned and attached to
/// the related Device objects.
///
// Path of CPU template namespace.
#define ACPI_WORKER_AML_CPU_TPL_NAMESPACE_PATH          "\\TPL.CPU"
// Path of PCI template namespace.
#define ACPI_WORKER_AML_PCI_TPL_NAMESPACE_PATH          "\\TPL.PCI"
// Path of OP-TEE template namespace.
#define ACPI_WORKER_AML_OPTEE_TPL_NAMESPACE_PATH        "\\TPL.TEE"

//
// Entry structure in a list to store the ACPI tables.
//
typedef struct {
  LIST_ENTRY    Link;

  VOID          *Table;
} ACPI_TABLE_LIST_ENTRY;

//
// Helper macro to get the ACPI_TABLE_LIST_ENTRY instance from its LIST_ENTRY member.
//
#define LIST_ENTRY_TO_ACPI_TABLE_LIST_ENTRY(Entry)  \
  BASE_CR (Entry, ACPI_TABLE_LIST_ENTRY, Link)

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
  );

typedef struct _ACPI_WORKER ACPI_WORKER;

//
// Helper macro to get the ACPI_WORKER instance from its LIST_ENTRY member.
//
#define LIST_ENTRY_TO_ACPI_WORKER(Entry)   \
  BASE_CR (Entry, ACPI_WORKER, Link)

/**
  Generate ACPI tables.

  @param  This        Pointer to this ACPI worker instance.
  @param  Tables      An array storing the pointers to the ACPI tables generated.
  @param  NumTables   Number of tables generated.

  @retval EFI_SUCCESS     Succeed.
  @retval Other           Return error status.

**/
typedef
EFI_STATUS
(EFIAPI *ACPI_WORKER_OP_GENERATE_TABLES) (
  IN    ACPI_WORKER     *This,
  OUT   VOID            ***Tables,
  OUT   UINTN           *NumTables
  );

/**
  Fix up ACPI tables.

  @param  This        Pointer to this ACPI worker instance.
  @param  TableList   A list of ACPI_TABLE_LIST_ENTRY, storing pointers to ACPI
                      tables. It may include some tables that this ACPI worker
                      doesn't need, so this ACPI worker should be responsible
                      for selecting the needed tables from it.

  @retval EFI_SUCCESS     Succeed.
  @retval Other           Return error status.

**/
typedef
EFI_STATUS
(EFIAPI *ACPI_WORKER_OP_FIXUP_TABLES) (
  IN      ACPI_WORKER     *This,
  IN OUT  LIST_ENTRY      *TableList
  );

/**
  Release resources no longer needed after ACPI tables intalled.

  This function will be called after ACPI tables are installed. It can be used
  to release the resources that this ACPI worker allocated in processing (
  generating, fixing up, etc.) ACPI tables.

  @param  This            Pointer to this ACPI worker instance.

  @retval EFI_SUCCESS     Succeed.
  @retval Other           Return error status.

**/
typedef
EFI_STATUS
(EFIAPI *ACPI_WORKER_OP_RELEASE_RESOURCES) (
  IN    ACPI_WORKER     *This
  );

//
// ACPI worker operations
//
typedef struct {
  ACPI_WORKER_OP_GENERATE_TABLES        GenerateTables;
  ACPI_WORKER_OP_FIXUP_TABLES           FixupTables;
  ACPI_WORKER_OP_RELEASE_RESOURCES      ReleaseResources;
} ACPI_WORKER_OPS;

//
// ACPI worker
//
struct _ACPI_WORKER {
  LIST_ENTRY          Link;

  CONST CHAR8         *Name;
  ACPI_WORKER_OPS     *Ops;

  VOID                *Private;
};

/**
  Register an ACPI worker instance.

  @param  Worker        Pointer to the ACPI worker to be registered.

  @retval EFI_SUCCESS   Succeed.
  @retval Other         Return error status.

**/
EFI_STATUS
EFIAPI
AcpiWorkerRegisterInstance (
  IN  ACPI_WORKER   *Worker
  );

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
  );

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
  );

/**
  Get base address of FDT.

  @retval Base address of FDT on success, otherwise NULL on failure.

**/
CONST
VOID *
EFIAPI
AcpiWorkerGetFdtBase (
  VOID
  );

/**
  Construct a AML name with a base string and a hexadecimal suffix value.

  The constructed AML name has the format "[Base][Suffix]\0" (5 bytes long),
  in which "[Base]" part can be 1 to 4 bytes long with any legal character in
  AML name conventions, and "[Suffix]" part can be 0 to 3 bytes long with
  hexadecimal digit characters ('0' ~ 'F').

  For example, the constructed AML name may be "CPU0\0", "PCIB\0", "PC0A\0",
  "C_P3\0" etc.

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
  );

//
// CPU information managed by ACPI worker.
//
typedef struct {
  LIST_ENTRY      Link;

  UINTN           Id;
  CONST CHAR8     *AslPath;
  BOOLEAN         IsEnabled;
} ACPI_WORKER_CPU_INFO;

#define LIST_ENTRY_TO_ACPI_WORKER_CPU_INFO(Entry)   \
  BASE_CR (Entry, ACPI_WORKER_CPU_INFO, Link)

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
  );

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
  );

//
// Interrupt controller information managed by ACPI worker.
//
typedef struct {
  LIST_ENTRY      Link;

  INTN            FdtNodeOffset;

  CONST CHAR8     *AslPath;
  UINTN           GsiBase;

  UINTN           NumIrqs;
} ACPI_WORKER_INTC_INFO;

#define LIST_ENTRY_TO_ACPI_WORKER_INTC_INFO(Entry)  \
  BASE_CR (Entry, ACPI_WORKER_INTC_INFO, Link)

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
  );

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
  );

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
  );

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
  );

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
  );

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
  );

/**
  Release a cached RootNode.

  Release one reference to the RootNode. The RootNode and its cache entry are
  deleted when the last reference is released. No cache state is changed when
  the RootNode is not cached or has no remaining references. RootNode is set to
  NULL when the function returns, including when it is NULL on entry.

  @param  RootNode  Pointer to the RootNode to release.

**/
VOID
EFIAPI
AcpiWorkerAmlReleaseRootNode (
  IN OUT VOID  **RootNode
  );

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
  );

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
  );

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
  );

#endif /* ifndef __ACPI_WORKER_LIB_H__ */
