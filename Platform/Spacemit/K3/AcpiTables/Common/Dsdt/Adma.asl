/** @file
  K3 RCPU ADMA controller instances for ACPI.

  ADMA0..3 serve ri2s0..3 respectively.  Each instance owns two request
  lines, declared for it in Csrt.aslc (ADMA0 64..65, ADMA1 66..67,
  ADMA2 68..69, ADMA3 70..71); acpi_dma_request_slave_chan_by_index()
  selects a controller by that range, so all four can be instantiated
  without the binding depending on controller registration order.

  adma1 carries rpmsg-services/rpmsg-channels in the DTS, but no rpmsg or
  remoteproc stack is present under ACPI, so no instance declares those
  properties here: doing so would make adma_probe() defer indefinitely.

  _CRS memory layout:
    index 0: adma_reg  (control registers)
    index 1: buf_addr  (descriptor buffer)
  IRQ order: tx first, rx second (matches adma_chan_init irq_names[]).

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#define K3_ADMA_CONTROLLER(AdmName, Uid, AdmaReg, BufAddr, IrqTx, IrqRx)    \
    Device (AdmName)                                                        \
    {                                                                       \
        Name (_HID, "SPMT0019")                                             \
        Name (_UID, Uid)                                                    \
        Name (_CCA, 0)                                                      \
                                                                            \
        Name (_CRS, ResourceTemplate ()                                     \
        {                                                                   \
            Memory32Fixed (ReadWrite, AdmaReg, 0x100)                       \
            Memory32Fixed (ReadWrite, BufAddr, 0x100)                       \
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, ) \
            {                                                               \
                IrqTx,                                                      \
                IrqRx,                                                      \
            }                                                               \
        })                                                                  \
                                                                            \
        Name (_DSD, Package ()                                              \
        {                                                                   \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),                \
            Package ()                                                      \
            {                                                               \
                Package (2) { "dma-channels", 2 },                          \
            }                                                               \
        })                                                                  \
    }

Scope (_SB)
{
    K3_ADMA_CONTROLLER (ADM0, 0, 0xC0883000, 0xC08D0000, 257, 258)
    K3_ADMA_CONTROLLER (ADM1, 1, 0xC0883400, 0xC08D0100, 260, 261)
    K3_ADMA_CONTROLLER (ADM2, 2, 0xC0883800, 0xC08D0200, 263, 264)
    K3_ADMA_CONTROLLER (ADM3, 3, 0xC0883C00, 0xC08D0300, 266, 267)
}
