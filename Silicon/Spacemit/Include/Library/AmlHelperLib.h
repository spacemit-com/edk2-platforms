/** @file
  Public interfaces of the AML helper library.

  These helpers extend the public AmlLib API with operations on bare
  Package object nodes: the AmlLib public functions AmlAddNameStringToNamedPackage ()
  and AmlAddIntegerToNamedPackage () only accept "Name ()" named nodes,
  whereas building an inline property value (e.g. the "mboxes" Package of
  a _DSD) requires appending elements to a bare Package node.

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __AML_HELPER_LIB_H__
#define __AML_HELPER_LIB_H__

#include <Library/AmlLib/AmlLib.h>

/**
  Add a NameString to a bare Package object node.

  AmlCodeGenPackage (&PackageNode);
  AmlAddNameStringToPackage ("\\_SB.MBOX", PackageNode);

  equivalent of the following ASL code:
  Package () { \_SB.MBOX }

  The reference is added at the tail of the variable argument list of the
  input Package node. Unlike AmlAddNameStringToNamedPackage (), which
  requires the input node to be a "Name ()" named node, this function
  operates on a bare Package object node, allowing a package to be built
  up incrementally before being used as a property value.

  @param [in]  NameString    NameString to add to the Package node.
  @param [in]  PackageNode   Package object node to add the NameString to.

  @retval EFI_SUCCESS             Success.
  @retval EFI_INVALID_PARAMETER   Invalid parameter.
  @retval EFI_OUT_OF_RESOURCES    Failed to allocate memory.
  @retval Others                  Error occurred during the operation.
**/
EFI_STATUS
EFIAPI
AmlAddNameStringToPackage (
  IN  CONST CHAR8              *NameString,
  IN        AML_OBJECT_NODE_HANDLE  PackageNode
  );

/**
  Add an integer value to a bare Package object node.

  AmlCodeGenPackage (&PackageNode);
  AmlAddIntegerToPackage (0x02, PackageNode);

  equivalent of the following ASL code:
  Package () { 0x02 }

  The integer is added at the tail of the variable argument list of the
  input Package node. Unlike AmlAddIntegerToNamedPackage (), which requires
  the input node to be a "Name ()" named node, this function operates on a
  bare Package object node.

  @param [in]  Integer       Integer value to add to the Package node.
  @param [in]  PackageNode   Package object node to add the integer to.

  @retval EFI_SUCCESS             Success.
  @retval EFI_INVALID_PARAMETER   Invalid parameter.
  @retval EFI_OUT_OF_RESOURCES    Failed to allocate memory.
  @retval Others                  Error occurred during the operation.
**/
EFI_STATUS
EFIAPI
AmlAddIntegerToPackage (
  IN        UINT64                  Integer,
  IN        AML_OBJECT_NODE_HANDLE  PackageNode
  );

/**
  Get the Nth variable argument of an object node.

  @param [in]  Node        Object node to get the variable argument from.
  @param [in]  Nth         Index of the variable argument to get (1-based).
  @param [out] OutNode     If success, contains the Nth variable argument
                           node, NULL on failure.

  @retval EFI_SUCCESS             Success.
  @retval EFI_INVALID_PARAMETER   Invalid parameter.
  @retval EFI_NOT_FOUND           The node does not have the Nth variable
                                  argument.
**/
EFI_STATUS
EFIAPI
AmlGetNthVariableArgument (
  IN  AML_OBJECT_NODE_HANDLE  Node,
  IN  UINTN                   Nth,
  OUT AML_NODE_HANDLE         *OutNode
  );

/**
  Get the Nth variable argument of a Package object node, verified to be
  a Package object.

  Like AmlGetNthVariableArgument, but additionally checks that the Nth
  variable argument is an object node with the Package opcode.  This
  avoids the caller having to inspect node types itself.

  @param [in]  PackageNode   Package object node to get the argument from.
  @param [in]  Nth           Index of the variable argument to get (1-based).
  @param [out] OutNode       If success, contains the Nth variable argument
                             node (a Package object node), NULL on failure.

  @retval EFI_SUCCESS             Success.
  @retval EFI_INVALID_PARAMETER   Invalid parameter, or the Nth variable
                                  argument exists but is not a Package
                                  object.
  @retval EFI_NOT_FOUND           The node does not have the Nth variable
                                  argument (the list ended earlier).
**/
EFI_STATUS
EFIAPI
AmlGetNthPackageArgument (
  IN  AML_OBJECT_NODE_HANDLE   PackageNode,
  IN  UINTN                    Nth,
  OUT AML_OBJECT_NODE_HANDLE   *OutNode
  );

/**
  Get the value object of a Name () node.

  A "Name (XXX, Value)" statement compiles to a Name object node whose
  fixed arguments are the name string (TERM0) and the value object
  (TERM1).  This helper returns the value object, e.g. for
  "Name (_DSD, Package () { ... })" it returns the _DSD value Package.

  @param [in]  NameNode    Name object node.
  @param [out] ValueNode   If success, contains the value object node.

  @retval EFI_SUCCESS             Success.
  @retval EFI_INVALID_PARAMETER   Invalid parameter.
  @retval EFI_NOT_FOUND           The node has no value object.
**/
EFI_STATUS
EFIAPI
AmlGetNameValueNode (
  IN  AML_OBJECT_NODE_HANDLE  NameNode,
  OUT AML_OBJECT_NODE_HANDLE  *ValueNode
  );

/**
  Get the string content of a node.

  A string can be represented in the AML tree in two ways:
   - a NameString is directly a String data node;
   - a quoted ASL string literal compiles to a StringPrefix (0x0D)
     object node whose characters are held in a String data node in its
     first fixed argument.

  This helper returns the characters in both cases.  Only data nodes of
  String or NameString subtype are accepted; other data (UINT, RAW, ...)
  or non-data nodes yield EFI_NOT_FOUND.

  The Buffer/BufferSize pair supports the query-then-copy pattern:
   - if Buffer is NULL or too small, the content is not copied and
     *BufferSize is set to the required size (including the trailing
     NUL) with EFI_SUCCESS returned;
   - otherwise the content (including the trailing NUL) is copied into
     Buffer and *BufferSize is set to the content size.

  @param [in]      Node          Node to get the string content from.
  @param [out]     Buffer        Buffer to copy the string into (optional).
  @param [in,out]  BufferSize    On input the size of Buffer, on output
                                 the size of the string content
                                 (including the trailing NUL).

  @retval EFI_SUCCESS             Success.
  @retval EFI_INVALID_PARAMETER   Invalid parameter.
  @retval EFI_NOT_FOUND           The node has no string content.
**/
EFI_STATUS
EFIAPI
AmlGetStringContent (
  IN  AML_NODE_HANDLE  Node,
  OUT CHAR8            *Buffer       OPTIONAL,
  IN  OUT UINT32       *BufferSize
  );

#endif /* __AML_HELPER_LIB_H__ */
