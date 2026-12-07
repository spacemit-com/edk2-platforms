/** @file
  K3 eFuse resources.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB)
{
    // Firmware enables shared AES/WTM access once, just as the DT provider does.
    // Never pulse reset or turn this shared domain off from the eFuse path.
    OperationRegion (EFCK, SystemMemory, 0xD4282868, 4)
    Field (EFCK, DWordAcc, NoLock, Preserve)
    {
        Offset (0),
        , 4,
        EFRS, 1,
        EFGT, 1
    }

    Method (EFEN, 0, Serialized)
    {
        Store (One, EFGT)
        Store (One, EFRS)
        Sleep (1)
    }

    Device (EFU0)
    {
        Name (_HID, "PRP0001")
        Name (_UID, "EFU0")
        Name (_STA, 0x0F)
        Name (_CRS, ResourceTemplate ()
        {
            Memory32Fixed (ReadOnly, 0xF0702904, 0x20)
        })
        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package () { "compatible", "spacemit,k3-efuse" },
                Package () { "spacemit,efuse-bank", Zero }
            }
        })
        Method (_INI, 0, NotSerialized) { EFEN () }
    }

    Device (EFU7)
    {
        Name (_HID, "PRP0001")
        Name (_UID, 7)
        Name (_STA, 0x0F)
        Name (_CRS, ResourceTemplate ()
        {
            Memory32Fixed (ReadOnly, 0xF0702990, 0x20)
        })
        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package () { "compatible", "spacemit,k3-efuse" },
                Package () { "spacemit,efuse-bank", 7 }
            }
        })
        Method (_INI, 0, NotSerialized) { EFEN () }
    }
}
