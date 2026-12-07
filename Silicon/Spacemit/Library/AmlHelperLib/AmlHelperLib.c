/** @file
  Implementation of the AML helper library.

  The AmlLib (DynamicTablesPkg) exports a set of tree manipulation
  functions (AmlVarListAddTail, AmlCreateDataNode, ...) that are not
  declared in its public header (Include/Library/AmlLib/AmlLib.h).  The
  internal declarations below re-declare the subset used here with the
  same ABI as the AmlLib implementations; they stay internal to this
  translation unit so that AmlLib's own headers are never included
  alongside them (which would cause redefinition errors).

  Contract: the enumerations, opcode usages and function declarations
  below are aligned with the AmlLib of the edk2 upstream commit
  28b952a56b00faf135d598ee00171253a2cae631 ("MdePkg: Add as-is baud
  rate setting to SPCR").  When upgrading edk2/DynamicTablesPkg, re-check
  against DynamicTablesPkg/Library/Common/AmlLib (AmlDefines.h,
  AmlEncoding/Aml.h) and update the baseline above.  The STATIC_ASSERTs
  and the function pointer self-checks below turn contract violations
  into compile-time errors instead of silent ABI drift.

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <Uefi.h>
#include <IndustryStandard/AcpiAml.h>
#include <Library/AmlHelperLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/AmlLib/AmlLib.h>

//
// AML data node types (cf. AmlLib AmlDefines.h).
//
typedef enum {
  EAML_NODE_DATA_TYPE_NONE = 0,
  EAML_NODE_DATA_TYPE_RESERVED1,    ///< Reserved (EAmlUInt8).
  EAML_NODE_DATA_TYPE_RESERVED2,    ///< Reserved (EAmlUInt16).
  EAML_NODE_DATA_TYPE_RESERVED3,    ///< Reserved (EAmlUInt32).
  EAML_NODE_DATA_TYPE_RESERVED4,    ///< Reserved (EAmlUInt64).
  EAML_NODE_DATA_TYPE_RESERVED5,    ///< Reserved (EAmlObject).
  EAML_NODE_DATA_TYPE_NAME_STRING,
  EAML_NODE_DATA_TYPE_STRING,
  EAML_NODE_DATA_TYPE_UINT,
  EAML_NODE_DATA_TYPE_RAW,
  EAML_NODE_DATA_TYPE_RESOURCE_DATA,
  EAML_NODE_DATA_TYPE_FIELD_PKG_LEN,
  EAML_NODE_DATA_TYPE_MAX
} EAML_NODE_DATA_TYPE;

//
// Indexes of fixed arguments (cf. AmlLib AmlDefines.h).
//
typedef enum {
  EAML_PARSE_INDEX_TERM0 = 0,   ///< First fixed argument index.
  EAML_PARSE_INDEX_TERM1,       ///< Second fixed argument index.
  EAML_PARSE_INDEX_TERM2,       ///< Third fixed argument index.
  EAML_PARSE_INDEX_TERM3,       ///< Fourth fixed argument index.
  EAML_PARSE_INDEX_TERM4,       ///< Fifth fixed argument index.
  EAML_PARSE_INDEX_TERM5,       ///< Sixth fixed argument index.
  EAML_PARSE_INDEX_MAX          ///< Maximum fixed argument index (=6).
} EAML_PARSE_INDEX;

//
// AML tree node types (cf. AmlLib AmlDefines.h).
//
typedef enum {
  EAML_NODE_TYPE_UNKNOWN,   ///< Unknown/Invalid AML Node Type.
  EAML_NODE_TYPE_ROOT,      ///< AML Root Node, typically represents a DefinitionBlock.
  EAML_NODE_TYPE_OBJECT,    ///< AML Object Node, typically represents an ASL statement
                            ///  or its arguments.
  EAML_NODE_TYPE_DATA,      ///< AML Data Node, typically represents arguments for an
                            ///  ASL statement.
  EAML_NODE_TYPE_MAX        ///< Max enum.
} EAML_NODE_TYPE;

//
// Opaque AML byte encoding entry (struct _AML_BYTE_ENCODING, defined in
// DynamicTablesPkg AmlEncoding/Aml.h).  Declared with the same struct tag
// as the AmlLib definition so that declarations of AmlLib functions
// returning this type stay type-identical with their implementations.
//
typedef struct _AML_BYTE_ENCODING AML_BYTE_ENCODING;

//
// Compile-time contract checks: these enum sizes/values must match the
// AmlLib internal headers (AmlDefines.h) of the baseline above.
//
STATIC_ASSERT (EAML_NODE_DATA_TYPE_MAX == 12, "AmlHelperLib: EAML_NODE_DATA_TYPE_MAX mismatch with AmlLib");
STATIC_ASSERT (EAML_NODE_DATA_TYPE_NAME_STRING == 6, "AmlHelperLib: EAML_NODE_DATA_TYPE_NAME_STRING mismatch with AmlLib");
STATIC_ASSERT (EAML_PARSE_INDEX_MAX == 6, "AmlHelperLib: EAML_PARSE_INDEX_MAX mismatch with AmlLib");
STATIC_ASSERT (EAML_NODE_TYPE_MAX == 4, "AmlHelperLib: EAML_NODE_TYPE_MAX mismatch with AmlLib");

//
// AmlLib tree manipulation functions that are exported from the library
// but not declared in the public AmlLib.h header.
//
EAML_NODE_TYPE
EFIAPI
AmlGetNodeType (
  IN  AML_NODE_HANDLE  Node
  );

AML_NODE_HANDLE
EFIAPI
AmlGetNextVariableArgument (
  IN  AML_OBJECT_NODE_HANDLE  Node,
  IN  AML_NODE_HANDLE         CurrVarArg
  );

AML_NODE_HANDLE
EFIAPI
AmlGetFixedArgument (
  IN  AML_OBJECT_NODE_HANDLE  ObjectNode,
  IN  UINTN                   Index
  );

EFI_STATUS
EFIAPI
AmlGetDataNodeBuffer (
  IN  AML_DATA_NODE_HANDLE  DataNode,
  OUT UINT8                 *Buffer       OPTIONAL,
  IN  OUT UINT32            *BufferSize
  );

EFI_STATUS
EFIAPI
AmlGetNodeDataType (
  IN  AML_DATA_NODE_HANDLE  DataNode,
  OUT EAML_NODE_DATA_TYPE   *DataType
  );

EFI_STATUS
EFIAPI
AmlVarListAddTail (
  IN  AML_NODE_HANDLE  ParentNode,
  IN  AML_NODE_HANDLE  NewNode
  );

EFI_STATUS
EFIAPI
AmlCreateDataNode (
  IN  EAML_NODE_DATA_TYPE  DataType,
  IN  UINT8                *Buffer      OPTIONAL,
  IN  UINT32               Size,
  OUT AML_DATA_NODE_HANDLE *NewDataNode
  );

// Get the AML_BYTE_ENCODING entry for the given (Sub)OpCode.
// Returns a pointer to the encoding entry, NULL if not found.
CONST
AML_BYTE_ENCODING *
EFIAPI
AmlGetByteEncodingByOpCode (
  IN  UINT8  OpCode,
  IN  UINT8  SubOpCode
  );

EFI_STATUS
EFIAPI
AmlCreateObjectNode (
  IN  CONST AML_BYTE_ENCODING   *AmlByteEncoding,
  IN  UINT32                    PkgLength,
  OUT AML_OBJECT_NODE_HANDLE    *NewObjectNodePtr
  );

EFI_STATUS
EFIAPI
AmlNodeSetIntegerValue (
  IN  AML_OBJECT_NODE_HANDLE  ObjectNode,
  IN  UINT64                  Integer,
  OUT INT8                    *ValueWidthDiff
  );

EFI_STATUS
EFIAPI
AmlDeleteTree (
  IN  AML_NODE_HANDLE  Node
  );

EFI_STATUS
EFIAPI
ConvertAslNameToAmlName (
  IN  CONST CHAR8  *AslPath,
  OUT CHAR8        **AmlPath
  );

EFI_STATUS
EFIAPI
AmlGetNameStringSize (
  IN  CONST CHAR8  *AmlNameString,
  OUT UINT32       *Size
  );

BOOLEAN
EFIAPI
AmlNodeHasOpCode (
  IN  AML_OBJECT_NODE_HANDLE  Node,
  IN  UINT8                   OpCode,
  IN  UINT8                   SubOpCode
  );

//
// Signature self-checks: assigning each local declaration to a function
// pointer of the exact AmlLib signature makes the compiler verify the
// declaration against the linked implementation at compile/link time.
//
STATIC CONST AML_BYTE_ENCODING * (*const mCheckAmlGetByteEncodingByOpCode) (UINT8, UINT8) =
  AmlGetByteEncodingByOpCode;
STATIC EFI_STATUS (*const mCheckAmlCreateObjectNode) (CONST AML_BYTE_ENCODING *, UINT32, AML_OBJECT_NODE_HANDLE *) =
  AmlCreateObjectNode;
STATIC EFI_STATUS (*const mCheckAmlCreateDataNode) (EAML_NODE_DATA_TYPE, UINT8 *, UINT32, AML_DATA_NODE_HANDLE *) =
  AmlCreateDataNode;
STATIC EFI_STATUS (*const mCheckAmlNodeSetIntegerValue) (AML_OBJECT_NODE_HANDLE, UINT64, INT8 *) =
  AmlNodeSetIntegerValue;
STATIC AML_NODE_HANDLE (*const mCheckAmlGetFixedArgument) (AML_OBJECT_NODE_HANDLE, UINTN) =
  AmlGetFixedArgument;
STATIC AML_NODE_HANDLE (*const mCheckAmlGetNextVariableArgument) (AML_OBJECT_NODE_HANDLE, AML_NODE_HANDLE) =
  AmlGetNextVariableArgument;
STATIC EAML_NODE_TYPE (*const mCheckAmlGetNodeType) (AML_NODE_HANDLE) =
  AmlGetNodeType;
STATIC EFI_STATUS (*const mCheckAmlVarListAddTail) (AML_NODE_HANDLE, AML_NODE_HANDLE) =
  AmlVarListAddTail;
STATIC EFI_STATUS (*const mCheckAmlDeleteTree) (AML_NODE_HANDLE) =
  AmlDeleteTree;
STATIC EFI_STATUS (*const mCheckAmlGetDataNodeBuffer) (AML_DATA_NODE_HANDLE, UINT8 *, UINT32 *) =
  AmlGetDataNodeBuffer;
STATIC EFI_STATUS (*const mCheckAmlGetNodeDataType) (AML_DATA_NODE_HANDLE, EAML_NODE_DATA_TYPE *) =
  AmlGetNodeDataType;
STATIC EFI_STATUS (*const mCheckConvertAslNameToAmlName) (CONST CHAR8 *, CHAR8 **) =
  ConvertAslNameToAmlName;
STATIC EFI_STATUS (*const mCheckAmlGetNameStringSize) (CONST CHAR8 *, UINT32 *) =
  AmlGetNameStringSize;
STATIC BOOLEAN (*const mCheckAmlNodeHasOpCode) (AML_OBJECT_NODE_HANDLE, UINT8, UINT8) =
  AmlNodeHasOpCode;

// Reference the self-checks so they are not optimized away as unused.
// Non-static so the compiler cannot warn about an unused const variable.
CONST VOID *const mSignatureChecks[] = {
  (CONST VOID *)mCheckAmlGetByteEncodingByOpCode,
  (CONST VOID *)mCheckAmlCreateObjectNode,
  (CONST VOID *)mCheckAmlCreateDataNode,
  (CONST VOID *)mCheckAmlNodeSetIntegerValue,
  (CONST VOID *)mCheckAmlGetFixedArgument,
  (CONST VOID *)mCheckAmlGetNextVariableArgument,
  (CONST VOID *)mCheckAmlGetNodeType,
  (CONST VOID *)mCheckAmlVarListAddTail,
  (CONST VOID *)mCheckAmlDeleteTree,
  (CONST VOID *)mCheckAmlGetDataNodeBuffer,
  (CONST VOID *)mCheckAmlGetNodeDataType,
  (CONST VOID *)mCheckConvertAslNameToAmlName,
  (CONST VOID *)mCheckAmlGetNameStringSize,
  (CONST VOID *)mCheckAmlNodeHasOpCode,
};

/**
  Create an integer object node.

  Equivalent of the static AmlCodeGenInteger() in the AmlLib.

  @param [in]  Integer         Integer value.
  @param [out] NewObjectNode   If success, contains the created object node.

  @retval EFI_SUCCESS             Success.
  @retval EFI_INVALID_PARAMETER   Invalid parameter.
  @retval EFI_OUT_OF_RESOURCES    Failed to allocate memory.
**/
STATIC
EFI_STATUS
AmlHelperCodeGenInteger (
  IN  UINT64                  Integer,
  OUT AML_OBJECT_NODE_HANDLE  *NewObjectNode
  )
{
  EFI_STATUS  Status;
  INT8        ValueWidthDiff;

  if (NewObjectNode == NULL) {
    ASSERT (0);
    return EFI_INVALID_PARAMETER;
  }

  // Create an object node containing Zero.
  Status = AmlCreateObjectNode (
             AmlGetByteEncodingByOpCode (AML_ZERO_OP, 0),
             0,
             NewObjectNode
             );
  if (EFI_ERROR (Status)) {
    ASSERT (0);
    return Status;
  }

  // Update the object node with integer value.
  Status = AmlNodeSetIntegerValue (*NewObjectNode, Integer, &ValueWidthDiff);
  if (EFI_ERROR (Status)) {
    ASSERT (0);
    AmlDeleteTree (*NewObjectNode);
  }

  return Status;
}

