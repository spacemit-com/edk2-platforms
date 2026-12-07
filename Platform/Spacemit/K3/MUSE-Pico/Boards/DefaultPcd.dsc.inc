# SPDX-License-Identifier: BSD-2-Clause-Patent
# SKU 0 remains the fallback when DTB/model is missing or unrecognized.
# It must not select Pico-specific devices or board ACPI tables.
# Named board SKUs inherit the former Pico defaults through PICO_ITX.

[PcdsDynamicDefault.common.DEFAULT]
  gSpacemitK3TokenSpaceGuid.PcdEspiModeEnable|FALSE
  gSpacemitK3TokenSpaceGuid.PcdEspiKbcEnable|FALSE
  gSpacemitK3TokenSpaceGuid.PcdUfsEnable|FALSE
  gSpacemitK3TokenSpaceGuid.PcdGmacUseMask|0x00
  gSpacemitK3TokenSpaceGuid.PcdUsbHostEnableMask|0x00
  gSpacemitK3TokenSpaceGuid.PcdUsbHostHsOnlyMask|0x00
  gSpacemitK3TokenSpaceGuid.PcdPcieHostEnableMask|0x00
  gSpacemitK3TokenSpaceGuid.PcdPciePortABDetectGpio|0xFFFFFFFF
  # Retain the legacy "lowvoltage" buffer capacity for every SKU delta.
  gSpacemitK3TokenSpaceGuid.PcdPcieHostPinState|""|VOID*|11
  gSpacemitTokenSpaceGuid.PcdI2cConfigEnableMask|0x00
  gSpacemitTokenSpaceGuid.PcdI2cSlaveEnableMask|0x00
  gSpacemitTokenSpaceGuid.PcdFusb301IsEnabled|FALSE
  gSpacemitK3TokenSpaceGuid.PcdCtf2301Enable|FALSE
  gSpacemitTokenSpaceGuid.PcdSdCardIsEnabled|FALSE
  gSpacemitTokenSpaceGuid.PcdSdioIsEnabled|FALSE
  gSpacemitTokenSpaceGuid.PcdEmmcIsEnabled|FALSE
  gSpacemitTokenSpaceGuid.PcdDisplayConnectorsPriority|{0x0}
!if $(ACPI_ENABLE) == TRUE
  # Common ACPI tables only; no Pico DSDT/MCFG selection.
  gSpacemitTokenSpaceGuid.PcdAcpiWorkerTableFiles|{ 0x01, 0x00, 0xE6, 0x45, 0x78, 0x25, 0x41, 0xAF, 0xD4, 0x4E, 0x90, 0x1C, 0x24, 0x35, 0x15, 0x95, 0xDB, 0xE3 }
!endif
