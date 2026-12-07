/** @file
  K3 CoreSight / RISC-V Trace (rvtrace) ACPI description.

  Describes the Spacemit K3 trace topology under _SB:
    16 encoders + 16 ATB bridges + 4 cluster funnels + main funnel + ETF + ETR.

  The CoreSight topology is expressed with the ACPI Graph _DSD property
  (UUID ab02a46b-...) using the CoreSight graph UUID (3ecbc8b6-...).

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#define ACPI_GRAPH_UUID          "ab02a46b-74c7-45a2-bd68-f7d344ef2153"
#define CORESIGHT_GRAPH_UUID     "3ecbc8b6-1d0e-4fb3-8107-e627f805c6cd"

#define ACPI_GRAPH_REV           0

#define CS_LINK_MASTER           1
#define CS_LINK_SLAVE            0

#define DSD_CS_GRAPH_BEGIN(_nports)                 \
        Package () {                                \
          1,                                        \
          ToUUID (CORESIGHT_GRAPH_UUID),            \
          _nports,

#define DSD_CS_GRAPH_END                            \
    }

#define DSD_GRAPH_BEGIN(_nports)                    \
     ToUUID (ACPI_GRAPH_UUID),                      \
     Package () {                                   \
       ACPI_GRAPH_REV,                              \
       1,                                           \
       DSD_CS_GRAPH_BEGIN(_nports)

#define DSD_GRAPH_END                               \
       DSD_CS_GRAPH_END                             \
     }

#define CS_PORT(_port, _rport, _rdev, _dir)         \
    Package () { _port, _rport, _rdev, _dir }

#define CS_INPUT_PORT(_port, _rport, _rdev)         \
    CS_PORT (_port, _rport, _rdev, CS_LINK_SLAVE)

#define CS_OUTPUT_PORT(_port, _rport, _rdev)        \
    CS_PORT (_port, _rport, _rdev, CS_LINK_MASTER)

//
// RISC-V trace encoder: one CPU, output 0 -> bridge input 0.
//
#define TRACE_ENCODER(_dev, _addr, _cpu, _bridge)                   \
    Device (_dev) {                                                 \
        Name (_HID, "RSCV0007")                                     \
        Name (_CID, "PRP0001")                                      \
        Name (_UID, #_dev)                                          \
        Name (_CRS, ResourceTemplate () {                           \
            Memory32Fixed (ReadWrite, _addr, 0x1000)                \
        })                                                          \
        Name (_DSD, Package () {                                    \
            DSD_GRAPH_BEGIN (1)                                     \
            CS_OUTPUT_PORT (0, 0, _bridge)                          \
            DSD_GRAPH_END,                                          \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),        \
            Package () {                                            \
                Package (2) { "compatible", "riscv,trace-encoder" }, \
                Package (2) { "cpus", _cpu }                        \
            }                                                       \
        })                                                          \
    }

//
// RISC-V trace ATB bridge: input 0 <- encoder, output 0 -> funnel _fport.
//
#define TRACE_BRIDGE(_dev, _addr, _cpu, _enc, _fun, _fport)         \
    Device (_dev) {                                                 \
        Name (_HID, "RSCV0007")                                     \
        Name (_CID, "PRP0001")                                      \
        Name (_UID, #_dev)                                          \
        Name (_CRS, ResourceTemplate () {                           \
            Memory32Fixed (ReadWrite, _addr, 0x1000)                \
        })                                                          \
        Name (_DSD, Package () {                                    \
            DSD_GRAPH_BEGIN (2)                                     \
            CS_INPUT_PORT (0, 0, _enc),                             \
            CS_OUTPUT_PORT (0, _fport, _fun)                        \
            DSD_GRAPH_END,                                          \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),        \
            Package () {                                            \
                Package (2) { "compatible", "riscv,trace-atbbridge" }, \
                Package (2) { "cpus", _cpu }                        \
            }                                                       \
        })                                                          \
    }

//
// RISC-V trace funnel: inputs 0..3 <- bridges, output 0 -> main funnel.
//
#define TRACE_FUNNEL(_dev, _addr, _cpu0, _cpu1, _cpu2, _cpu3, _in0, _in1, _in2, _in3, _out, _outport) \
    Device (_dev) {                                                 \
        Name (_HID, "RSCV0007")                                     \
        Name (_CID, "PRP0001")                                      \
        Name (_UID, #_dev)                                          \
        Name (_CRS, ResourceTemplate () {                           \
            Memory32Fixed (ReadWrite, _addr, 0x1000)                \
        })                                                          \
        Name (_DSD, Package () {                                    \
            DSD_GRAPH_BEGIN (5)                                     \
            CS_INPUT_PORT (0, 0, _in0),                             \
            CS_INPUT_PORT (1, 0, _in1),                             \
            CS_INPUT_PORT (2, 0, _in2),                             \
            CS_INPUT_PORT (3, 0, _in3),                             \
            CS_OUTPUT_PORT (0, _outport, _out)                      \
            DSD_GRAPH_END,                                          \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),        \
            Package () {                                            \
                Package (2) { "compatible", "riscv,trace-funnel" }, \
                Package (2) { "cpus", Package () { _cpu0, _cpu1, _cpu2, _cpu3 } }, \
                Package (2) { "riscv,timestamp-present", 1 }        \
            }                                                       \
        })                                                          \
    }

Scope (_SB)
{
    //
    // ---- Cluster 0 (CPUs 0..3) ----
    //
    TRACE_FUNNEL (FUN0, 0xd9000000,
        \_SB_.CL00.CP00, \_SB_.CL00.CP01, \_SB_.CL00.CP02, \_SB_.CL00.CP03,
        \_SB_.BRG0, \_SB_.BRG1, \_SB_.BRG2, \_SB_.BRG3,
        \_SB_.MFUN, 0)

    TRACE_ENCODER (ENC0, 0xd9002000, \_SB_.CL00.CP00, \_SB_.BRG0)
    TRACE_BRIDGE   (BRG0, 0xd9003000, \_SB_.CL00.CP00, \_SB_.ENC0, \_SB_.FUN0, 0)

    TRACE_ENCODER (ENC1, 0xd9004000, \_SB_.CL00.CP01, \_SB_.BRG1)
    TRACE_BRIDGE   (BRG1, 0xd9005000, \_SB_.CL00.CP01, \_SB_.ENC1, \_SB_.FUN0, 1)

    TRACE_ENCODER (ENC2, 0xd9006000, \_SB_.CL00.CP02, \_SB_.BRG2)
    TRACE_BRIDGE   (BRG2, 0xd9007000, \_SB_.CL00.CP02, \_SB_.ENC2, \_SB_.FUN0, 2)

    TRACE_ENCODER (ENC3, 0xd9008000, \_SB_.CL00.CP03, \_SB_.BRG3)
    TRACE_BRIDGE   (BRG3, 0xd9009000, \_SB_.CL00.CP03, \_SB_.ENC3, \_SB_.FUN0, 3)

    //
    // ---- Cluster 1 (CPUs 4..7) ----
    //
    TRACE_FUNNEL (FUN1, 0xd9010000,
        \_SB_.CL01.CP04, \_SB_.CL01.CP05, \_SB_.CL01.CP06, \_SB_.CL01.CP07,
        \_SB_.BRG4, \_SB_.BRG5, \_SB_.BRG6, \_SB_.BRG7,
        \_SB_.MFUN, 1)

    TRACE_ENCODER (ENC4, 0xd9012000, \_SB_.CL01.CP04, \_SB_.BRG4)
    TRACE_BRIDGE   (BRG4, 0xd9013000, \_SB_.CL01.CP04, \_SB_.ENC4, \_SB_.FUN1, 0)

    TRACE_ENCODER (ENC5, 0xd9014000, \_SB_.CL01.CP05, \_SB_.BRG5)
    TRACE_BRIDGE   (BRG5, 0xd9015000, \_SB_.CL01.CP05, \_SB_.ENC5, \_SB_.FUN1, 1)

    TRACE_ENCODER (ENC6, 0xd9016000, \_SB_.CL01.CP06, \_SB_.BRG6)
    TRACE_BRIDGE   (BRG6, 0xd9017000, \_SB_.CL01.CP06, \_SB_.ENC6, \_SB_.FUN1, 2)

    TRACE_ENCODER (ENC7, 0xd9018000, \_SB_.CL01.CP07, \_SB_.BRG7)
    TRACE_BRIDGE   (BRG7, 0xd9019000, \_SB_.CL01.CP07, \_SB_.ENC7, \_SB_.FUN1, 3)

    //
    // ---- Cluster 2 (CPUs 8..11) ----
    //
    TRACE_FUNNEL (FUN2, 0xd9020000,
        \_SB_.CL02.CP08, \_SB_.CL02.CP09, \_SB_.CL02.CP10, \_SB_.CL02.CP11,
        \_SB_.BRG8, \_SB_.BRG9, \_SB_.BRGA, \_SB_.BRGB,
        \_SB_.MFUN, 2)

    TRACE_ENCODER (ENC8, 0xd9022000, \_SB_.CL02.CP08, \_SB_.BRG8)
    TRACE_BRIDGE   (BRG8, 0xd9023000, \_SB_.CL02.CP08, \_SB_.ENC8, \_SB_.FUN2, 0)

    TRACE_ENCODER (ENC9, 0xd9024000, \_SB_.CL02.CP09, \_SB_.BRG9)
    TRACE_BRIDGE   (BRG9, 0xd9025000, \_SB_.CL02.CP09, \_SB_.ENC9, \_SB_.FUN2, 1)

    TRACE_ENCODER (ENCA, 0xd9026000, \_SB_.CL02.CP10, \_SB_.BRGA)
    TRACE_BRIDGE   (BRGA, 0xd9027000, \_SB_.CL02.CP10, \_SB_.ENCA, \_SB_.FUN2, 2)

    TRACE_ENCODER (ENCB, 0xd9028000, \_SB_.CL02.CP11, \_SB_.BRGB)
    TRACE_BRIDGE   (BRGB, 0xd9029000, \_SB_.CL02.CP11, \_SB_.ENCB, \_SB_.FUN2, 3)

    //
    // ---- Cluster 3 (CPUs 12..15) ----
    //
    TRACE_FUNNEL (FUN3, 0xd9030000,
        \_SB_.CL03.CP12, \_SB_.CL03.CP13, \_SB_.CL03.CP14, \_SB_.CL03.CP15,
        \_SB_.BRGC, \_SB_.BRGD, \_SB_.BRGE, \_SB_.BRGF,
        \_SB_.MFUN, 3)

    TRACE_ENCODER (ENCC, 0xd9032000, \_SB_.CL03.CP12, \_SB_.BRGC)
    TRACE_BRIDGE   (BRGC, 0xd9033000, \_SB_.CL03.CP12, \_SB_.ENCC, \_SB_.FUN3, 0)

    TRACE_ENCODER (ENCD, 0xd9034000, \_SB_.CL03.CP13, \_SB_.BRGD)
    TRACE_BRIDGE   (BRGD, 0xd9035000, \_SB_.CL03.CP13, \_SB_.ENCD, \_SB_.FUN3, 1)

    TRACE_ENCODER (ENCE, 0xd9036000, \_SB_.CL03.CP14, \_SB_.BRGE)
    TRACE_BRIDGE   (BRGE, 0xd9037000, \_SB_.CL03.CP14, \_SB_.ENCE, \_SB_.FUN3, 2)

    TRACE_ENCODER (ENCF, 0xd9038000, \_SB_.CL03.CP15, \_SB_.BRGF)
    TRACE_BRIDGE   (BRGF, 0xd9039000, \_SB_.CL03.CP15, \_SB_.ENCF, \_SB_.FUN3, 3)

    //
    // ---- Main dynamic funnel (ARM CoreSight) ----
    //
    Device (MFUN) {
        Name (_HID, "ARMHC9FF")
        Name (_CID, "ARMHC9FF")
        Name (_UID, 36)
        Name (_CRS, ResourceTemplate () {
            Memory32Fixed (ReadWrite, 0xd9042000, 0x1000)
        })
        Name (_DSD, Package () {
            DSD_GRAPH_BEGIN (5)
            CS_INPUT_PORT (0, 0, \_SB_.FUN0),
            CS_INPUT_PORT (1, 0, \_SB_.FUN1),
            CS_INPUT_PORT (2, 0, \_SB_.FUN2),
            CS_INPUT_PORT (3, 0, \_SB_.FUN3),
            CS_OUTPUT_PORT (0, 0, \_SB_.ETF0)
            DSD_GRAPH_END
        })
    }

    //
    // ---- ETF (ARM CoreSight TMC) ----
    //
    Device (ETF0) {
        Name (_HID, "ARMHC97C")
        Name (_CID, "ARMHC97C")
        Name (_UID, 37)
        Name (_CRS, ResourceTemplate () {
            Memory32Fixed (ReadWrite, 0xd9043000, 0x1000)
        })
        Name (_DSD, Package () {
            DSD_GRAPH_BEGIN (2)
            CS_INPUT_PORT (0, 0, \_SB_.MFUN),
            CS_OUTPUT_PORT (0, 0, \_SB_.ETR0)
            DSD_GRAPH_END
        })
    }

    //
    // ---- ETR (ARM CoreSight TMC) ----
    //
    Device (ETR0) {
        Name (_HID, "ARMHC501")
        Name (_CID, "ARMHC501")
        Name (_UID, 38)
        Name (_CRS, ResourceTemplate () {
            Memory32Fixed (ReadWrite, 0xd9044000, 0x1000)
        })
        Name (_DSD, Package () {
            DSD_GRAPH_BEGIN (1)
            CS_INPUT_PORT (0, 0, \_SB_.ETF0)
            DSD_GRAPH_END,

            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
            Package () {
                Package (2) { "arm,scatter-gather", 1 }
            }
        })
    }
}
