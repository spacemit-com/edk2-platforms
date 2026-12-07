/** @file
  EC MCTP host interface and PLDM firmware-update control plane.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

Scope (_SB.ESPI)
{
  // Serialize every AML access to the EC firmware-update control plane.
  // The native MCTP driver remains the sole owner of the MMBI ring pointers.
  Mutex (FWMX, 0)

  //
  // DMTF DSP0256 MCTP Host Interface using the DSP0284 MMBI/eSPI binding.
  // _CRS describes only the 64-byte MMBI capability descriptor. The ring
  // buffers are discovered through that descriptor.
  //
  Device (MHI0) {
    Name (_HID, "DMT0001")
    Name (_STR, Unicode ("MCTP_MMBI_eSPI"))
    Name (_UID, 0)
    Name (_DEP, Package () { \_SB.ESPI.EC0 })

    Name (_CRS, ResourceTemplate () {
      QWordMemory (
        ResourceConsumer,
        PosDecode,
        MinFixed,
        MaxFixed,
        NonCacheable,
        ReadWrite,
        0x0,
        0x84000000,
        0x8400003F,
        0x0,
        0x40
      )
    })

    Method (_IFT, 0, NotSerialized) {
      Return (0x0C)             // MCTP MMBI (DSP0239)
    }

    Method (_SRV, 0, NotSerialized) {
      Return (0x0130)           // MCTP Base Specification 1.3
    }

    Method (_STA, 0, NotSerialized) {
      Return (0x0F)
    }

    // Read-only mapping of the immutable capability descriptor.  Bulk
    // buffers and ownership words are deliberately not exposed to AML.
    OperationRegion (MBCD, SystemMemory, 0x84000000, 0x40)
    Field (MBCD, ByteAcc, NoLock, Preserve) {
      MBS0, 8,
      MBS1, 8,
      MBS2, 8,
      MBS3, 8,
      MBS4, 8,
      MBS5, 8
    }

    // Optional diagnostics/cancel control plane.  UUID is the stable UUIDv5
    // of "spacemit.com/k3/mctp-firmware-update-control".  Transport and
    // update operation do not depend on this vendor _DSM.
    Method (_DSM, 4, Serialized) {
      If (LNotEqual (Arg0,
          ToUUID ("b44e4a63-7174-52b9-b408-feeed87a8efd"))) {
        Return (Buffer (One) { 0x00 })
      }

      If (LEqual (Arg2, Zero)) {
        Return (Buffer (One) { 0x07 }) // functions 0, 1 and 2
      }

      If (LEqual (Arg2, One)) {
        Return (\_SB.ESPI.EC0.FWSS ())
      }

      If (LEqual (Arg2, 0x02)) {
        Return (\_SB.ESPI.EC0.FWCC ())
      }

      Return (Buffer (One) { 0x00 })
    }
  }
}

Scope (_SB.ESPI.EC0)
{
  // 0xA2-0xA8 is free between the legacy temperature and power bytes.
  // Keep 0xC0-0xEF reserved for UCSI.
  Field (ECF2, ByteAcc, NoLock, Preserve) {
    Offset (0xA2),
    FWST, 8,
    FWPG, 8,
    FWER, 8,
    FWRS, 8,
    FWGN, 8,
    FWCN, 8,
    FWVL, 8
  }

  // Return a coherent PLDM update status snapshot.  Package fields are:
  // revision, state, progress, auxiliary status, reason and generation.
  Method (FWSS, 0, Serialized) {
    If (Acquire (\_SB.ESPI.FWMX, 0xFFFF)) {
      Return (Package () { One, 0xFD, Zero, Zero, Zero, Zero })
    }
    If (LEqual (ECER, Zero)) {
      Release (\_SB.ESPI.FWMX)
      Return (Package () { One, 0xFF, Zero, Zero, Zero, Zero })
    }

    If (LNotEqual (FWVL, 0xA5)) {
      Release (\_SB.ESPI.FWMX)
      Return (Package () { One, 0xFE, Zero, Zero, Zero, Zero })
    }

    Store (FWGN, Local0)
    Store (FWST, Local1)
    Store (FWPG, Local2)
    Store (FWER, Local3)
    Store (FWRS, Local4)
    If (LOr (LNotEqual (FWVL, 0xA5),
             LNotEqual (FWGN, Local0))) {
      Release (\_SB.ESPI.FWMX)
      Return (Package () { One, 0xFE, Zero, Zero, Zero, Zero })
    }

    Store (Package () { One, Zero, Zero, Zero, Zero, Zero }, Local5)
    Store (Local1, Index (Local5, One))
    Store (Local2, Index (Local5, 0x02))
    Store (Local3, Index (Local5, 0x03))
    Store (Local4, Index (Local5, 0x04))
    Store (Local0, Index (Local5, 0x05))
    Release (\_SB.ESPI.FWMX)
    Return (Local5)
  }

  // Request cancellation through the EC OpRegion; never modify MMBI state
  // from AML.  Return one when the request was accepted.
  Method (FWCC, 0, Serialized) {
    If (Acquire (\_SB.ESPI.FWMX, 0xFFFF)) {
      Return (Zero)
    }
    If (LEqual (ECER, Zero)) {
      Release (\_SB.ESPI.FWMX)
      Return (Zero)
    }

    Store (0xA5, FWCN)
    Release (\_SB.ESPI.FWMX)
    Return (One)
  }
}
