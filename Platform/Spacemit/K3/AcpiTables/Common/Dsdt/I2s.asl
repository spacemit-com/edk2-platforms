/** @file
  K3 AP I2S instance declarations.

  I2S1 is declared by K3_I2S1() in I2sController.asl, which also carries the
  AP _DSM body; I2sController.asl must therefore be included before this
  file.

  I2S0/2/3/4/5 have a per-instance I2S_SYSCLK_CTRL selector and DDN and
  also consume the shared ISCCR1 clock.  Do not instantiate these devices
  until the platform supplies shared-clock ownership arbitration.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB)
{
    /* Shared ISCCR1 ownership is not safe for multiple live instances. */
    K3_I2S1 ()
}
