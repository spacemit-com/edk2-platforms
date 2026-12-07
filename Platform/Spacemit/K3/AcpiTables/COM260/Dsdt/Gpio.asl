/** @file
  SpacemiT K3 COM260 GPIO configuration overrides.

  Enables the MFPR register window and pad-edge wakeup interrupt (GSI 60)
  for COM260 before including the common GPIO ACPI description.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#define K3_GPIO_WAKE_ENABLE           1

Include ("../../Common/Dsdt/Gpio.asl")
