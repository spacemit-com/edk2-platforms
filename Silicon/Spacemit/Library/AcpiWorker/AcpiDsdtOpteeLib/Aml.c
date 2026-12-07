/** @file
  AML tree helpers specific to the OP-TEE DSDT fixup.

  Locate the "mboxes" property of the OP-TEE _DSD and return its value
  Package node so that the worker can append one entry per CPU core.

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <Uefi.h>
#include <Library/AmlHelperLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>

/**
  Get the "mboxes" value Package node of the OP-TEE _DSD property.

  Given the TEE device node (which owns a _DSD Name object whose value is
  a Package of a UUID followed by a property-list Package), walk the
  property list and match the property whose name is "mboxes" (the first
  variable argument of a property Package is its name string).  Return
  the value Package node of that property (the second variable argument),
  i.e. the Package the caller appends mbox entries to.

  The property list is matched by property name instead of relying on a
  fixed position, so adding other properties to the _DSD before "mboxes"
  does not break the lookup.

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
  )
{
  EFI_STATUS              Status;
  AML_OBJECT_NODE_HANDLE  DsdNameNode;
  AML_OBJECT_NODE_HANDLE  DsdPkgNode;
  AML_OBJECT_NODE_HANDLE  PropListPkgNode;
  AML_NODE_HANDLE         PropPkgNode;
  AML_NODE_HANDLE         PropNameNode;
  CHAR8                   NameBuffer[32];
  UINT32                  NameBufferSize;
  UINTN                   PropIndex;

  if ((DeviceNode == NULL) || (MboxesPkgNode == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  *MboxesPkgNode = NULL;

  // Find the "_DSD" Name node under the device.
  Status = AmlFindNode (DeviceNode, "_DSD", &DsdNameNode);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // _DSD value is a Package (UUID + property list Package).
  Status = AmlGetNameValueNode (DsdNameNode, &DsdPkgNode);
  if (EFI_ERROR (Status)) {
    return EFI_NOT_FOUND;
  }

  // The property list is the 2nd variable argument of the _DSD Package.
  // It must be a Package object itself.
  Status = AmlGetNthPackageArgument (DsdPkgNode, 2, &PropListPkgNode);
  if (EFI_ERROR (Status)) {
    return EFI_NOT_FOUND;
  }

  // Walk the property list, matching each property by its name string.
  for (PropIndex = 1; ; PropIndex++) {
    // Each property element must itself be a Package object.  A
    // malformed element (e.g. an Integer in the property list) is
    // skipped; running out of elements ends the search.
    Status = AmlGetNthPackageArgument (PropListPkgNode, PropIndex, &PropPkgNode);
    if (Status == EFI_NOT_FOUND) {
      // Ran out of properties without finding "mboxes".
      return EFI_NOT_FOUND;
    }
    if (EFI_ERROR (Status)) {
      // Element exists but is not a Package; skip this element.
      continue;
    }

    // The 1st variable argument of a property Package is its name string.
    Status = AmlGetNthVariableArgument (
               (AML_OBJECT_NODE_HANDLE)PropPkgNode,
               1,
               &PropNameNode
               );
    if (EFI_ERROR (Status)) {
      continue;
    }

    NameBufferSize = sizeof (NameBuffer);
    Status = AmlGetStringContent (PropNameNode, NameBuffer, &NameBufferSize);
    if (EFI_ERROR (Status) || (NameBufferSize >= sizeof (NameBuffer))) {
      // Name too long to be "mboxes"; skip this property.
      continue;
    }
    NameBuffer[NameBufferSize] = '\0';

    if (AsciiStrCmp ((CONST CHAR8 *)NameBuffer, "mboxes") != 0) {
      continue;
    }

    // The 2nd variable argument of the property Package is its value.
    // It must be a Package object (the empty inline mboxes Package).
    Status = AmlGetNthPackageArgument (
               (AML_OBJECT_NODE_HANDLE)PropPkgNode,
               2,
               MboxesPkgNode
               );
    if (EFI_ERROR (Status)) {
      return EFI_NOT_FOUND;
    }

    return EFI_SUCCESS;
  }
}
