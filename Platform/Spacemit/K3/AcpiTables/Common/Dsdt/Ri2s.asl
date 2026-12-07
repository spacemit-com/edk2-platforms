/** @file
  K3 RCPU RI2S controller instances for ACPI.

  RIS3 (RCPU I2S3, UID=3) is the active instance for DP1 audio (Pico, COM260).
  RIS2 (RCPU I2S2, UID=2) is reserved for DP0 and not instantiated here.

  Device names are 4 characters (ASL NameSeg limit). The corresponding DTS
  nodes are named ri2s2/ri2s3; the ACPI _UID distinguishes instances.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB)
{
    K3_RI2S3 ()
}
