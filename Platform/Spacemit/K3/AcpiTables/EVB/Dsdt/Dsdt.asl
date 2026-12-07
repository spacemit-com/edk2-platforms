/** @file
  K3 EVB Differentiated System Description Table.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include "K3PlatformAcpi.h"

DefinitionBlock ("DsdtTable.aml", "DSDT", 2, "SPMT  ", "K3EVB   ", EFI_ACPI_OEM_REVISION)
{
    include ("../../Common/Dsdt/Cpu.asl")
    include ("../../Common/Dsdt/ClockManager.asl")
    include ("../../Common/Dsdt/Uart.asl")
    include ("../../Common/Dsdt/Aplic.asl")
    include ("../../Common/Dsdt/Gpio.asl")
    include ("../../Common/Dsdt/Tcm.asl")
    include ("../../Common/Dsdt/Efuse.asl")
    include ("../../Common/Dsdt/Osc.asl")
    include ("../../Common/Dsdt/Ufs.asl")
    include ("../../Common/Dsdt/Qspi.asl")
    include ("../../Common/Dsdt/Trace.asl")
    include ("../../Common/Dsdt/Mbox.asl")
    include ("Pci.asl")
    include ("Uart.asl")
    include ("Usb.asl")
    include ("I2c.asl")
    include ("Gmac.asl")
    include ("Mmc.asl")
}
