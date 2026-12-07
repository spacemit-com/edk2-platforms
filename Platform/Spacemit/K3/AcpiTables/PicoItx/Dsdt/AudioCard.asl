/** @file
  ACPI audio card and DAI link description.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB)
{
    Device (AUDC)
    {
        Name (_HID, "SPMT0018")
        Name (_UID, 0)
        Name (_DEP, Package ()
        {
            \_SB.I2S1,
            \_SB.I2C3.ES83,
        })
        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package (2) { "model", "snd-es8326" },
            }
        })

        Device (LNK0)
        {
            Name (_ADR, 0)
            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package (2) { "cpu",             \_SB.I2S1 },
                    Package (2) { "codec",           \_SB.I2C3.ES83 },
                    Package (2) { "dai-format",      "i2s" },
                    Package (2) { "bitclock-master",  1 },
                    Package (2) { "frame-master",     1 },
                    Package (2) { "mclk-fs",          256 },
                    Package (2) { "model",            "snd-es8326" },
                }
            })
        }
    }
    Device (DPA1)
    {
        Name (_HID, "SPMT0018")
        Name (_UID, 1)
        Name (_DEP, Package ()
        {
            \_SB.RIS3,
            \_SB.DP01,
        })
        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package (2) { "model", "snd-dp1" },
            }
        })

        Device (LNK0)
        {
            Name (_ADR, 0)
            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package (2) { "cpu",             \_SB.RIS3 },
                    Package (2) { "codec",           \_SB.DP01 },
                    Package (2) { "dai-format",      "left_j" },
                    Package (2) { "bitclock-master",  1 },
                    Package (2) { "frame-master",     1 },
                    Package (2) { "mclk-fs",          512 },
                    Package (2) { "model",            "snd-dp1" },
                    Package (2) { "playback-only",    1 },
                }
            })
        }
    }

}
