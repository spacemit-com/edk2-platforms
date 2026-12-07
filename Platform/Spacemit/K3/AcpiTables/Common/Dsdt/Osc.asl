/** @file
  System-level operating system capabilities negotiation.
  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
Scope (_SB) {
  Method (_OSC, 4, Serialized) {
    CreateDWordField (Arg3, 0x00, STS0)
    CreateDWordField (Arg3, 0x04, CAP0)

    If ((Arg0 == ToUUID ("0811b06e-4a27-44f9-8d60-3cbbc22e7b48"))) {
      If (!(Arg1 == One)) {
        STS0 &= ~0x1F
        STS0 |= 0x0A
      } Else {
        If ((CAP0 & 0x100)) {
          CAP0 &= ~0x100
          STS0 &= ~0x1F
          STS0 |= 0x12
        }
      }
    } Else {
      STS0 &= ~0x1F
      STS0 |= 0x06
    }

    Return (Arg3)
  }
}
