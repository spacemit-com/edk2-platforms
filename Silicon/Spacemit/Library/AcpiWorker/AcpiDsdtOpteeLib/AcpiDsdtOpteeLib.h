/** @file
  ACPI worker: Fix up OP-TEE related objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __ACPI_DSDT_OPTEE_LIB_H__
#define __ACPI_DSDT_OPTEE_LIB_H__

#include <Base.h>
#include <IndustryStandard/Acpi.h>
#include <Library/AmlHelperLib.h>

#define OPTEE_FDT_PATH_BUF_SIZE  128

/**
  Get the "mboxes" value Package node of the OP-TEE _DSD property.

  @param [in]  DeviceNode          Object node of the TEE device that owns
                                   the _DSD.
  @param [out] MboxesPkgNode       If success, contains the mboxes value
                                   Package object node.

  @retval EFI_SUCCESS             Success.
  @retval EFI_INVALID_PARAMETER   Invalid parameter.
  @retval EFI_NOT_FOUND           _DSD / property list / "mboxes" property
                                  not found or malformed.
  @retval Others                  Error occurred during the operation.
**/
EFI_STATUS
EFIAPI
AmlGetDsdMboxesPackage (
  IN  AML_OBJECT_NODE_HANDLE  DeviceNode,
  OUT AML_OBJECT_NODE_HANDLE  *MboxesPkgNode
  );

typedef struct {
  VOID        *AcpiDsdtRootNode;
  VOID        *AcpiDsdtFixup;   // A pointer to the DSDT after fixup.
  CHAR8       FdtPath[OPTEE_FDT_PATH_BUF_SIZE];
  CONST CHAR8 *AslPath;
  BOOLEAN     OpteePresent;
  UINT32      *Mboxes;      // The raw "mboxes" cells from the FDT optee node.
  UINTN       NumMboxes;    // Number of cells in Mboxes (3 cells per entry).
} ACPI_DSDT_OPTEE_WORKER_PRIVATE;

#endif /* ifndef __ACPI_DSDT_OPTEE_LIB_H__ */
