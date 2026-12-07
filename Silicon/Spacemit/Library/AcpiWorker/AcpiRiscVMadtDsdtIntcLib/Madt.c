/** @file
  ACPI worker: generate RISC-V MADT and fix up interrupt controller objects in DSDT

  Copyright (c) 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiDxe.h>
#include <IndustryStandard/Acpi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>

#include "AcpiRiscVMadtDsdtIntcLib.h"

#define MADT_RINTC_EXT_INTC_ID_APLIC(AplicId, IdcId)      \
  ((((AplicId) & 0xff) << 24) | ((IdcId) & 0xffff))
#define MADT_RINTC_EXT_INTC_ID_PLIC(PlicId, ContextId)    \
  ((((PlicId) & 0xff) << 24) | ((ContextId) & 0xffff))

STATIC
EFI_STATUS
MadtConstructRintc (
  IN OUT    EFI_ACPI_6_6_RINTC_STRUCTURE    *MadtRintc,
  IN CONST  RISCV_CPU_INTC_INFO             *CpuIntcInfo
  )
{
  CONST RISCV_CPU_EXT_INTC_INFO   *ExtIntcInfo;

  ExtIntcInfo = &CpuIntcInfo->ExtIntcInfo;

  MadtRintc->Type = EFI_ACPI_6_6_RINTC;
  MadtRintc->Length = sizeof (EFI_ACPI_6_6_RINTC_STRUCTURE);
  MadtRintc->Version = EFI_ACPI_6_6_RINTC_STRUCTURE_VERSION;
  MadtRintc->Reserved = 0;
  if (CpuIntcInfo->IsEnabled) {
    MadtRintc->Flags |= EFI_ACPI_6_6_RINTC_FLAG_ENABLE;
  } else {
    MadtRintc->Flags &= ~EFI_ACPI_6_6_RINTC_FLAG_ENABLE;
  }
  MadtRintc->HartId = CpuIntcInfo->HartId;
  MadtRintc->Uid = CpuIntcInfo->HartId;

  switch (CpuIntcInfo->ExtIntcType) {
    case RiscVCpuExtIntcTypeImsic:
      MadtRintc->ExtIntcId = 0;
      MadtRintc->ImsicAddr = ExtIntcInfo->Imsic.Addr;
      MadtRintc->ImsicSize = ExtIntcInfo->Imsic.Size;
      break;
    case RiscVCpuExtIntcTypeAplic:
      MadtRintc->ExtIntcId = MADT_RINTC_EXT_INTC_ID_APLIC (ExtIntcInfo->Aplic.AplicId,
                                                           ExtIntcInfo->Aplic.IdcId);
      MadtRintc->ImsicAddr = 0;
      MadtRintc->ImsicSize = 0;
      break;
    case RiscVCpuExtIntcTypePlic:
      MadtRintc->ExtIntcId = MADT_RINTC_EXT_INTC_ID_PLIC (ExtIntcInfo->Plic.PlicId,
                                                          ExtIntcInfo->Plic.ContextId);
      MadtRintc->ImsicAddr = 0;
      MadtRintc->ImsicSize = 0;
      break;
    default:
      DEBUG ((DEBUG_ERROR, "%a: CpuIntcInfo %u: Invalid ExtIntcType\n",
              __func__, CpuIntcInfo->HartId));
      return EFI_INVALID_PARAMETER;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
MadtConstructImsic (
  IN OUT    EFI_ACPI_6_6_IMSIC_STRUCTURE    *MadtImsic,
  IN CONST  RISCV_IMSIC_INFO                *ImsicInfo
  )
{
  MadtImsic->Type = EFI_ACPI_6_6_IMSIC;
  MadtImsic->Length = sizeof (EFI_ACPI_6_6_IMSIC_STRUCTURE);
  MadtImsic->Version = EFI_ACPI_6_6_IMSIC_STRUCTURE_VERSION;
  MadtImsic->Reserved = 0;
  MadtImsic->Flags = 0;
  MadtImsic->NumIds = ImsicInfo->NumSupervisorIntIds;
  MadtImsic->NumGuestIds = ImsicInfo->NumGuestIntIds;
  MadtImsic->GuestIndexBits = ImsicInfo->GuestIndexBits;
  MadtImsic->HartIndexBits = ImsicInfo->HartIndexBits;
  MadtImsic->GroupIndexBits = ImsicInfo->GroupIndexBits;
  MadtImsic->GroupIndexShift = ImsicInfo->GroupIndexShift;

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
MadtConstructAplic (
  IN OUT    EFI_ACPI_6_6_APLIC_STRUCTURE    *MadtAplic,
  IN CONST  RISCV_APLIC_INFO                *AplicInfo
  )
{
  MadtAplic->Type = EFI_ACPI_6_6_APLIC;
  MadtAplic->Length = sizeof (EFI_ACPI_6_6_APLIC_STRUCTURE);
  MadtAplic->Version = EFI_ACPI_6_6_APLIC_STRUCTURE_VERSION;
  MadtAplic->Id = AplicInfo->Id;
  MadtAplic->Flags = 0;
  SetMem (MadtAplic->HwId, 8, 0);
  MadtAplic->NumIdcs = AplicInfo->NumTargetCpuIntcs;
  MadtAplic->NumSources = AplicInfo->NumExtIrqSrcs;
  MadtAplic->GsiBase = AplicInfo->GsiBase;
  MadtAplic->BaseAddr = AplicInfo->Addr;
  MadtAplic->Size = AplicInfo->Size;

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
MadtConstructPlic (
  IN OUT    EFI_ACPI_6_6_PLIC_STRUCTURE     *MadtPlic,
  IN CONST  RISCV_PLIC_INFO                 *PlicInfo
  )
{
  MadtPlic->Type = EFI_ACPI_6_6_PLIC;
  MadtPlic->Length = sizeof (EFI_ACPI_6_6_PLIC_STRUCTURE);
  MadtPlic->Version = EFI_ACPI_6_6_PLIC_STRUCTURE_VERSION;
  MadtPlic->Id = PlicInfo->Id;
  SetMem (MadtPlic->HwId, 8, 0);
  MadtPlic->NumIrqs = PlicInfo->NumExtIrqSrcs;
  MadtPlic->MaxPrio = PlicInfo->MaxPriority;
  MadtPlic->Flags = 0;
  MadtPlic->Size = PlicInfo->Size;
  MadtPlic->BaseAddr = PlicInfo->Addr;
  MadtPlic->GsiBase = PlicInfo->GsiBase;

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
MadtConstruct (
  IN OUT    VOID                                        *Madt,
  IN        UINTN                                       MadtSize,
  IN CONST  ACPI_RISCV_MADT_DSDT_INTC_WORKER_PRIVATE    *Private
  )
{
  EFI_STATUS                                              Status;
  EFI_ACPI_6_6_MULTIPLE_APIC_DESCRIPTION_TABLE_HEADER     *MadtHeader;
  EFI_ACPI_DESCRIPTION_HEADER                             *AcpiHeader;
  VOID                                                    *MadtStruct;
  LIST_ENTRY                                              *Entry;
  RISCV_CPU_INTC_INFO                                     *CpuIntcInfo;
  EFI_ACPI_6_6_RINTC_STRUCTURE                            *MadtRintc;
  EFI_ACPI_6_6_IMSIC_STRUCTURE                            *MadtImsic;
  RISCV_APLIC_INFO                                        *AplicInfo;
  EFI_ACPI_6_6_APLIC_STRUCTURE                            *MadtAplic;
  RISCV_PLIC_INFO                                         *PlicInfo;
  EFI_ACPI_6_6_PLIC_STRUCTURE                             *MadtPlic;

  MadtHeader = (EFI_ACPI_6_6_MULTIPLE_APIC_DESCRIPTION_TABLE_HEADER *) Madt;
  AcpiHeader = &MadtHeader->Header;

  //
  // ACPI header
  //
  AcpiHeader->Signature = EFI_ACPI_6_6_MULTIPLE_APIC_DESCRIPTION_TABLE_SIGNATURE;
  AcpiHeader->Length = MadtSize;
  AcpiHeader->Revision = EFI_ACPI_6_6_MULTIPLE_APIC_DESCRIPTION_TABLE_REVISION;
  // The actual checksum will be calculated before the ACPI table is installed in AcpiFactoryDxe.
  AcpiHeader->Checksum = 0;
  CopyMem ((VOID *) AcpiHeader->OemId,
           PcdGetPtr (PcdAcpiDefaultOemId),
           MIN (PcdGetSize (PcdAcpiDefaultOemId), sizeof (AcpiHeader->OemId)));
  AcpiHeader->OemTableId = PcdGet64 (PcdAcpiDefaultOemTableId);
  AcpiHeader->OemRevision = PcdGet32 (PcdAcpiDefaultOemRevision);
  AcpiHeader->CreatorId = PcdGet32 (PcdAcpiDefaultCreatorId);
  AcpiHeader->CreatorRevision = PcdGet32 (PcdAcpiDefaultCreatorRevision);

  //
  // MADT fields before Interrupt Controller Structures
  //
  MadtHeader->LocalApicAddress = 0;
  MadtHeader->Flags = 0;

  //
  // MADT RINTC Structures
  //
  MadtStruct = Madt + sizeof (EFI_ACPI_6_6_MULTIPLE_APIC_DESCRIPTION_TABLE_HEADER);
  BASE_LIST_FOR_EACH (Entry, &Private->CpuIntcInfoList) {
    CpuIntcInfo = LIST_ENTRY_TO_RISCV_CPU_INTC_INFO (Entry);
    MadtRintc = (EFI_ACPI_6_6_RINTC_STRUCTURE *) MadtStruct;

    Status = MadtConstructRintc (MadtRintc, CpuIntcInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to construct MADT RINTC Structure of hart %u\n",
              __func__, CpuIntcInfo->HartId));
      return Status;
    }

    MadtStruct += sizeof (EFI_ACPI_6_6_RINTC_STRUCTURE);
  }

  //
  // MADT IMSIC Structure
  //
  if (Private->ImsicInfo != NULL) {
    MadtImsic = (EFI_ACPI_6_6_IMSIC_STRUCTURE *) MadtStruct;

    Status = MadtConstructImsic (MadtImsic, Private->ImsicInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to construct MADT IMSIC Structure\n", __func__));
      return Status;
    }

    MadtStruct += sizeof (EFI_ACPI_6_6_IMSIC_STRUCTURE);
  }

  //
  // MADT APLIC Structures
  //
  BASE_LIST_FOR_EACH (Entry, &Private->AplicInfoList) {
    AplicInfo = LIST_ENTRY_TO_RISCV_APLIC_INFO (Entry);
    MadtAplic = (EFI_ACPI_6_6_APLIC_STRUCTURE *) MadtStruct;

    Status = MadtConstructAplic (MadtAplic, AplicInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to construct MADT APLIC Structure %u\n",
              __func__, AplicInfo->Id));
      return Status;
    }

    MadtStruct += sizeof (EFI_ACPI_6_6_APLIC_STRUCTURE);
  }

  //
  // MADT PLIC Structures
  //
  BASE_LIST_FOR_EACH (Entry, &Private->PlicInfoList) {
    PlicInfo = LIST_ENTRY_TO_RISCV_PLIC_INFO (Entry);
    MadtPlic = (EFI_ACPI_6_6_PLIC_STRUCTURE *) MadtStruct;

    Status = MadtConstructPlic (MadtPlic, PlicInfo);
    if (Status != EFI_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "%a: Failed to construct MADT PLIC Structure %u\n",
              __func__, PlicInfo->Id));
      return Status;
    }

    MadtStruct += sizeof (EFI_ACPI_6_6_PLIC_STRUCTURE);
  }

  return EFI_SUCCESS;
}
