/** @file
  ACPI worker: Fix up OP-TEE related objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AmlHelperLib.h>
#include <Library/AcpiWorkerLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/AmlLib/AmlLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtHelperLib.h>
#include <Library/FdtLib.h>
#include <Library/MemoryAllocationLib.h>

#include "AcpiDsdtOpteeLib.h"

#define OPTEE_FDT_COMPATIBLE  "linaro,optee-tz"

STATIC
VOID
FdtReleaseOpteeInfos (
  IN OUT  ACPI_DSDT_OPTEE_WORKER_PRIVATE  *Private
  )
{
  if (Private == NULL) {
    return;
  }

  if (Private->Mboxes != NULL) {
    FreePool (Private->Mboxes);
    Private->Mboxes = NULL;
  }
  Private->NumMboxes = 0;

  ZeroMem (Private->FdtPath, sizeof (Private->FdtPath));
  Private->AslPath = NULL;
  Private->OpteePresent = FALSE;
}

STATIC
BOOLEAN
FdtNodeIsSbiMpxyMbox (
  IN CONST  VOID  *Fdt,
  IN        INT32 Node
  )
{
  CONST CHAR8  *Compatible;
  INT32        Len;

  Compatible = (CONST CHAR8 *) FdtGetProp (Fdt, Node, "compatible", &Len);
  if (Compatible == NULL || Len <= 0) {
    return FALSE;
  }

  // FdtStringListContains walks the NUL-separated string list with
  // per-string bounds checking against Len.
  return (1 == FdtStringListContains (Compatible, Len, "riscv,sbi-mpxy-mbox"));
}

STATIC
EFI_STATUS
FdtGetOpteeMboxes (
  IN CONST  VOID                          *Fdt,
  IN        INTN                          OpteeNode,
  IN OUT    ACPI_DSDT_OPTEE_WORKER_PRIVATE *Private
  )
{
  CONST UINT32  *Prop;
  INT32         Len;
  UINTN         NumCells;
  UINTN         Index;

  if (Fdt == NULL || Private == NULL || OpteeNode < 0) {
    return EFI_INVALID_PARAMETER;
  }

  Prop = (CONST UINT32 *) FdtGetProp (Fdt, OpteeNode, "mboxes", &Len);
  if (Prop == NULL || Len <= 0 || (Len % (INT32) sizeof (UINT32)) != 0) {
    DEBUG ((DEBUG_ERROR, "%a: missing or malformed mboxes property\n", __func__));
    return EFI_NOT_FOUND;
  }

  NumCells = (UINTN) Len / sizeof (UINT32);
  if (NumCells == 0 || (NumCells % 3) != 0) {
    DEBUG ((DEBUG_ERROR,
            "%a: unexpected mboxes cell count %u (expected multiple of 3)\n",
            __func__,
            NumCells));
    return EFI_NOT_FOUND;
  }

  Private->Mboxes = AllocateZeroPool (sizeof (UINT32) * NumCells);
  if (Private->Mboxes == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: failed to allocate OP-TEE mboxes\n", __func__));
    return EFI_OUT_OF_RESOURCES;
  }

  // Each mboxes entry is 3 cells: controller phandle, channel id, proto id.
  // Validate that every phandle references the \\_SB.MBOX controller
  // (riscv,sbi-mpxy-mbox) before accepting the property: the _DSD mboxes
  // value hardcodes \\_SB.MBOX, so any other controller would silently
  // break OP-TEE mailbox communication.
  for (Index = 0; Index < NumCells; Index += 3) {
    INT32  MboxNode;

    MboxNode = FdtNodeOffsetByPhandle (Fdt, Fdt32ToCpu (Prop[Index]));
    if ((MboxNode < 0) || !FdtNodeIsSbiMpxyMbox (Fdt, MboxNode)) {
      DEBUG ((DEBUG_ERROR,
              "%a: mboxes entry %u: phandle 0x%x does not reference the "
              "riscv,sbi-mpxy-mbox controller\n",
              __func__,
              Index / 3,
              Fdt32ToCpu (Prop[Index])));
      FreePool (Private->Mboxes);
      Private->Mboxes = NULL;
      Private->NumMboxes = 0;
      return EFI_UNSUPPORTED;
    }

    Private->Mboxes[Index]     = Fdt32ToCpu (Prop[Index]);
    Private->Mboxes[Index + 1] = Fdt32ToCpu (Prop[Index + 1]);
    Private->Mboxes[Index + 2] = Fdt32ToCpu (Prop[Index + 2]);
  }

  Private->NumMboxes = NumCells;
  DEBUG ((DEBUG_INIT,
          "%a: OP-TEE mboxes: %u cells = %u entr%s from FDT\n",
          __func__,
          NumCells,
          NumCells / 3,
          (NumCells / 3) == 1 ? "y" : "ies"));
  return EFI_SUCCESS;
}

STATIC
BOOLEAN
FdtNodeIsOptee (
  IN CONST  VOID  *Fdt,
  IN        INTN  Node
  )
{
  CONST CHAR8 *Compatible;
  INT32       Len;

  Compatible = (CONST CHAR8 *) FdtGetProp (Fdt, Node, "compatible", &Len);
  if (Compatible == NULL || Len <= 0) {
    return FALSE;
  }

  return (1 == FdtStringListContains (Compatible, Len, OPTEE_FDT_COMPATIBLE));
}

STATIC
EFI_STATUS
FindOpteeNode (
  IN CONST  VOID                          *Fdt,
  IN OUT    ACPI_DSDT_OPTEE_WORKER_PRIVATE *Private,
  OUT       INTN                          *OpteeNode  OPTIONAL
  )
{
  CONST CHAR8                             *AslPath;
  INT32                                   FdtErr;
  INTN                                    Node;

  if (Fdt == NULL || Private == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  for (Node = FdtNextNode (Fdt, 0, NULL);
       Node >= 0;
       Node = FdtNextNode (Fdt, Node, NULL)) {
    if (!FdtNodeIsEnabled (Fdt, Node) || !FdtNodeIsOptee (Fdt, Node)) {
      continue;
    }

    FdtErr = FdtGetPath ((VOID *) Fdt, Node, Private->FdtPath, OPTEE_FDT_PATH_BUF_SIZE);
    if (FdtErr < 0) {
      DEBUG ((DEBUG_ERROR, "%a: failed to get OP-TEE FDT path: %a\n", __func__, FdtStrerror (FdtErr)));
      return EFI_DEVICE_ERROR;
    }

    AslPath = AcpiWorkerPcdFindAslPathByFdtPath (Private->FdtPath);
    if (AslPath == NULL) {
      DEBUG ((DEBUG_ERROR,
              "%a: failed to find OP-TEE ASL path for FDT path %a\n",
              __func__,
              Private->FdtPath));
      return EFI_NOT_FOUND;
    }

    Private->AslPath = AslPath;
    if (OpteeNode != NULL) {
      *OpteeNode = Node;
    }
    return EFI_SUCCESS;
  }

  return EFI_NOT_FOUND;
}

STATIC
EFI_STATUS
FdtParseOpteeInfos (
  IN CONST  VOID                          *Fdt,
  IN OUT    ACPI_DSDT_OPTEE_WORKER_PRIVATE *Private
  )
{
  EFI_STATUS    Status;
  INTN          OpteeNode;

  if (Fdt == NULL || Private == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  FdtReleaseOpteeInfos (Private);

  Status = FindOpteeNode (Fdt, Private, &OpteeNode);
  if (Status != EFI_SUCCESS) {
    return Status;
  }

  Status = FdtGetOpteeMboxes (Fdt, OpteeNode, Private);
  if (Status != EFI_SUCCESS) {
    return Status;
  }

  Private->OpteePresent = TRUE;

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
GetOpteeAmlPaths (
  IN CONST  CHAR8   *AslPath,
  OUT       CHAR8   **ScopePath,
  OUT       CHAR8   **TemplatePath
  )
{
  CHAR8 *Scope;
  CHAR8 *Template;
  UINTN DeviceNameLen;
  UINTN Index;
  UINTN LastDot;
  UINTN PathLen;
  UINTN TplNamespacePathLen;
  UINTN TplPathSize;

  if (AslPath == NULL || ScopePath == NULL || TemplatePath == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *ScopePath = NULL;
  *TemplatePath = NULL;
  PathLen = AsciiStrLen (AslPath);
  LastDot = 0;

  for (Index = 0; Index < PathLen; Index++) {
    if (AslPath[Index] == '.') {
      LastDot = Index;
    }
  }

  if (LastDot == 0 || LastDot + 1 >= PathLen) {
    DEBUG ((DEBUG_ERROR, "%a: invalid OP-TEE ASL path %a\n", __func__, AslPath));
    return EFI_INVALID_PARAMETER;
  }

  DeviceNameLen = PathLen - LastDot - 1;
  if (DeviceNameLen != AML_NAME_SEG_SIZE) {
    DEBUG ((DEBUG_ERROR, "%a: invalid OP-TEE ASL device name in %a\n", __func__, AslPath));
    return EFI_INVALID_PARAMETER;
  }

  Scope = AllocateZeroPool (LastDot + 1);
  if (Scope == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }
  CopyMem (Scope, AslPath, LastDot);

  TplNamespacePathLen = AsciiStrLen (ACPI_WORKER_AML_OPTEE_TPL_NAMESPACE_PATH);
  TplPathSize = TplNamespacePathLen + 1 + DeviceNameLen + 1;
  Template = AllocateZeroPool (TplPathSize);
  if (Template == NULL) {
    FreePool (Scope);
    return EFI_OUT_OF_RESOURCES;
  }

  CopyMem (Template, ACPI_WORKER_AML_OPTEE_TPL_NAMESPACE_PATH, TplNamespacePathLen);
  Template[TplNamespacePathLen] = '.';
  CopyMem (Template + TplNamespacePathLen + 1, AslPath + LastDot + 1, DeviceNameLen);

  *ScopePath = Scope;
  *TemplatePath = Template;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
UpdateOpteeMboxes (
  IN        AML_OBJECT_NODE_HANDLE              TeeNode,
  IN CONST  ACPI_DSDT_OPTEE_WORKER_PRIVATE      *Private
  )
{
  EFI_STATUS              Status;
  AML_OBJECT_NODE_HANDLE  MboxesPkgNode;
  UINTN                   EntryCount;
  UINTN                   Index;
  UINTN                   Cell;

  if (TeeNode == NULL || Private == NULL || !Private->OpteePresent) {
    return EFI_INVALID_PARAMETER;
  }

  EntryCount = Private->NumMboxes / 3;
  if (EntryCount == 0) {
    return EFI_SUCCESS;
  }

  // Locate the "mboxes" value Package of the _DSD property under TEE0.
  Status = AmlGetDsdMboxesPackage (TeeNode, &MboxesPkgNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: failed to locate mboxes Package in _DSD: %r\n",
            __func__, Status));
    return Status;
  }

  // Append one entry per FDT mboxes entry:
  //   \\_SB.MBOX (controller reference), channel-id, msg-proto-id.
  for (Index = 0; Index < EntryCount; Index++) {
    Cell = Index * 3;

    Status = AmlAddNameStringToPackage ("\\_SB.MBOX", MboxesPkgNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: failed to add mbox controller reference %u\n", __func__, Index));
      return Status;
    }

    Status = AmlAddIntegerToPackage (Private->Mboxes[Cell + 1], MboxesPkgNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: failed to add mbox channel-id %u\n", __func__, Index));
      return Status;
    }

    Status = AmlAddIntegerToPackage (Private->Mboxes[Cell + 2], MboxesPkgNode);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: failed to add mbox msg-proto-id %u\n", __func__, Index));
      return Status;
    }
  }

  DEBUG ((DEBUG_INIT,
          "%a: filled %u OP-TEE mbox entr%s (FDT %u cells)\n",
          __func__,
          EntryCount,
          EntryCount == 1 ? "y" : "ies",
          Private->NumMboxes));
  for (Index = 0; Index < EntryCount; Index++) {
    Cell = Index * 3;
    DEBUG ((DEBUG_INIT,
            "%a:   [%u] phandle=0x%x channel=0x%x proto=0x%x\n",
            __func__,
            Index,
            Private->Mboxes[Cell],
            Private->Mboxes[Cell + 1],
            Private->Mboxes[Cell + 2]));
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
CreateOpteeDevice (
  IN        AML_ROOT_NODE_HANDLE                RootNode,
  IN CONST  ACPI_DSDT_OPTEE_WORKER_PRIVATE      *Private
  )
{
  EFI_STATUS                          Status;
  AML_OBJECT_NODE_HANDLE              ScopeNode;
  AML_OBJECT_NODE_HANDLE              OpteeTplNode;
  AML_OBJECT_NODE_HANDLE              TeeNode;
  CHAR8                               *ScopePath;
  CHAR8                               *TemplatePath;

  if (Private == NULL || Private->AslPath == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  ScopePath = NULL;
  TemplatePath = NULL;
  Status = GetOpteeAmlPaths (Private->AslPath, &ScopePath, &TemplatePath);
  if (Status != EFI_SUCCESS) {
    return Status;
  }

  Status = AmlCodeGenScope (ScopePath, RootNode, &ScopeNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: failed to create %a scope\n", __func__, ScopePath));
    goto FreeAmlPaths;
  }

  Status = AmlFindNode (RootNode, TemplatePath, &OpteeTplNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: failed to find OP-TEE template object %a\n", __func__, TemplatePath));
    goto FreeAmlPaths;
  }

  Status = AcpiWorkerAmlAddTemplateObjectsToNode (ScopeNode, &OpteeTplNode, 1);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: failed to add OP-TEE template object\n", __func__));
    goto FreeAmlPaths;
  }

  Status = AmlFindNode (RootNode, Private->AslPath, &TeeNode);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: failed to find inserted OP-TEE device %a\n", __func__, Private->AslPath));
    goto FreeAmlPaths;
  }

  Status = UpdateOpteeMboxes (TeeNode, Private);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: failed to update OP-TEE mboxes\n", __func__));
    goto FreeAmlPaths;
  }

FreeAmlPaths:
  if (TemplatePath != NULL) {
    FreePool (TemplatePath);
  }
  if (ScopePath != NULL) {
    FreePool (ScopePath);
  }

  return Status;
}

STATIC
EFI_STATUS
EFIAPI
AmlDsdtOpteeFixup (
  IN CONST  ACPI_DSDT_OPTEE_WORKER_PRIVATE *Private,
  OUT       EFI_ACPI_DESCRIPTION_HEADER    **DsdtFixup
  )
{
  EFI_STATUS              Status;
  AML_ROOT_NODE_HANDLE     RootNode;

  if (Private == NULL || DsdtFixup == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *DsdtFixup = NULL;

  RootNode = (AML_ROOT_NODE_HANDLE) Private->AcpiDsdtRootNode;
  if (RootNode == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  if (Private->OpteePresent) {
    Status = CreateOpteeDevice (RootNode, Private);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: failed to create OP-TEE AML device\n", __func__));
      goto Out;
    }
  }

  Status = AcpiWorkerAmlRemoveTemplateNamespaceNode (RootNode, ACPI_WORKER_AML_OPTEE_TPL_NAMESPACE_PATH);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: failed to remove OP-TEE AML template namespace\n", __func__));
    goto Out;
  }

  Status = AmlSerializeDefinitionBlock (RootNode, DsdtFixup);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: failed to serialize DSDT\n", __func__));
    goto Out;
  }

  DEBUG ((DEBUG_INIT,
          "%a: DSDT fixup done, table size 0x%x\n",
          __func__,
          (*DsdtFixup)->Length));

  Status = EFI_SUCCESS;

Out:
  return Status;
}

STATIC
EFI_STATUS
EFIAPI
AcpiDsdtOpteeOpFixupTables (
  IN      ACPI_WORKER     *This,
  IN OUT  LIST_ENTRY      *TableList
  )
{
  EFI_STATUS                     Status;
  ACPI_DSDT_OPTEE_WORKER_PRIVATE *Private;
  ACPI_TABLE_LIST_ENTRY          *DsdtEntry;
  EFI_ACPI_DESCRIPTION_HEADER    *DsdtFixup;
  VOID                           *RootNode;

  if (This == NULL || TableList == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_DSDT_OPTEE_WORKER_PRIVATE *) This->Private;

  DsdtEntry = AcpiFindTableFromListBySignature (
                TableList,
                EFI_ACPI_6_6_DIFFERENTIATED_SYSTEM_DESCRIPTION_TABLE_SIGNATURE
                );
  if (DsdtEntry == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: DSDT not found in the list\n", __func__));
    return EFI_NOT_FOUND;
  }

  Status = AcpiWorkerAmlGetRootNode (
             (EFI_ACPI_DESCRIPTION_HEADER *) DsdtEntry->Table,
             &RootNode
             );
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get DSDT RootNode\n", __func__));
    return Status;
  }

  Private->AcpiDsdtRootNode = RootNode;

  Status = AmlDsdtOpteeFixup (
              Private,
              &DsdtFixup
              );
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: failed to fix up DSDT\n", __func__));
    return Status;
  }

  Private->AcpiDsdtFixup = DsdtFixup;
  DsdtEntry->Table = DsdtFixup;

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
AcpiDsdtOpteeOpReleaseResources (
  IN    ACPI_WORKER     *This
  )
{
  ACPI_DSDT_OPTEE_WORKER_PRIVATE   *Private;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = (ACPI_DSDT_OPTEE_WORKER_PRIVATE *) This->Private;

  AcpiWorkerAmlReleaseRootNode (&Private->AcpiDsdtRootNode);

  if (Private->AcpiDsdtFixup != NULL) {
    FreePool (Private->AcpiDsdtFixup);
    Private->AcpiDsdtFixup = NULL;
  }

  FdtReleaseOpteeInfos (Private);

  return EFI_SUCCESS;
}

STATIC ACPI_WORKER_OPS  mAcpiDsdtOpteeWorkerOps = {
  .GenerateTables       = NULL,
  .FixupTables          = AcpiDsdtOpteeOpFixupTables,
  .ReleaseResources     = AcpiDsdtOpteeOpReleaseResources,
};

STATIC ACPI_DSDT_OPTEE_WORKER_PRIVATE  mAcpiDsdtOpteeWorkerPrivate;

STATIC ACPI_WORKER  mAcpiDsdtOpteeWorker = {
  .Name     = "AcpiDsdtOptee",
  .Ops      = &mAcpiDsdtOpteeWorkerOps,
  .Private  = &mAcpiDsdtOpteeWorkerPrivate,
};

EFI_STATUS
EFIAPI
AcpiDsdtOpteeLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;
  ACPI_DSDT_OPTEE_WORKER_PRIVATE   *Private;
  CONST VOID                       *Fdt;

  Private = mAcpiDsdtOpteeWorker.Private;
  Private->AcpiDsdtRootNode = NULL;
  Private->AcpiDsdtFixup    = NULL;
  Private->Mboxes = NULL;
  Private->NumMboxes = 0;
  ZeroMem (Private->FdtPath, sizeof (Private->FdtPath));
  Private->AslPath = NULL;
  Private->OpteePresent = FALSE;

  Status = AcpiWorkerRegisterInstance (&mAcpiDsdtOpteeWorker);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to register ACPI worker \"%a\"\n",
            __func__, mAcpiDsdtOpteeWorker.Name));
    return Status;
  }

  Fdt = AcpiWorkerGetFdtBase ();
  if (Fdt == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to get FDT base address\n", __func__));
    AcpiWorkerDeregisterInstance (mAcpiDsdtOpteeWorker.Name);
    return EFI_UNSUPPORTED;
  }

  Status = FdtParseOpteeInfos (Fdt, Private);
  if (Status == EFI_NOT_FOUND) {
    DEBUG ((DEBUG_INFO, "%a: OP-TEE node not found in DTB\n", __func__));
    return EFI_SUCCESS;
  }
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to parse OP-TEE info from DTB\n", __func__));
    AcpiWorkerDeregisterInstance (mAcpiDsdtOpteeWorker.Name);
    return Status;
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
AcpiDsdtOpteeLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;

  Status = AcpiWorkerDeregisterInstance (mAcpiDsdtOpteeWorker.Name);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to deregister ACPI worker \"%a\"\n",
            __func__, mAcpiDsdtOpteeWorker.Name));
  }

  return EFI_SUCCESS;
}
