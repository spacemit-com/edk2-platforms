# SPDX-License-Identifier: BSD-2-Clause-Patent
# K3 Com260 board policy.

[PcdsFixedAtBuild.common]
  # Part of the multi-board I2C inventory; selected by the SKU slave mask.
  gSpacemitTokenSpaceGuid.PcdI2cSlaveConfig.Data[3].BusNumber|0
  gSpacemitTokenSpaceGuid.PcdI2cSlaveConfig.Data[3].SlaveAddress|0x25

[PcdsDynamicDefault.common.COM260]
  gSpacemitK3TokenSpaceGuid.PcdEspiModeEnable|FALSE
  gSpacemitK3TokenSpaceGuid.PcdEspiKbcEnable|FALSE
  gSpacemitK3TokenSpaceGuid.PcdUfsEnable|TRUE
  # com260: activate GMAC1 only (bit 1)
  gSpacemitK3TokenSpaceGuid.PcdGmacUseMask|0x02
  # com260: enable controllers 0,1,4  (PortA + PortB + USB2)
  gSpacemitK3TokenSpaceGuid.PcdUsbHostEnableMask|0x13
  # com260: no HS-only limit
  gSpacemitK3TokenSpaceGuid.PcdUsbHostHsOnlyMask|0x00
  # com260: enable SW TypeC orientation override (FUSB301 controls mux)
  gSpacemitK3TokenSpaceGuid.PcdUsbTypeCSwOverrideEnable|TRUE
  # COM260 enables Ports A, D and E (bits 0,3,4).
  gSpacemitK3TokenSpaceGuid.PcdPcieHostEnableMask|0x19
  gSpacemitK3TokenSpaceGuid.PcdPciePortABDetectGpio|0xFFFFFFFF
  gSpacemitK3TokenSpaceGuid.PcdPciePortABDetectActiveLevel|1
  # com260: set pin to default Voltage(3.3v)
  gSpacemitK3TokenSpaceGuid.PcdPcieHostPinState|"default"

!if $(ACPI_ENABLE) == TRUE
  gSpacemitTokenSpaceGuid.PcdAcpiWorkerTableFiles|{ 0x02, 0x00, 0xE6, 0x45, 0x78, 0x25, 0x41, 0xAF, 0xD4, 0x4E, 0x90, 0x1C, 0x24, 0x35, 0x15, 0x95, 0xDB, 0xE3, 0x6D, 0x09, 0xBF, 0x88, 0xC3, 0xE9, 0xB0, 0x4F, 0xB1, 0xBA, 0x70, 0xAC, 0xEE, 0xEC, 0xBF, 0x04 }
!endif

  # LCD configuration: DP@pingroup2, algin data size with UINT32
  # EDK2 does NOT support field-access syntax overlay; therefore, use a flat structure.
  gSpacemitTokenSpaceGuid.PcdDisplayConnectorsPriority|{ 1, 0, 0, 0, 4, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0 }

  # enable SDCRAD support
  gSpacemitTokenSpaceGuid.PcdSdCardIsEnabled|TRUE
  gSpacemitTokenSpaceGuid.PcdSdCardDetectGpioPin|4
  gSpacemitTokenSpaceGuid.PcdSdCardDetectActive|TRUE

  gSpacemitK3TokenSpaceGuid.PcdCtf2301Enable|TRUE

  # FUSB301 Type-C controller (i2c0 on this board)
  gSpacemitTokenSpaceGuid.PcdFusb301IsEnabled|TRUE
  gSpacemitTokenSpaceGuid.PcdFusb301I2cAddress|0x25

  # I2C config enable mask: Data[1]=i2c2, Data[2]=i2c6, Data[3]=i2c0
  # COM260 uses i2c0(FUSB301) + i2c2(EEPROM) + i2c6(CTF2301) = bit1|bit2|bit3 = 0x0E
  gSpacemitTokenSpaceGuid.PcdI2cConfigEnableMask|0x0E
  gSpacemitTokenSpaceGuid.PcdI2cSlaveEnableMask|0x0E
