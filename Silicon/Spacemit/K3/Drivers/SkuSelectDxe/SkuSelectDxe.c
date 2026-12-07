/** @file

  Read the DTB root "model" property and call LibPcdSetSku() to select
  the correct PCD SKU before any SKU-sensitive driver runs.

  SKU mapping:
    model has a Pico ITX / DEB1 token  ->  SKU 5 (PICO_ITX), eSPI enabled
    model has a COM260 token           ->  SKU 1 (COM260), eSPI disabled
    model has an FML13V05 token        ->  SKU 2 (FML13V05), eSPI enabled
    model has a K3 EVB token           ->  SKU 3 (EVB), eSPI disabled
    model has an AI-Book token         ->  SKU 4 (AIBOOK), eSPI enabled
    anything else                      ->  SKU 0 (DEFAULT), eSPI disabled

  Copyright (c) 2025 - 2026, Spacemit Corporation

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtLib.h>
#include <Library/HobLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiDriverEntryPoint.h>

#include <Guid/Fdt.h>
#include <Guid/FdtHob.h>

// Keep unknown-board fallback separate from the identified Pico-ITX SKU.
// IDs 1 through 4 are retained for the existing named boards.
#define SKU_ID_DEFAULT    0
#define SKU_ID_COM260     1
#define SKU_ID_FML13V05   2
#define SKU_ID_EVB        3
#define SKU_ID_AIBOOK     4
#define SKU_ID_PICO_ITX   5

STATIC
BOOLEAN
IsModelTokenCharacter (
  IN CHAR8  Character
  )
{
  return ((Character >= 'A') && (Character <= 'Z')) ||
         ((Character >= '0') && (Character <= '9'));
}

/**
  Return whether Model contains Token as a complete alphanumeric token.

  Separators inside a token are significant, while its outer boundaries must
  not be letters or digits. This accepts the board model spellings used by the
  boot chain without treating an unlisted derivative such as EVB2 as EVB.
**/
STATIC
BOOLEAN
ModelContainsToken (
  IN CONST CHAR8  *Model,
  IN CONST CHAR8  *Token
  )
{
  CONST CHAR8  *Match;
  UINTN        TokenLength;

  TokenLength = AsciiStrLen (Token);
  Match       = Model;
  while ((Match = AsciiStrStr (Match, Token)) != NULL) {
    if (((Match == Model) || !IsModelTokenCharacter (Match[-1])) &&
        !IsModelTokenCharacter (Match[TokenLength]))
    {
      return TRUE;
    }

    Match++;
  }

  return FALSE;
}

STATIC
EFI_STATUS
SetSkuAndSignalDone (
  IN UINTN    SkuId,
  IN BOOLEAN  EspiModeEnable
  )
{
  EFI_HANDLE  Handle;
  EFI_STATUS  Status;
  UINTN       SelectedSkuId;

  LibPcdSetSku (SkuId);
  SelectedSkuId = LibPcdGetSku ();
  if (SelectedSkuId != SkuId) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Failed to select SKU %u; active SKU is %u\n",
      __func__,
      SkuId,
      SelectedSkuId
      ));
    return EFI_UNSUPPORTED;
  }

  Status = PcdSetBoolS (PcdEspiModeEnable, EspiModeEnable);
  if (EFI_ERROR (Status)) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Failed to set eSPI mode to %a for SKU %u: %r\n",
      __func__,
      EspiModeEnable ? "enabled" : "disabled",
      SkuId,
      Status
      ));
    // Do not withhold the SKU completion signal for an optional eSPI
    // override.  The selected SKU defaults keep unsupported boards disabled,
    // so dependent drivers can continue with the effective PCD value.
  }

  Handle = NULL;
  Status = gBS->InstallProtocolInterface (
                  &Handle,
                  &gSpacemitK3SkuSelectDoneProtocolGuid,
                  EFI_NATIVE_INTERFACE,
                  NULL
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: Failed to install SKU-select-done protocol: %r\n",
      __func__,
      Status
      ));
  }

  return Status;
}

STATIC
CONST VOID *
GetFdtBase (
  VOID
  )
{
  UINTN   Index;
  VOID    *FdtBase;
  VOID    *Hob;
  UINT64  FdtAddress;

  //
  // Prefer the configuration table entry installed by FdtDxe.
  //
  if ((gST != NULL) && (gST->ConfigurationTable != NULL)) {
    for (Index = 0; Index < gST->NumberOfTableEntries; Index++) {
      if (CompareGuid (&gST->ConfigurationTable[Index].VendorGuid, &gFdtTableGuid)) {
        FdtBase = gST->ConfigurationTable[Index].VendorTable;
        if ((FdtBase != NULL) && (FdtCheckHeader (FdtBase) == 0)) {
          return FdtBase;
        }

        DEBUG ((DEBUG_WARN, "%a: Configuration-table DTB is invalid; trying FDT HOB\n", __func__));
        break;
      }
    }
  }

  //
  // Fall back to the HOB left by SEC/PEI.
  //
  Hob = GetFirstGuidHob (&gFdtHobGuid);
  if ((Hob == NULL) || (GET_GUID_HOB_DATA_SIZE (Hob) != sizeof (UINT64))) {
    return NULL;
  }

  FdtAddress = *((UINT64 *)GET_GUID_HOB_DATA (Hob));
  FdtBase    = (VOID *)(UINTN)FdtAddress;
  if ((FdtBase == NULL) || (FdtCheckHeader (FdtBase) != 0)) {
    return NULL;
  }

  return FdtBase;
}