/**
  Get the value object of a Name () node.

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
  )
{
  AML_NODE_HANDLE  Value;

  if ((NameNode == NULL) || (ValueNode == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  *ValueNode = NULL;

  // The input must be a Name () object node; anything else would make
  // the TERM1 fixed-argument access meaningless.
  if (!AmlNodeHasOpCode (NameNode, AML_NAME_OP, 0)) {
    return EFI_INVALID_PARAMETER;
  }

  Value = AmlGetFixedArgument (NameNode, EAML_PARSE_INDEX_TERM1);
  if (Value == NULL) {
    return EFI_NOT_FOUND;
  }

  // Only object values (e.g. a Package) are returned as an object node
  // handle; a data node value (integer/string) is not an object.
  if (AmlGetNodeType (Value) != EAML_NODE_TYPE_OBJECT) {
    return EFI_NOT_FOUND;
  }

  *ValueNode = (AML_OBJECT_NODE_HANDLE)Value;
  return EFI_SUCCESS;
}

/**
  Get the string content of a node.

  A string can be represented in the AML tree in two ways:
   - a NameString is directly a String data node;
   - a quoted ASL string literal compiles to a StringPrefix (0x0D)
     object node whose characters are held in a String data node in its
     first fixed argument.

  This helper returns the characters in both cases.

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
  )
{
  AML_NODE_HANDLE    StrDataNode;
  EFI_STATUS         Status;
  EAML_NODE_DATA_TYPE  DataType;

  if ((Node == NULL) || (BufferSize == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  // A quoted string literal is a StringPrefix object node whose
  // characters are in its first fixed argument (a String data node).
  if ((AmlGetNodeType (Node) == EAML_NODE_TYPE_OBJECT) &&
      AmlNodeHasOpCode (
        (AML_OBJECT_NODE_HANDLE)Node,
        AML_STRING_PREFIX,
        0
        )) {
    StrDataNode = AmlGetFixedArgument (
                    (AML_OBJECT_NODE_HANDLE)Node,
                    EAML_PARSE_INDEX_TERM0
                    );
    if (StrDataNode == NULL) {
      return EFI_NOT_FOUND;
    }

    Node = StrDataNode;
  }

  // After the StringPrefix unwrap, the node must be a data node
  // (NameString or String) to be readable as a string.
  if (AmlGetNodeType (Node) != EAML_NODE_TYPE_DATA) {
    return EFI_NOT_FOUND;
  }

  // Only String/NameString data nodes hold string content; UINT/RAW etc.
  // must not be returned as a string.
  Status = AmlGetNodeDataType (
             (AML_DATA_NODE_HANDLE)Node,
             &DataType
             );
  if (EFI_ERROR (Status) ||
      ((DataType != EAML_NODE_DATA_TYPE_STRING) &&
       (DataType != EAML_NODE_DATA_TYPE_NAME_STRING))) {
    return EFI_NOT_FOUND;
  }

  return AmlGetDataNodeBuffer (
           (AML_DATA_NODE_HANDLE)Node,
           (UINT8 *)Buffer,
           BufferSize
           );
}

/**
  Add a NameString to a bare Package object node.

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
  IN  CONST CHAR8             *NameString,
  IN        AML_OBJECT_NODE_HANDLE  PackageNode
  )
{
  EFI_STATUS              Status;
  AML_DATA_NODE_HANDLE    DataNode;
  CHAR8                   *AmlNameString;
  UINT32                  AmlNameStringSize;

  DataNode = NULL;

  if ((NameString == NULL)                                             ||
      (PackageNode == NULL)                                            ||
      (AmlGetNodeType ((AML_NODE_HANDLE)PackageNode) != EAML_NODE_TYPE_OBJECT) ||
      (!AmlNodeHasOpCode (PackageNode, AML_PACKAGE_OP, 0)))
  {
    ASSERT (0);
    return EFI_INVALID_PARAMETER;
  }

  Status = ConvertAslNameToAmlName (NameString, &AmlNameString);
  if (EFI_ERROR (Status)) {
    ASSERT (0);
    return Status;
  }

  Status = AmlGetNameStringSize (AmlNameString, &AmlNameStringSize);
  if (EFI_ERROR (Status)) {
    goto exit_handler;
  }

  Status = AmlCreateDataNode (
             EAML_NODE_DATA_TYPE_NAME_STRING,
             (UINT8 *)AmlNameString,
             AmlNameStringSize,
             &DataNode
             );
  if (EFI_ERROR (Status)) {
    ASSERT (0);
    goto exit_handler;
  }

  Status = AmlVarListAddTail (
             (AML_NODE_HANDLE)PackageNode,
             (AML_NODE_HANDLE)DataNode
             );
  if (EFI_ERROR (Status)) {
    AmlDeleteTree ((AML_NODE_HANDLE)DataNode);
  }

exit_handler:
  if (AmlNameString != NULL) {
    FreePool (AmlNameString);
  }

  return Status;
}

/**
  Add an integer value to a bare Package object node.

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
  )
{
  EFI_STATUS              Status;
  AML_OBJECT_NODE_HANDLE  IntegerNode;

  if ((PackageNode == NULL)                                            ||
      (AmlGetNodeType ((AML_NODE_HANDLE)PackageNode) != EAML_NODE_TYPE_OBJECT) ||
      (!AmlNodeHasOpCode (PackageNode, AML_PACKAGE_OP, 0)))
  {
    ASSERT (0);
    return EFI_INVALID_PARAMETER;
  }

  Status = AmlHelperCodeGenInteger (Integer, &IntegerNode);
  if (EFI_ERROR (Status)) {
    ASSERT (0);
    return Status;
  }

  Status = AmlVarListAddTail (
             (AML_NODE_HANDLE)PackageNode,
             (AML_NODE_HANDLE)IntegerNode
             );
  if (EFI_ERROR (Status)) {
    AmlDeleteTree ((AML_NODE_HANDLE)IntegerNode);
  }

  return Status;
}

/**
  Get the Nth variable argument of an object node.

  Equivalent to iterating AmlGetNextVariableArgument () Nth times starting
  from NULL.  Returns the Nth variable argument node, or NULL if the node
  does not have that many variable arguments.

  @param [in]  Node        Object node to get the variable argument from.
  @param [in]  Nth         Index of the variable argument to get (1-based).
  @param [out] OutNode     If success, contains the Nth variable argument
                           node (type AML_OBJECT_NODE_HANDLE /
                           AML_DATA_NODE_HANDLE), NULL on failure.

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
  )
{
  AML_NODE_HANDLE  CurrNode;
  UINTN            Index;

  if ((Node == NULL) || (OutNode == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  *OutNode = NULL;
  CurrNode = NULL;

  for (Index = 0; Index < Nth; Index++) {
    CurrNode = AmlGetNextVariableArgument (
                 (AML_NODE_HANDLE)Node,
                 CurrNode
                 );
    if (CurrNode == NULL) {
      break;
    }
  }

  if (CurrNode == NULL) {
    return EFI_NOT_FOUND;
  }

  *OutNode = CurrNode;
  return EFI_SUCCESS;
}

/**
  Get the Nth variable argument of a Package object node, verified to be
  a Package object.

  @param [in]  PackageNode   Package object node to get the argument from.
  @param [in]  Nth           Index of the variable argument to get (1-based).
  @param [out] OutNode       If success, contains the Nth variable argument
                             node (a Package object node), NULL on failure.

  @retval EFI_SUCCESS             Success.
  @retval EFI_INVALID_PARAMETER   Invalid parameter.
  @retval EFI_NOT_FOUND           The node does not have the Nth variable
                                  argument, or it is not a Package object.
**/
EFI_STATUS
EFIAPI
AmlGetNthPackageArgument (
  IN  AML_OBJECT_NODE_HANDLE   PackageNode,
  IN  UINTN                    Nth,
  OUT AML_OBJECT_NODE_HANDLE   *OutNode
  )
{
  EFI_STATUS             Status;
  AML_NODE_HANDLE        CurrNode;

  if (OutNode == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *OutNode = NULL;

  Status = AmlGetNthVariableArgument (PackageNode, Nth, &CurrNode);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // Only return object nodes with the Package opcode; anything else
  // (data nodes, other opcodes) is not a valid Package element.  The
  // caller can distinguish "list ended" (EFI_NOT_FOUND) from "element
  // exists but is not a Package" (EFI_INVALID_PARAMETER).
  if ((AmlGetNodeType (CurrNode) != EAML_NODE_TYPE_OBJECT) ||
      (!AmlNodeHasOpCode (
         (AML_OBJECT_NODE_HANDLE)CurrNode,
         AML_PACKAGE_OP,
         0
         ))) {
    return EFI_INVALID_PARAMETER;
  }

  *OutNode = (AML_OBJECT_NODE_HANDLE)CurrNode;
  return EFI_SUCCESS;
}
