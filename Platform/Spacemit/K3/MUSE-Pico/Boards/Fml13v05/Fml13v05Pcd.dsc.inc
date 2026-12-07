# SPDX-License-Identifier: BSD-2-Clause-Patent
# K3 Fml13v05 board policy.

[PcdsDynamicDefault.common.FML13V05]
  gSpacemitK3TokenSpaceGuid.PcdEspiModeEnable|TRUE
  gSpacemitK3TokenSpaceGuid.PcdEspiKbcEnable|TRUE
  gSpacemitK3TokenSpaceGuid.PcdUfsEnable|TRUE
  # FML13V05 (DeepComputing laptop) hardware configuration
  # no wired ethernet port on this board
  gSpacemitK3TokenSpaceGuid.PcdGmacUseMask|0x00
  # 4x Type-C (PortA DRD + PortB + PortC + PortD) + USB2 internal hub (BT/FG/CAM)
  gSpacemitK3TokenSpaceGuid.PcdUsbHostEnableMask|0x1F
  # USB2 host (controller 4) is HS-only hardware
  gSpacemitK3TokenSpaceGuid.PcdUsbHostHsOnlyMask|0x10
  # enable PCIe Port A (x4, WiFi) + Port E (pcie4_rc, phy5)
  gSpacemitK3TokenSpaceGuid.PcdPcieHostEnableMask|0x11
  gSpacemitK3TokenSpaceGuid.PcdPciePortABDetectGpio|0xFFFFFFFF
  gSpacemitK3TokenSpaceGuid.PcdPciePortABDetectActiveLevel|1

!if $(ACPI_ENABLE) == TRUE
  gSpacemitTokenSpaceGuid.PcdAcpiWorkerTableFiles|{ 0x02, 0x00, 0xE6, 0x45, 0x78, 0x25, 0x41, 0xAF, 0xD4, 0x4E, 0x90, 0x1C, 0x24, 0x35, 0x15, 0x95, 0xDB, 0xE3, 0x18, 0x21, 0xB1, 0xA6, 0x3E, 0x16, 0xB6, 0x41, 0x88, 0x6B, 0x02, 0x9E, 0x68, 0x08, 0x2B, 0x9E }
!endif

  # LCD configuration: eDP internal panel + DP1 via Type-C PortD (ANX7447)
  gSpacemitTokenSpaceGuid.PcdDisplayConnectorsPriority.DisplayOrderCount|2
  gSpacemitTokenSpaceGuid.PcdDisplayConnectorsPriority.DisplayOrder[0].Mode|DpuModeEdp
  gSpacemitTokenSpaceGuid.PcdDisplayConnectorsPriority.DisplayOrder[0].DpuId|DPU0
  gSpacemitTokenSpaceGuid.PcdDisplayConnectorsPriority.DisplayOrder[0].PinGroup|0
  gSpacemitTokenSpaceGuid.PcdDisplayConnectorsPriority.DisplayOrder[1].Mode|DpuModeDp
  gSpacemitTokenSpaceGuid.PcdDisplayConnectorsPriority.DisplayOrder[1].DpuId|DPU1
  gSpacemitTokenSpaceGuid.PcdDisplayConnectorsPriority.DisplayOrder[1].PinGroup|1

  # FUSB301 Type-C controller (i2c1 on this board)
  gSpacemitTokenSpaceGuid.PcdFusb301IsEnabled|TRUE
  gSpacemitTokenSpaceGuid.PcdFusb301I2cAddress|0x25
  gSpacemitTokenSpaceGuid.PcdI2cSlaveEnableMask|0x0F

  # enable SD card support (DTS: cd-gpios = <&gpio 88 0>)
  gSpacemitTokenSpaceGuid.PcdSdCardIsEnabled|TRUE
  gSpacemitTokenSpaceGuid.PcdSdCardDetectGpioPin|88
  gSpacemitTokenSpaceGuid.PcdSdCardDetectActive|FALSE
