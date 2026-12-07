/** @file
  ACPI worker PCD configurations

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __ACPI_WORKER_PCD_CONFIG_H__
#define __ACPI_WORKER_PCD_CONFIG_H__

#pragma pack(1)

#define ACPI_WORKER_PCD_FDT_ASL_PATH_LEN_MAX  128

//
// GUIDs of the Firmware Files storing ACPI tables in Firmware Volume.
//
typedef struct {
  UINT16      Num;
  EFI_GUID    File[0];
} ACPI_WORKER_PCD_TABLE_FILES;

//
// NameSeg of the template object
//
typedef struct {
  CHAR8   Name[5];    // AML_NAME_SEG_SIZE + '\0'
  UINT8   Ending;
} ACPI_WORKER_PCD_TEMPLATE_OBJECT;

//
// A structure including multiple ACPI_WORKER_PCD_TEMPLATE_OBJECT structures.
//
// When it is used as gSpacemitTokenSpaceGuid.PcdAcpiWorkerTemplateObjectsXXX
// in .dsc, the Ending in the last Data needs to be assigned explicitly to
// indicate how much space the entire structure consumes. For example:
//
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerTemplateObjectsXXX.Num|n
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerTemplateObjectsXXX.Data[0].Name|{"OBJ0"}
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerTemplateObjectsXXX.Data[1].Name|{"OBJ1"}
//  ...
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerTemplateObjectsXXX.Data[n-1].Name|{"OBJN-1"}
//  // Assigned explicitly, with a meaningless value.
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerTemplateObjectsXXX.Data[n-1].Ending|0
//
typedef struct {
  UINT16                              Num;
  ACPI_WORKER_PCD_TEMPLATE_OBJECT     Data[0];
} ACPI_WORKER_PCD_TEMPLATE_OBJECTS;

//
// Mapping between a FDT path and an ASL path.
//
typedef struct {
  CHAR8   FdtPath[ACPI_WORKER_PCD_FDT_ASL_PATH_LEN_MAX];
  CHAR8   AslPath[ACPI_WORKER_PCD_FDT_ASL_PATH_LEN_MAX];
  UINT8   Ending;
} ACPI_WORKER_PCD_FDT_ASL_PATH_MAPPING;

//
// A structure including multiple ACPI_WORKER_PCD_FDT_ASL_PATH_MAPPING structures.
//
// When it is used as gSpacemitTokenSpaceGuid.PcdAcpiWorkerFdtAslPathMappings
// in .dsc, the Ending in the last Data needs to be assigned explicitly to
// indicate how much space the entire structure consumes. For example:
//
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerFdtAslPathMappings.Num|n
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerFdtAslPathMappings.Data[0].FdtPath|{"/fdt/path/0"}
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerFdtAslPathMappings.Data[0].AslPath|{"\AML.PATH.0"}
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerFdtAslPathMappings.Data[1].FdtPath|{"/fdt/path/1"}
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerFdtAslPathMappings.Data[1].AslPath|{"\AML.PATH.1"}
//  ...
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerFdtAslPathMappings.Data[n-1].FdtPath|{"/fdt/path/n-1"}
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerFdtAslPathMappings.Data[n-1].AslPath|{"\AML.PATH.N-1"}
//  // Assigned explicitly, with a meaningless value.
//  gSpacemitTokenSpaceGuid.PcdAcpiWorkerFdtAslPathMappings.Data[n-1].Ending|0
//
typedef struct {
  UINT16                                    Num;
  ACPI_WORKER_PCD_FDT_ASL_PATH_MAPPING      Data[0];
} ACPI_WORKER_PCD_FDT_ASL_PATH_MAPPINGS;

#pragma pack()

#endif /* ifndef __ACPI_WORKER_PCD_CONFIG_H__ */
