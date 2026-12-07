/** @file
  COM260 thermal zones.  This board has no embedded controller: the CTF2301
  on I2C6 measures the board and drives the fan, so OSPM requests a fan
  setting through _FSL and the firmware programs the CTF2301 over I2C.

  The zone set and trip temperatures follow the board description in
  arch/riscv/boot/dts/spacemit/k3_com260.dtsi: sensors 0/2/3/4/5/6/7 are
  exposed and only cluster0 has a cooling map, which drives the fan.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

//
// CTF2301 PWM_VALUE counts PWM steps out of 2 * PWM_FREQ_CODE; the driver's
// default code 0x17 makes full speed 0x2E.  The region sits next to the
// devices on the bus so that _REG reports the OS serial bus handler.
//
Scope (\_SB.I2C6)
{
    Name (GSBA, Zero)

    Method (_REG, 2, NotSerialized)
    {
        If (LEqual (Arg0, 0x09)) { Store (Arg1, GSBA) }
    }

    // SMBus Write Byte Data: the region base is the register address.
    OperationRegion (CTFP, GenericSerialBus, 0x4C, One)
    Field (CTFP, BufferAcc, NoLock, Preserve)
    {
        Connection (I2cSerialBusV2 (
            0x4C, ControllerInitiated, K3_I2C_BUS_FREQUENCY,
            AddressingMode7Bit, "\\_SB.I2C6",
            0x00, ResourceConsumer,
            )),
        AccessAs (BufferAcc, AttribByte),
        PWMR, 8
    }

    // Serial bus transfers carry a status byte and a length before the data.
    Name (PBUF, Buffer (0x03) { 0x00, One, 0x00 })

    Method (FSPW, 1, Serialized)
    {
        If (LEqual (GSBA, Zero)) { Return (Zero) }
        Store (Arg0, Index (PBUF, 0x02))
        Store (PBUF, PWMR)
        Return (One)
    }
}

Scope (\_SB)
{
    Device (TSEN)
    {
        Name (_HID, "PRP0001")
        Name (_UID, "TSEN")
        Name (_STA, 0x0F)

        // APBC_TSEN_CLK_RST holds the reset in bit 2.  ClockManager models the
        // bus and function gates (bits 0 and 1) as the TSNB and TSNF power
        // resources and the clock framework turns them on by itself, so this
        // only releases the reset, which nothing else drives: the block reads
        // back as zeros while it is held and every temperature read fails.
        // _INI runs before the driver probes, so the first sample already sees
        // the block out of reset; use ClockManager's register and mutex rather
        // than declaring the register a second time.
        Method (_INI, 0, Serialized)
        {
            Acquire (\_SB.CCU0.CKMX, 0xFFFF)
            And (\_SB.CCU0.APBC.REGS.R00R, 0xFFFFFFFB, \_SB.CCU0.APBC.REGS.R00R)
            Sleep (1)
            Release (\_SB.CCU0.CKMX)
        }

        Name (_CRS, ResourceTemplate ()
        {
            Memory32Fixed (ReadWrite, 0xD4018000, 0x100)
        })
        Method (_PR0, 0, Serialized) {
            Return (\_SB.CCU0.CKPR ("TSEN"))
        }

        Name (_DSD, Package ()
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package ()
            {
                Package () { "compatible", "spacemit,k3-tsensor" },
                // Every sensor the board description uses, minus channel 1.
                Package () { "spacemit,thermal-zone-mask", 0xFD },
                Package () { "sensor_range", Package () { Zero, 7 } },
                Package () { "tsensor_map", Package () { 1, 0, 1, 1, 1, 1, 1, 1 } },
                Package () { "temperature_offset", 274 },
                Package () { "spacemit,trim-primary", Package () { \_SB.EFU7 } },
                Package () { "spacemit,trim-fallback", Package () { \_SB.EFU0 } }
            }
        })

        // K3-private read-only temperature ABI, implemented by k3-thermal.c.
        // Channel n lives at 8 + n * 8; channel 1 is not wired on this board.
        OperationRegion (TSIO, 0x80, Zero, 0x48)
        Field (TSIO, DWordAcc, NoLock, Preserve) { ABIV, 32 }
        Field (TSIO, QWordAcc, NoLock, Preserve)
        {
            Offset (0x08),
            TM00, 64,
            Offset (0x18),
            TM02, 64,
            TM03, 64,
            TM04, 64,
            TM05, 64,
            TM06, 64,
            Offset (0x40),
            TM07, 64
        }
        Name (OPAV, Zero)
        Name (RDY0, Zero)

        Method (_REG, 2, NotSerialized)
        {
            If (LEqual (Arg0, 0x80)) { Store (Arg1, OPAV) }
        }

        // 0 = not ready, 1 = ready.  Without an EC there is no hand-off to
        // wait for: the OS sampling handler being connected is readiness.
        Method (TRDY, 1, Serialized)
        {
            If (LEqual (Arg0, Zero)) {
                Store (Zero, RDY0)
                Return (Zero)
            }
            If (LNot (OPAV)) { Return (Zero) }
            Store (One, RDY0)
            Return (One)
        }

        Method (RDTM, 1, Serialized)
        {
            If (LNotEqual (ABIV, One)) { Return (0xFFFFFFFF) }
            Switch (ToInteger (Arg0)) {
                Case (Zero) { Store (TM00, Local0) }
                Case (2) { Store (TM02, Local0) }
                Case (3) { Store (TM03, Local0) }
                Case (4) { Store (TM04, Local0) }
                Case (5) { Store (TM05, Local0) }
                Case (6) { Store (TM06, Local0) }
                Case (7) { Store (TM07, Local0) }
                Default { Return (0xFFFFFFFF) }
            }
            Return (And (Local0, 0xFFFFFFFF))
        }

        // A standard container gates fan and zones as one sampling lifetime.
        Device (TZON)
        {
            Name (_HID, "ACPI0004")
            Name (_UID, "K3 thermal")
            Method (_STA, 0, NotSerialized)
            {
                If (LAnd (RDY0, OPAV)) { Return (0x0F) }
                Return (Zero)
            }
        }
    }
}

Scope (\_SB.TSEN)
{
    // The control values are the ctf2301 cooling device states from the
    // cooling maps in k3_com260.dtsi, transcribed unchanged so the two
    // descriptions agree: 11/44 at 35 C, 55/66 at 40 C, 83/105 at 50 C,
    // 144/166 at 60 C and 210 at 70 C.  A cooling map drives the fan from a
    // lower to an upper state, and step_wise settles on the upper one, so
    // those are the states a band reaches at steady state and the values
    // _FSL applies.  The first entry is the off state: _FST must always
    // report a control value that appears here, because OSPM matches it to
    // find the current state.
    Name (FPS0, Package ()
    {
        Zero,
        Package () { Zero, Zero, Zero, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 44, One, 44, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 66, 2, 66, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 105, 3, 105, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 166, 4, 166, 0xFFFFFFFF, 0xFFFFFFFF },
        Package () { 210, 5, 210, 0xFFFFFFFF, 0xFFFFFFFF }
    })
}

Scope (\_SB.TSEN.TZON)
{
    Device (FAN0)
    {
        Name (_HID, EISAID ("PNP0C0B"))
        Name (_UID, Zero)

        // Discrete levels, not fine grain control: _FST then reports a
        // control value _FPS names, and max_state (5) matches the number of
        // steps in the cooling maps instead of splitting 100 percent into
        // 9 percent steps.
        Method (_FIF, 0, NotSerialized)
        {
            Return (Package () { Zero, Zero, Zero, Zero })
        }

        Method (_FPS, 0, NotSerialized) { Return (\_SB.TSEN.FPS0) }

        // The chip reports no control value, and its driver starts the fan
        // at full speed during probe, so report full speed until _FSL runs.
        Name (CTRL, 210)
        Name (REM0, Zero)
        Name (FSTP, Package () { Zero, 210, 0xFFFFFFFF })

        Method (_FST, 0, Serialized)
        {
            Store (CTRL, Index (FSTP, One))
            Return (FSTP)
        }

        // _FSL receives a state.  The state actually applied comes from the
        // measured temperature instead of from Arg0: ACPI gives the kernel
        // no state range per trip, so every _ALx binding gets
        // lower=0/upper=max_state, all five trips become equivalent and
        // step_wise walks the shared fan to full speed one step per polling
        // cycle for as long as any trip is exceeded.  Reading the band here
        // reproduces the cooling maps in k3_com260.dtsi and makes the
        // request idempotent, so the ratchet cannot run away.  The chip's
        // driver maps a state to its PWM register as state * 0x17 * 2 / 255,
        // so the same arithmetic is applied here.

        Method (_FSL, 1, Serialized)
        {
            If (LGreater (Arg0, 210)) { Return (Zero) }

            Store (\_SB.TSEN.RDTM (4), Local0)

            // 0xFFFFFFFF means the sampler is not connected yet.  There is
            // no temperature to derive a band from, and CTRL must stay a
            // value _FPS names, so leave the fan as it is.
            If (LEqual (Local0, 0xFFFFFFFF)) { Return (Zero) }

            If (LGreaterEqual (Local0, 3432)) { Store (210, Local1) }
            ElseIf (LGreaterEqual (Local0, 3332)) { Store (166, Local1) }
            ElseIf (LGreaterEqual (Local0, 3232)) { Store (105, Local1) }
            ElseIf (LGreaterEqual (Local0, 3132)) { Store (66, Local1) }
            ElseIf (LGreaterEqual (Local0, 3082)) { Store (44, Local1) }
            Else { Store (Zero, Local1) }

            // ctf2301_update_pwm(): clamp, then state * freq_code * 2 / 255
            // with the default PWM_FREQ_CODE 0x17.  Divide stores the
            // quotient into its fourth operand, so the remainder needs a
            // named target.
            Multiply (Local1, 0x2E, Local2)
            Divide (Local2, 255, REM0, Local2)

            If (\_SB.I2C6.FSPW (Local2)) { Store (Local1, CTRL) }
            Return (Zero)
        }
    }

    // Thermal_top: the board only gives this zone a passive trip and no
    // cooling map, so it just reports the sensor.  ACPI still needs one trip
    // to register a zone, so it carries the platform critical limit.
    ThermalZone (TZ00)
    {
        Name (_TZP, 10)
        Method (_TMP, 0, NotSerialized) { Return (\_SB.TSEN.RDTM (0)) }
        Name (_CRT, 3882)
    }

    // Thermal_vpu: same as thermal_top.
    ThermalZone (TZ02)
    {
        Name (_TZP, 10)
        Method (_TMP, 0, NotSerialized) { Return (\_SB.TSEN.RDTM (2)) }
        Name (_CRT, 3882)
    }

    // Thermal_gpu: 115 degree critical trip; the GPU throttles itself through
    // its devfreq driver rather than an ACPI cooling device.
    ThermalZone (TZ03)
    {
        Name (_TZP, 10)
        Method (_TMP, 0, NotSerialized) { Return (\_SB.TSEN.RDTM (3)) }
        Name (_CRT, 3882)
    }

    // Thermal_cluster0: the only zone with a cooling map, highest trip first.
    // The trips are the step boundaries of the fan curve in k3_com260.dtsi,
    // 35/40/50/60/70 degrees C, so crossing one re-runs _FSL and picks up
    // the new level.  _FSL derives the level from the temperature, so the
    // step_wise ratchet only decides when to refresh it.
    ThermalZone (TZ04)
    {
        Name (_TZP, 10)
        Method (_TMP, 0, NotSerialized) { Return (\_SB.TSEN.RDTM (4)) }
        Name (_AC0, 3432)
        Name (_AL0, Package () { FAN0 })
        Name (_AC1, 3332)
        Name (_AL1, Package () { FAN0 })
        Name (_AC2, 3232)
        Name (_AL2, Package () { FAN0 })
        Name (_AC3, 3132)
        Name (_AL3, Package () { FAN0 })
        Name (_AC4, 3082)
        Name (_AL4, Package () { FAN0 })
    }

    // Thermal_cluster1: the board throttles cpu_0..cpu_7 in four steps from
    // 85 C, so a passive trip at 85 C reproduces thermal_cluster1_trip0.
    // _PSL lists every CPU, not just the eight this sensor covers: OSPM gives
    // the package one throttling step (processor_thermal.c keeps it per
    // physical package, and every hart here reports package 0), so TZ05 and
    // TZ06 drive the same knob and a narrow list would let one zone clear the
    // other's reduction.  Listing all of them makes each zone able to ask for
    // the reduction, and OSPM applies the largest request per device, so
    // neither can undo the other.
    ThermalZone (TZ05)
    {
        Name (_TZP, 10)
        Method (_TMP, 0, NotSerialized) { Return (\_SB.TSEN.RDTM (5)) }
        Name (_PSV, 3582)
        Name (_PSL, Package () {
            \_SB.CL00.CP00, \_SB.CL00.CP01, \_SB.CL00.CP02, \_SB.CL00.CP03,
            \_SB.CL01.CP04, \_SB.CL01.CP05, \_SB.CL01.CP06, \_SB.CL01.CP07
            // Cpu.asl only declares CL02/CL03 when the A100 harts exist.
#if FixedPcdGet32 (PcdA100HartCount) > 0
            , \_SB.CL02.CP08, \_SB.CL02.CP09, \_SB.CL02.CP10, \_SB.CL02.CP11
            , \_SB.CL03.CP12, \_SB.CL03.CP13, \_SB.CL03.CP14, \_SB.CL03.CP15
#endif
        })
        // OSPM drops a passive trip unless _TC1, _TC2 and _TSP are present.
        // The board description has no equivalent.  With _TC1 2 and _TC2 0 the
        // ACPI tendency is the sign of the temperature change, the same trend
        // the board DT's step_wise governor acts on.  Both _TZP and _TSP are
        // in tenths of a second and the thermal core refuses a zone whose
        // passive poll is slower than its normal poll, so _TSP must stay at or
        // below _TZP; 3 (300 ms) is the closest legal value to the board DT's
        // 250 ms passive interval.
        Name (_TC1, 2)
        Name (_TC2, 0)
        Name (_TSP, 3)
        Name (_CRT, 3882)
    }

    // Thermal_cluster2: the RISCV AI cores, same sensors side.  The board
    // throttles cpu_8..cpu_15 from 85 C as well, and _PSL carries every CPU
    // for the reason given in TZ05.
    ThermalZone (TZ06)
    {
        Name (_TZP, 10)
        Method (_TMP, 0, NotSerialized) { Return (\_SB.TSEN.RDTM (6)) }
        Name (_PSV, 3582)
        Name (_PSL, Package () {
            \_SB.CL00.CP00, \_SB.CL00.CP01, \_SB.CL00.CP02, \_SB.CL00.CP03,
            \_SB.CL01.CP04, \_SB.CL01.CP05, \_SB.CL01.CP06, \_SB.CL01.CP07
            // Cpu.asl only declares CL02/CL03 when the A100 harts exist.
#if FixedPcdGet32 (PcdA100HartCount) > 0
            , \_SB.CL02.CP08, \_SB.CL02.CP09, \_SB.CL02.CP10, \_SB.CL02.CP11
            , \_SB.CL03.CP12, \_SB.CL03.CP13, \_SB.CL03.CP14, \_SB.CL03.CP15
#endif
        })
        Name (_TC1, 2)
        Name (_TC2, 0)
        Name (_TSP, 3)
        Name (_CRT, 3882)
    }

    // Thermal_cluster3: same as thermal_top.
    ThermalZone (TZ07)
    {
        Name (_TZP, 10)
        Method (_TMP, 0, NotSerialized) { Return (\_SB.TSEN.RDTM (7)) }
        Name (_CRT, 3882)
    }
}
