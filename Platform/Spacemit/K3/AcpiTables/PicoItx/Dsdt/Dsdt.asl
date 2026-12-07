/** @file
  Differentiated System Description Table Fields (DSDT)

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include "K3PlatformAcpi.h"

DefinitionBlock ("DsdtTable.aml", "DSDT", 2, "SPMT  ", "K3DEFLT ", EFI_ACPI_OEM_REVISION)
{
    include ("../../Common/Dsdt/Cpu.asl")
    include ("../../Common/Dsdt/Uart.asl")
    include ("../../Common/Dsdt/Aplic.asl")
    include ("../../Common/Dsdt/Gpio.asl")
    include ("../../Common/Dsdt/Tcm.asl")
    include ("../../Common/Dsdt/Efuse.asl")
    include ("../../Common/Dsdt/Pdma.asl")
    include ("../../Common/Dsdt/Adma.asl")
    include ("../../Common/Dsdt/I2sController.asl")
    include ("../../Common/Dsdt/I2s.asl")
    include ("../../Common/Dsdt/Ri2s.asl")
    include ("../../Common/Dsdt/Gpu.asl")
    include ("../../Common/Dsdt/Vpu.asl")
    include ("../../Common/Dsdt/Dpu.asl")
    include ("../../Common/Dsdt/Ufs.asl")
    include ("../../Common/Dsdt/Osc.asl")
    include ("../../Common/Dsdt/Qspi.asl")
    include ("../../Common/Dsdt/ClockManager.asl")
    include ("../../Common/Dsdt/Trace.asl")
    include ("../../Common/Dsdt/Mbox.asl")
#if ESPI_EC_ENABLE == 1
    include ("../../Common/Dsdt/Espi.asl")
    include ("../../Common/Dsdt/Ec.asl")
    include ("../../Common/Dsdt/EcMctp.asl")
    include ("../../Common/Dsdt/EcPowerStatus.asl")
    include ("../../Common/Dsdt/EcAcAdapter.asl")
    include ("../../Common/Dsdt/Thermal.asl")
    include ("../../Common/Dsdt/EcFan.asl")
    include ("../../Common/Dsdt/EcPowerButton.asl")
    include ("../../Common/Dsdt/Ged.asl")
    include ("ThermalPolicy.asl")
#endif
    include ("Pci.asl")
    include ("Usb.asl")
    include ("I2c.asl")
    include ("Gmac.asl")
    include ("Wlan.asl")
    include ("Es8326.asl")
    include ("AudioCard.asl")
}