EFI_STATUS
EFIAPI
SkuSelectDxeEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  CHAR8        *UpperModel;
  CONST VOID   *Fdt;
  INTN         RootOffset;
  INT32        Len;
  CONST CHAR8  *Model;
  UINTN        Index;
  UINTN        ModelLength;
  BOOLEAN      EspiModeEnable;
  UINTN        SkuId;

  Fdt = GetFdtBase ();
  if (Fdt == NULL) {
    DEBUG ((DEBUG_WARN, "%a: DTB not found, using DEFAULT SKU with eSPI disabled\n", __func__));
    return SetSkuAndSignalDone (SKU_ID_DEFAULT, FALSE);
  }

  RootOffset = FdtPathOffset (Fdt, "/");
  if (RootOffset < 0) {
    DEBUG ((DEBUG_WARN, "%a: DTB root node not found, using DEFAULT SKU with eSPI disabled\n", __func__));
    return SetSkuAndSignalDone (SKU_ID_DEFAULT, FALSE);
  }

  Model = FdtGetProp (Fdt, RootOffset, "model", &Len);
  if ((Model == NULL) || (Len <= 0)) {
    DEBUG ((DEBUG_WARN, "%a: DTB model property not found, using DEFAULT SKU with eSPI disabled\n", __func__));
    return SetSkuAndSignalDone (SKU_ID_DEFAULT, FALSE);
  }

  ModelLength = AsciiStrnLenS (Model, (UINTN)Len);
  if ((ModelLength == 0) || (ModelLength == (UINTN)Len)) {
    DEBUG ((DEBUG_WARN, "%a: DTB model property is invalid, using DEFAULT SKU with eSPI disabled\n", __func__));
    return SetSkuAndSignalDone (SKU_ID_DEFAULT, FALSE);
  }

  DEBUG ((DEBUG_INFO, "%a: DTB model = \"%a\"\n", __func__, Model));

  EspiModeEnable = FALSE;
  UpperModel     = AllocateCopyPool (ModelLength + 1, Model);
  if (UpperModel == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: Failed to normalize DTB model, using DEFAULT SKU with eSPI disabled\n", __func__));
    SkuId = SKU_ID_DEFAULT;
    goto SetSelectedSku;
  }

  for (Index = 0; Index < ModelLength; Index++) {
    UpperModel[Index] = AsciiCharToUpper (UpperModel[Index]);
  }

  if (ModelContainsToken (UpperModel, "COM260")) {
    SkuId = SKU_ID_COM260;
    DEBUG ((DEBUG_INFO, "%a: SKU set to COM260 (%u)\n", __func__, SkuId));
  } else if (ModelContainsToken (UpperModel, "FML13V05")) {
    SkuId          = SKU_ID_FML13V05;
    EspiModeEnable = TRUE;
    DEBUG ((DEBUG_INFO, "%a: SKU set to FML13V05 (%u)\n", __func__, SkuId));
  } else if (ModelContainsToken (UpperModel, "K3-EVB") ||
             ModelContainsToken (UpperModel, "K3_EVB") ||
             ModelContainsToken (UpperModel, "K3 EVB"))
  {
    SkuId = SKU_ID_EVB;
    DEBUG ((DEBUG_INFO, "%a: SKU set to EVB (%u)\n", __func__, SkuId));
  } else if (ModelContainsToken (UpperModel, "AI-BOOK")) {
    SkuId          = SKU_ID_AIBOOK;
    EspiModeEnable = TRUE;
    DEBUG ((DEBUG_INFO, "%a: SKU set to AIBOOK (%u)\n", __func__, SkuId));
  } else if (ModelContainsToken (UpperModel, "PICO-ITX") ||
             ModelContainsToken (UpperModel, "PICO ITX") ||
             ModelContainsToken (UpperModel, "DEB1"))
  {
    SkuId          = SKU_ID_PICO_ITX;
    EspiModeEnable = TRUE;
    DEBUG ((DEBUG_INFO, "%a: SKU set to PICO_ITX (%u)\n", __func__, SkuId));
  } else {
    SkuId = SKU_ID_DEFAULT;
    DEBUG ((DEBUG_WARN, "%a: Unrecognized model; using DEFAULT SKU with eSPI disabled\n", __func__));
  }

  FreePool (UpperModel);

SetSelectedSku:
  return SetSkuAndSignalDone (SkuId, EspiModeEnable);
}
