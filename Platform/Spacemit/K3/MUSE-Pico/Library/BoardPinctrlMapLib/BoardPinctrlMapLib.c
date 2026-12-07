/** @file
  MUSE-Pico board pinctrl state map (per-SKU aware).

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Library/BoardPinctrlMapLib.h>
#include <Library/BaseLib.h>
#include <Library/PcdLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>

#define SKU_PICO_ITX  5
#define SKU_COM260    1
#define SKU_FML13V05  2
#define SKU_EVB       3
#define SKU_AIBOOK    4

typedef struct {
  UINTN                      SkuId;
  CONST PINCTRL_DEVICE_DESC  *Devices;
  UINTN                      Count;
} SKU_PINCTRL_OVERLAY;

STATIC CONST PINCTRL_DEVICE_DESC  mCommonDevices[] = {
  PC_DEVICE_SIMPLE ("i2c", 1, "i2c1_3_grp"),
  PC_DEVICE_SIMPLE ("i2c", 2, "i2c2_1_grp"),
  PC_DEVICE_SIMPLE ("i2c", 3, "i2c3_0_grp"),
  PC_DEVICE_SIMPLE ("i2c", 6, "i2c6_0_grp"),
  PC_DEVICE_SIMPLE ("i2s", 0, "sspa0_0_grp"),
  PC_DEVICE_SIMPLE ("i2s", 1, "sspa1_1_grp"),
  PC_DEVICE_SIMPLE ("i2s", 2, "sspa2_0_grp"),
  PC_DEVICE_SIMPLE ("i2s", 3, "sspa3_0_grp"),
  PC_DEVICE_SIMPLE ("i2s", 4, "sspa4_0_grp"),
  PC_DEVICE_SIMPLE ("i2s", 5, "sspa5_0_grp"),
  PC_DEVICE_SIMPLE ("qspi", 0, "qspi_grp"),
  PC_DEVICE_SIMPLE ("usb", 0, "usb30_drd_dir-0-cfg"),

  PC_DEVICE ("pcie", 0,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("pcie0_1_grp", 0, TRUE, 3300)),
      PC_STATE ("lowvoltage",
        PC_GROUP ("pcie0_1_grp", 0, TRUE, 1800)),
    )),

  PC_DEVICE ("pcie", 1,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("pcie1_1_grp", 0, TRUE, 3300)),
      PC_STATE ("lowvoltage",
        PC_GROUP ("pcie1_1_grp", 0, TRUE, 1800))
    )),

  PC_DEVICE ("pcie", 2,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("pcie2_1_grp", 0, TRUE, 3300)),
      PC_STATE ("lowvoltage",
        PC_GROUP ("pcie2_1_grp", 0, TRUE, 1800))
    )),

  PC_DEVICE ("pcie", 3,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("pcie3_0_grp", 0, TRUE, 3300)),
      PC_STATE ("lowvoltage",
        PC_GROUP ("pcie3_0_grp", 0, TRUE, 1800))
    )),

  PC_DEVICE ("pcie", 4,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("pcie4_1_grp", 0, TRUE, 3300)),
      PC_STATE ("lowvoltage",
        PC_GROUP ("pcie4_1_grp", 0, TRUE, 1800))
    )),

  PC_DEVICE ("sdhci", 0,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("mmc1_grp", 0, TRUE, 3300)),
      PC_STATE ("uhs",
        PC_GROUP ("mmc1_fast_grp", 0, TRUE, 1800))
    )),

  PC_DEVICE ("sdhci", 1,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("mmc2_grp", 0, TRUE, 1800))
    )),

  PC_DEVICE_SIMPLE ("dp", 0, "dp0_1_grp"),
  PC_DEVICE_SIMPLE ("dp", 1, "dp1_1_grp"),
  PC_DEVICE_SIMPLE ("dp", 2, "dp1_3_grp"),
};

// PICO_ITX / FML13V05 wire GMAC0 only; their GMAC1 pins are unused.
STATIC CONST PINCTRL_DEVICE_DESC  mPicoItxExtra[] = {
  PC_DEVICE ("gmac", 0,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("gmac0_grp", 0, TRUE, 1800))
    )),
};

STATIC CONST PINCTRL_DEVICE_DESC  mCom260Extra[] = {
  PC_DEVICE ("i2c", 0,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("i2c0_0_grp", 0, TRUE, 1800),
        PC_GROUP ("fusb301_int_grp", 1, FALSE, 0)
      ),
    )),
  PC_DEVICE_SIMPLE ("usb", 4, "bt_reset_grp"),
  PC_DEVICE ("gmac", 1,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("gmac1_grp", 0, TRUE, 1800))
    )),
};

STATIC CONST PINCTRL_DEVICE_DESC  mEvbExtra[] = {
  PC_DEVICE ("gmac", 0,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("gmac0_grp", 0, TRUE, 1800))
    )),
  PC_DEVICE ("gmac", 1,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("gmac1_grp", 0, TRUE, 1800))
    )),
  PC_DEVICE_SIMPLE ("i2c", 6, "i2c6_4_grp"),
  PC_DEVICE_SIMPLE ("pcie", 2, "pcie2_2_grp"),
  PC_DEVICE ("pcie", 3,
    PC_FUNCTION ("default",
      PC_STATE (PINCTRL_STATE_DEFAULT,
        PC_GROUP ("pcie3_1_grp", 0, TRUE, 1800))
    )),
};

STATIC CONST SKU_PINCTRL_OVERLAY  mSkuOverlays[] = {
  { SKU_PICO_ITX, mPicoItxExtra, sizeof (mPicoItxExtra) / sizeof (mPicoItxExtra[0]) },
  { SKU_COM260,   mCom260Extra,  sizeof (mCom260Extra) / sizeof (mCom260Extra[0])  },
  { SKU_FML13V05, mPicoItxExtra, sizeof (mPicoItxExtra) / sizeof (mPicoItxExtra[0]) },
  { SKU_EVB,      mEvbExtra,     sizeof (mEvbExtra) / sizeof (mEvbExtra[0])         },
  //
  // AI-Book has no wired Ethernet, so neither GMAC is pinned out: gmac0 owns
  // GPIO_04 (the USB2 hub reset) and gmac1 owns GPIO_30 (the BT reset), and
  // both pads must stay muxed as plain GPIOs.
  //
  { SKU_AIBOOK,   NULL,          0                                                  },
};

STATIC
BOOLEAN
DeviceIsOverridden (
  IN CONST PINCTRL_DEVICE_DESC  *Device,
  IN CONST SKU_PINCTRL_OVERLAY  *Overlay
  )
{
  UINTN  Index;

  for (Index = 0; Index < Overlay->Count; Index++) {
    if ((Device->ControllerId == Overlay->Devices[Index].ControllerId) &&
        (AsciiStrCmp (Device->ControllerType, Overlay->Devices[Index].ControllerType) == 0))
    {
      return TRUE;
    }
  }

  return FALSE;
}

STATIC PINCTRL_DEVICE_DESC  *mMergedDevices;
STATIC PINCTRL_BOARD_MAP    mMergedMap;

EFI_STATUS
EFIAPI
BoardPinctrlGetMap (
  OUT CONST PINCTRL_BOARD_MAP  **BoardMap
  )
{
  UINTN                      Sku;
  UINTN                      Index;
  CONST SKU_PINCTRL_OVERLAY  *Overlay;
  UINTN                      CommonCount;
  UINTN                      TotalCount;

  if (BoardMap == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  if (mMergedDevices != NULL) {
    *BoardMap = &mMergedMap;
    return EFI_SUCCESS;
  }

  Sku         = LibPcdGetSku ();
  CommonCount = sizeof (mCommonDevices) / sizeof (mCommonDevices[0]);
  Overlay     = NULL;

  for (Index = 0; Index < sizeof (mSkuOverlays) / sizeof (mSkuOverlays[0]); Index++) {
    if (mSkuOverlays[Index].SkuId == Sku) {
      Overlay = &mSkuOverlays[Index];
      break;
    }
  }

  if (Overlay == NULL) {
    Overlay = &mSkuOverlays[0];
  }

  TotalCount = Overlay->Count;
  for (Index = 0; Index < CommonCount; Index++) {
    if (!DeviceIsOverridden (&mCommonDevices[Index], Overlay)) {
      TotalCount++;
    }
  }

  {
    PINCTRL_DEVICE_DESC  *NewDevices;

    NewDevices = AllocatePool (TotalCount * sizeof (PINCTRL_DEVICE_DESC));
    if (NewDevices == NULL) {
      return EFI_OUT_OF_RESOURCES;
    }

    TotalCount = 0;
    for (Index = 0; Index < CommonCount; Index++) {
      if (!DeviceIsOverridden (&mCommonDevices[Index], Overlay)) {
        CopyMem (&NewDevices[TotalCount++], &mCommonDevices[Index], sizeof (PINCTRL_DEVICE_DESC));
      }
    }

    if (Overlay->Count > 0) {
      CopyMem (
        NewDevices + TotalCount,
        Overlay->Devices,
        Overlay->Count * sizeof (PINCTRL_DEVICE_DESC)
        );
      TotalCount += Overlay->Count;
    }

    mMergedMap.DeviceCount = (UINT16)TotalCount;
    mMergedMap.Devices     = NewDevices;
    mMergedDevices         = NewDevices;
  }

  *BoardMap = &mMergedMap;
  return EFI_SUCCESS;
}
