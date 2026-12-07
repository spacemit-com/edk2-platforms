# SPDX-License-Identifier: BSD-2-Clause-Patent
# K3 PicoItx board policy.

[PcdsDynamicDefault.common.PICO_ITX]
  # Legacy SMBIOS fallbacks are inherited by every existing SKU.
  # SmbiosTlvOverrideDxe overrides non-empty values at ReadyToBoot.
  gSpacemitTokenSpaceGuid.PcdSmbiosSystemManufacturer|L"SpacemiT"
  gSpacemitTokenSpaceGuid.PcdSmbiosSystemProductName|L"k3-pico-itx"
  gSpacemitTokenSpaceGuid.PcdSmbiosSystemSerialNumber|L"Unknown"
  gSpacemitTokenSpaceGuid.PcdSmbiosSystemSKU|L"MPK3"
  gSpacemitTokenSpaceGuid.PcdSmbiosSystemFamily|L"K3"
  gSpacemitTokenSpaceGuid.PcdSmbiosBaseBoardManufacturer|L"SpacemiT"
  gSpacemitTokenSpaceGuid.PcdSmbiosBaseBoardProductName|L"k3-pico-itx"
  gSpacemitTokenSpaceGuid.PcdSmbiosBaseBoardVersion|L"MPK3"
  gSpacemitTokenSpaceGuid.PcdSmbiosBaseBoardSerialNumber|L"Unknown"
  gSpacemitTokenSpaceGuid.PcdSmbiosSystemVersion|L"MPK3"
  gSpacemitTokenSpaceGuid.PcdSmbiosClassisManufacturer|L"SpacemiT"
  gSpacemitTokenSpaceGuid.PcdSmbiosClassisVersion|L"MPK3"
  gSpacemitTokenSpaceGuid.PcdSmbiosClassisAssertTag|L"MPK3"
  gSpacemitTokenSpaceGuid.PcdSmbiosBaseBoardAssertTag|L"MPK3"
  gSpacemitTokenSpaceGuid.PcdSmbiosBaseBoardChassisLocation|L"Part Component"
  gSpacemitTokenSpaceGuid.PcdSmbiosClassisSerialNumber|L"Unknown"

  gSpacemitK3TokenSpaceGuid.PcdEspiModeEnable|FALSE
  gSpacemitK3TokenSpaceGuid.PcdEspiKbcEnable|FALSE
  gSpacemitK3TokenSpaceGuid.PcdUfsEnable|TRUE
  # pico-itx / deb1: activate GMAC0 only (bit 0)
  gSpacemitK3TokenSpaceGuid.PcdGmacUseMask|0x01
  # bit 1: I2S1 active.
  gSpacemitK3TokenSpaceGuid.PcdSpacemitI2sEnableMask|0x02
  # pico-itx / deb1: enable controllers 0,1,2,3,4 (PortA + PortB/WWAN + PortC/BT + PortD + USB2)
  gSpacemitK3TokenSpaceGuid.PcdUsbHostEnableMask|0x1F
  # pico-itx / deb1: limit controllers 1,2,4 to HS (bit set = HS-only)
  gSpacemitK3TokenSpaceGuid.PcdUsbHostHsOnlyMask|0x16
  # Retimer lives on EC I2C1; primary and secondary addresses.
  gSpacemitTokenSpaceGuid.PcdEcI2cBusNumber|1
  gSpacemitTokenSpaceGuid.PcdEcI2cBusFrequency|400000
  gSpacemitTokenSpaceGuid.PcdEcI2cDeviceGuid|{GUID("e7a87c9f-c5e8-4f23-83a3-45a25ca5e6f9")}
  gSpacemitTokenSpaceGuid.PcdEcI2cSlaveAddresses|{0x13, 0x00, 0x00, 0x00, 0x29, 0x00, 0x00, 0x00}
  # PortA and PortD are the SuperSpeed ports enabled on Pico.
  gSpacemitTokenSpaceGuid.PcdUsbRetimerControllerMask|0x09
  # Pico enables Ports A, B, C and E.
  gSpacemitK3TokenSpaceGuid.PcdPcieHostEnableMask|0x17
  gSpacemitK3TokenSpaceGuid.PcdPciePortABDetectGpio|89
  gSpacemitK3TokenSpaceGuid.PcdPciePortABDetectActiveLevel|1
  # pico-itx / deb1: set pin to low Voltage(1.8v)
  gSpacemitK3TokenSpaceGuid.PcdPcieHostPinState|"lowvoltage"

!if $(ACPI_ENABLE) == TRUE
  # BaseTools does not emit SKU deltas for field-only structure assignments.
  # Use the complete packed structure: UINT16 count, Common GUID, board GUID.
  gSpacemitTokenSpaceGuid.PcdAcpiWorkerTableFiles|{ 0x02, 0x00, 0xE6, 0x45, 0x78, 0x25, 0x41, 0xAF, 0xD4, 0x4E, 0x90, 0x1C, 0x24, 0x35, 0x15, 0x95, 0xDB, 0xE3, 0x26, 0xFB, 0xDF, 0x5A, 0xB1, 0x7B, 0x77, 0x42, 0xB8, 0x3B, 0xDB, 0x7B, 0xE2, 0x69, 0x50, 0xF2 }
!endif

  # LCD configuration: eDP@pingroup0 or DP@pingroup1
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

  # I2C config enable mask: Data[0]=i2c1, Data[1]=i2c2, Data[2]=i2c6, Data[4]=i2c3
  # Pico uses i2c1(FUSB301) + i2c2(EEPROM) + i2c6(CTF2301) + i2c3(ES8326) = bit0|bit1|bit2|bit4 = 0x17
  gSpacemitTokenSpaceGuid.PcdI2cConfigEnableMask|0x17
  gSpacemitTokenSpaceGuid.PcdI2cSlaveEnableMask|0x07
