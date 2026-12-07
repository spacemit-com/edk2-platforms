# SPDX-License-Identifier: BSD-2-Clause-Patent
# K3 Evb board policy.

[PcdsFixedAtBuild.common]
  # Part of the multi-board I2C inventory; selected by the SKU slave mask.
  gSpacemitTokenSpaceGuid.PcdI2cSlaveConfig.Data[4].BusNumber|6
  gSpacemitTokenSpaceGuid.PcdI2cSlaveConfig.Data[4].SlaveAddress|0x50
  gSpacemitTokenSpaceGuid.PcdEepromConfigs.Data[1].BusNumber|6
  gSpacemitTokenSpaceGuid.PcdEepromConfigs.Data[1].SlaveAddress|0x50
  gSpacemitTokenSpaceGuid.PcdEepromConfigs.Data[1].AddressWidth|1
  gSpacemitTokenSpaceGuid.PcdEepromConfigs.Data[1].PageSize|8

[PcdsDynamicDefault.common.EVB]
  gSpacemitK3TokenSpaceGuid.PcdEspiModeEnable|FALSE
  gSpacemitK3TokenSpaceGuid.PcdEspiKbcEnable|FALSE
  # EVB hardware configuration
  # GMAC0 + GMAC1 + GMAC2 + GMAC3 (all 4 ports available on EVB)
  gSpacemitK3TokenSpaceGuid.PcdGmacUseMask|0x0F
  # EVB: enable only the independent USB2 host controller 4; combo USB controllers are disabled to avoid sharing the PCIe PHY.
  gSpacemitK3TokenSpaceGuid.PcdUsbHostEnableMask|0x10
  # EVB: controller 4 is HS-only.
  gSpacemitK3TokenSpaceGuid.PcdUsbHostHsOnlyMask|0x10

  # EVB has a fixed PCIe0(x2)/PCIe1 split and exposes all five RCs.
  gSpacemitK3TokenSpaceGuid.PcdPcieHostEnableMask|0x1F
  gSpacemitK3TokenSpaceGuid.PcdPciePortABDetectGpio|0xFFFFFFFF
  gSpacemitK3TokenSpaceGuid.PcdPcieHostPinState|"default"

!if $(ACPI_ENABLE) == TRUE
  # Common tables plus EVB-specific DSDT/MCFG.
  gSpacemitTokenSpaceGuid.PcdAcpiWorkerTableFiles|{ 0x02, 0x00, 0xE6, 0x45, 0x78, 0x25, 0x41, 0xAF, 0xD4, 0x4E, 0x90, 0x1C, 0x24, 0x35, 0x15, 0x95, 0xDB, 0xE3, 0x52, 0x14, 0xD8, 0x77, 0x39, 0xA1, 0xA6, 0x4D, 0xB8, 0x5D, 0x42, 0xC7, 0x9C, 0xA1, 0x03, 0xE7 }
!endif

  # EVB EEPROM is the only UEFI I2C slave: i2c6@0x50.
  gSpacemitTokenSpaceGuid.PcdI2cConfigEnableMask|0x04
  gSpacemitTokenSpaceGuid.PcdI2cSlaveEnableMask|0x10
  gSpacemitTokenSpaceGuid.PcdFusb301IsEnabled|FALSE
  gSpacemitK3TokenSpaceGuid.PcdCtf2301Enable|FALSE

  # SD card: cd-gpios = <&gpio 2 22 GPIO_ACTIVE_LOW> -> pin 86, active LOW
  gSpacemitTokenSpaceGuid.PcdSdCardIsEnabled|TRUE
  gSpacemitTokenSpaceGuid.PcdSdCardDetectGpioPin|86
  gSpacemitTokenSpaceGuid.PcdSdCardDetectActive|FALSE

  # SDIO: bring-up only, WiFi module on a flying wire.
  # From k3_evb.dts, converted to GPIO numbering (bank * 32 + pin):
  #   vmmc_sdio   gpio = <&gpio 3 6 GPIO_ACTIVE_HIGH>  -> 102, active high
  #   sdio_pwrseq reset-gpios = <&gpio 3 4 ACTIVE_LOW> -> 100, active low
  # The VMMC rail is not always-on, so 102 must be driven or the module has no
  # power. Keep pin 100 in step with the GpioIo resource on SDC1 in Mmc.asl.
  gSpacemitTokenSpaceGuid.PcdSdioIsEnabled|FALSE
  gSpacemitTokenSpaceGuid.PcdSdioVmmcGpioPin|102
  gSpacemitTokenSpaceGuid.PcdSdioVmmcGpioActiveHigh|TRUE
  gSpacemitTokenSpaceGuid.PcdSdioResetGpioPin|100
  gSpacemitTokenSpaceGuid.PcdSdioResetGpioActiveHigh|FALSE

  # eMMC
  gSpacemitTokenSpaceGuid.PcdEmmcIsEnabled|TRUE
