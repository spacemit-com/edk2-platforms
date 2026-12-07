/** @file
  K3 TCM (Tightly Coupled Memory) resources.

  HID SPMT001C matches the spacemit,k1-tcm kernel driver ACPI table entry.
  Mirrors the Device Tree layout (tcm@00000000 + cluster0/cluster1 child
  blocks) so the driver can expose the same per-cluster block granularity
  and CPU affinity under ACPI:

    cluster0_tcm@0        -> BLK0  base 0x000000  mask 0x300  (cpu8,cpu9)
    cluster0_tcm@60000    -> BLK1  base 0x060000  mask 0x300  (cpu8,cpu9)
    cluster0_tcm@c0000    -> BLK2  base 0x0c0000  mask 0xC00  (cpu10,cpu11)
    cluster0_tcm@120000   -> BLK3  base 0x120000  mask 0xC00  (cpu10,cpu11)
    cluster1_tcm@2000000  -> BLK4  base 0x2000000 mask 0x3000 (cpu12,cpu13)
    cluster1_tcm@2060000  -> BLK5  base 0x2060000 mask 0x3000 (cpu12,cpu13)
    cluster1_tcm@20c0000  -> BLK6  base 0x20c0000 mask 0xC000 (cpu14,cpu15)
    cluster1_tcm@2120000  -> BLK7  base 0x2120000 mask 0xC000 (cpu14,cpu15)

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (\_SB)
{
    Device (TCM0)
    {
        Name (_HID, "SPMT001C")
        Name (_UID, 0)
        Name (_CCA, 0)
        Name (_CRS, ResourceTemplate ()
        {
            Memory32Fixed (ReadWrite, 0x00000000, 0x04000000)
        })

        Device (BLK0)
        {
            Name (_ADR, 0)
            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x00000000, 0x00060000)
            })
            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package (2) { "cpu-affinity-mask", 0x300 },
                }
            })
        }

        Device (BLK1)
        {
            Name (_ADR, 1)
            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x00060000, 0x00060000)
            })
            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package (2) { "cpu-affinity-mask", 0x300 },
                }
            })
        }

        Device (BLK2)
        {
            Name (_ADR, 2)
            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x000C0000, 0x00060000)
            })
            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package (2) { "cpu-affinity-mask", 0xC00 },
                }
            })
        }

        Device (BLK3)
        {
            Name (_ADR, 3)
            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x00120000, 0x00060000)
            })
            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package (2) { "cpu-affinity-mask", 0xC00 },
                }
            })
        }

        Device (BLK4)
        {
            Name (_ADR, 4)
            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x02000000, 0x00060000)
            })
            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package (2) { "cpu-affinity-mask", 0x3000 },
                }
            })
        }

        Device (BLK5)
        {
            Name (_ADR, 5)
            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x02060000, 0x00060000)
            })
            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package (2) { "cpu-affinity-mask", 0x3000 },
                }
            })
        }

        Device (BLK6)
        {
            Name (_ADR, 6)
            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x020C0000, 0x00060000)
            })
            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package (2) { "cpu-affinity-mask", 0xC000 },
                }
            })
        }

        Device (BLK7)
        {
            Name (_ADR, 7)
            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x02120000, 0x00060000)
            })
            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package (2) { "cpu-affinity-mask", 0xC000 },
                }
            })
        }
    }
}
