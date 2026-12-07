/** @file
  K3 PDMA ACPI controller definition.

  The generic MMP PDMA driver consumes the MMIO and shared interrupt from
  _CRS, and reads dma-channels from _DSD. The PowerResource owns the K3
  APMU DMA clock/reset because ACPI has no Linux clock/reset provider.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB)
{
    OperationRegion (DMAR, SystemMemory, 0xD4282864, 0x04)
    Field (DMAR, DWordAcc, NoLock, Preserve)
    {
        DRST, 1,       // bit 0: DMA reset, active-low
    }

    Device (PDMA)
    {
        Name (_HID, "SPMT0016")
        Name (_UID, 0)
        Name (_CCA, 0)
        Method (_PR0, 0, Serialized) {
            Return (\_SB.CCU0.CKPR("PDMA"))
        }

        Method (_INI, 0, NotSerialized) {
            Store (One, DRST)
        }

        Name (_CRS, ResourceTemplate ()
        {
            Memory32Fixed (ReadWrite, 0xD4000000, 0x4000)
            Interrupt (ResourceConsumer, Level, ActiveHigh, Shared) { 72 }
        })

        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package (2) { "dma-channels", 16 }
            }
        })
    }
}
