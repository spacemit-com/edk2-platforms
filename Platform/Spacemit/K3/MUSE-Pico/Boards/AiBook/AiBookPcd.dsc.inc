# SPDX-License-Identifier: BSD-2-Clause-Patent
# K3 AI-Book board policy.

[PcdsDynamicDefault.common.AIBOOK]
  gSpacemitK3TokenSpaceGuid.PcdUfsEnable|TRUE
  # no wired ethernet port: keep both GMAC controllers off
  gSpacemitK3TokenSpaceGuid.PcdGmacUseMask|0x00
  # 2x Type-C (PortA DRD + PortB) + 2x TypeA (PortC/PortD) + USB2 internal hub (BT/FG/CAM)
  gSpacemitK3TokenSpaceGuid.PcdUsbHostEnableMask|0x1F
  # USB2 host (controller 4) is HS-only hardware
  gSpacemitK3TokenSpaceGuid.PcdUsbHostHsOnlyMask|0x10
  # enable PCIe Port A (x4, M.2 M-KEY SSD) + Port E (x1, WiFi FN-6256C)
  gSpacemitK3TokenSpaceGuid.PcdPcieHostEnableMask|0x11
  gSpacemitK3TokenSpaceGuid.PcdPciePortABDetectGpio|0xFFFFFFFF
  gSpacemitK3TokenSpaceGuid.PcdPciePortABDetectActiveLevel|1
  gSpacemitK3TokenSpaceGuid.PcdPcieHostPinState|"lowvoltage"

!if $(ACPI_ENABLE) == TRUE
  gSpacemitTokenSpaceGuid.PcdAcpiWorkerTableFiles|{ 0x02, 0x00, 0xE6, 0x45, 0x78, 0x25, 0x41, 0xAF, 0xD4, 0x4E, 0x90, 0x1C, 0x24, 0x35, 0x15, 0x95, 0xDB, 0xE3, 0x38, 0x9E, 0x75, 0x04, 0xC9, 0x6D, 0xF1, 0x49, 0x82, 0x64, 0xEC, 0x2F, 0x00, 0x22, 0x42, 0xEE }
!endif

  # i2c1 + i2c2 only (bit0|bit1)
  gSpacemitTokenSpaceGuid.PcdI2cConfigEnableMask|0x03

  # no FUSB301 on this board
  gSpacemitTokenSpaceGuid.PcdFusb301IsEnabled|FALSE
  gSpacemitTokenSpaceGuid.PcdI2cSlaveEnableMask|0x02

  # EC is on eSPI, and provides the 8042 keyboard controller (KBC0 in DSDT).
  gSpacemitK3TokenSpaceGuid.PcdEspiModeEnable|TRUE
  gSpacemitK3TokenSpaceGuid.PcdEspiKbcEnable|TRUE
