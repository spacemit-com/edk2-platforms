/** @file
  K3 PCI Express root bridge definitions.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#define K3_PCI_OSC()                                                          \
    Name (SUPP, 0)                                                            \
    Name (CTRL, 0)                                                            \
    Method (_OSC, 4, NotSerialized)                                          \
    {                                                                         \
        CreateDWordField (Arg3, 0, CDW1)                                     \
        If ((Arg0 == ToUUID ("33DB4D5B-1FF7-401C-9657-7441C03DD766")))        \
        {                                                                     \
            CreateDWordField (Arg3, 4, CDW2)                                 \
            CreateDWordField (Arg3, 8, CDW3)                                 \
            SUPP = CDW2                                                       \
            CTRL = CDW3                                                       \
            CTRL &= 0x1F                                                      \
            If ((Arg1 != 1))                                                  \
            {                                                                 \
                CDW1 |= 0x08                                                  \
            }                                                                 \
            If ((CDW3 != CTRL))                                               \
            {                                                                 \
                CDW1 |= 0x10                                                  \
            }                                                                 \
            CDW3 = CTRL                                                       \
            Return (Arg3)                                                     \
        }                                                                     \
        Else                                                                  \
        {                                                                     \
            CDW1 |= 0x04                                                      \
            Return (Arg3)                                                     \
        }                                                                     \
    }

#define K3_PCIE_ROOT_BRIDGE(PciName, DbiName, ClockId, Segment, ConfigBase, ConfigLimit, IoBase, IoLimit, IoTranslation, MemBase, MemLimit, MemTranslation, MemLength, PMemBase, PMemLimit, PMemLength, DbiBase, DbiLimit, AppBase, PhyAhbBase) \
    Device (PciName)                                                         \
    {                                                                         \
        Name (_HID, "PNP0A08")                                               \
        Name (_CID, "PNP0A03")                                               \
        Name (_UID, Segment)                                                 \
        Name (_SEG, Segment)                                                 \
        Name (_BBN, 0x00)                                                    \
        Name (_CCA, 0)                                                       \
        Method (_PR0, 0, Serialized)                                         \
        {                                                                     \
            Return (\_SB.CCU0.CKPR (ClockId))                                 \
        }                                                                     \
        Method (_STA, 0, NotSerialized)                                      \
        {                                                                     \
            Return (0x0F)                                                     \
        }                                                                     \
        Name (_CRS, ResourceTemplate ()                                      \
        {                                                                     \
            WordBusNumber (                                                   \
                ResourceProducer, MinFixed, MaxFixed, PosDecode,              \
                0x0, 0x00, 0xFF, 0x00, 0x100                                 \
                )                                                             \
            QWordIO (                                                         \
                ResourceProducer, MinFixed, MaxFixed, PosDecode, EntireRange, \
                0x0, IoBase, IoLimit, IoTranslation, 0x1000,                 \
                ,,, TypeTranslation, DenseTranslation                        \
                )                                                             \
            QWordMemory (                                                     \
                ResourceProducer, PosDecode, MinFixed, MaxFixed,              \
                NonCacheable, ReadWrite,                                      \
                0x0, MemBase, MemLimit, MemTranslation, MemLength             \
                )                                                             \
            QWordMemory (                                                     \
                ResourceProducer, PosDecode, MinFixed, MaxFixed,              \
                Prefetchable, ReadWrite,                                      \
                0x0, PMemBase, PMemLimit, 0x0, PMemLength                     \
                )                                                             \
        })                                                                    \
        K3_PCI_OSC ()                                                         \
        Device (RP00)                                                        \
        {                                                                     \
            Name (_ADR, Zero)                                                \
            OperationRegion (APRG, SystemMemory, AppBase, 0x08)               \
            Field (APRG, DWordAcc, NoLock, Preserve)                          \
            {                                                                 \
                CRST, 32,                                                     \
                CLGC, 32                                                      \
            }                                                                 \
            OperationRegion (AHBR, SystemMemory, PhyAhbBase, 0x1C)            \
            Field (AHBR, DWordAcc, NoLock, Preserve)                          \
            {                                                                 \
                IRQE, 32,                                                     \
                LSTS, 32,                                                     \
                ISTS, 32,                                                     \
                Offset (0x10),                                                \
                MSTS, 32,                                                     \
                IMSK, 32,                                                     \
                ASTS, 32                                                      \
            }                                                                 \
            OperationRegion (DBIR, SystemMemory, (DbiBase + 0x44), 0x04)      \
            Field (DBIR, DWordAcc, NoLock, Preserve)                          \
            {                                                                 \
                PMCS, 32                                                      \
            }                                                                 \
            Name (RPSD, Zero)                                                 \
            Name (LKUP, Zero)                                                 \
            Name (SINT, 0x00000800)                                           \
            PowerResource (RPPR, 0, 4)                                        \
            {                                                                 \
                Method (_STA, 0, Serialized)                                  \
                {                                                             \
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)                          \
                    Local0 = CRST                                             \
                    Release (\_SB.CCU0.CKMX)                                  \
                    If (LEqual (And (Local0, 0x7F), 0x7F))                    \
                    {                                                         \
                        If (LEqual (And (CLGC, 0x03000000), 0x03000000))      \
                        {                                                     \
                            Return (One)                                      \
                        }                                                     \
                    }                                                         \
                    Return (Zero)                                             \
                }                                                             \
                Method (_OFF, 0, Serialized)                                  \
                {                                                             \
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)                          \
                    Local0 = CRST                                             \
                    Release (\_SB.CCU0.CKMX)                                  \
                    If (LNotEqual (And (Local0, 0x3F), 0x3F))                 \
                    {                                                         \
                        Return ()                                             \
                    }                                                         \
                    LKUP = Zero                                               \
                    Local1 = LSTS                                             \
                    If (LEqual (And (Local1, 0x1002), 0x1002))                \
                    {                                                         \
                        Local2 = And (ShiftRight (Local1, 6), 0x3F)           \
                        If (LOr (LLess (Local2, 0x15), LGreaterEqual (Local2, 0x20))) \
                        {                                                     \
                            LKUP = One                                        \
                        }                                                     \
                    }                                                         \
                    SINT = IMSK                                               \
                    And (IRQE, 0xFFFFFFFE, IRQE)                              \
                    IMSK = Zero                                               \
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)                          \
                    And (CRST, 0xFFFFFFBF, CRST)                              \
                    Release (\_SB.CCU0.CKMX)                                  \
                    And (Or (CLGC, 0x81000000), 0xFDFFFFFF, CLGC)             \
                    RPSD = One                                                \
                }                                                             \
                Method (_ON, 0, Serialized)                                   \
                {                                                             \
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)                          \
                    Local0 = CRST                                             \
                    Release (\_SB.CCU0.CKMX)                                  \
                    If (LNotEqual (And (Local0, 0x3F), 0x3F))                 \
                    {                                                         \
                        Return ()                                             \
                    }                                                         \
                    If (LEqual (RPSD, Zero))                                  \
                    {                                                         \
                        If (LEqual (And (Local0, 0x40), 0x40))                \
                        {                                                     \
                            If (LEqual (And (CLGC, 0x03000000), 0x03000000))  \
                            {                                                 \
                                Return ()                                     \
                            }                                                 \
                        }                                                     \
                    }                                                         \
                    RPSD = Zero                                               \
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)                          \
                    And (CRST, 0xFFFFFFBF, CRST)                              \
                    Release (\_SB.CCU0.CKMX)                                  \
                    And (Or (CLGC, 0x81000000), 0xFDFFFFFF, CLGC)             \
                    And (PMCS, 0xFFFFFFFC, PMCS)                              \
                    If (LEqual (LKUP, One))                                   \
                    {                                                         \
                        If (LNotEqual (And (LSTS, 0x1002), Zero))             \
                        {                                                     \
                            Acquire (\_SB.CCU0.CKMX, 0xFFFF)                  \
                            Or (CRST, 0x00000040, CRST)                       \
                            Release (\_SB.CCU0.CKMX)                          \
                            Local1 = 50                                       \
                            While (LGreater (Local1, Zero))                   \
                            {                                                 \
                                If (LEqual (And (LSTS, 0x1002), Zero))        \
                                {                                             \
                                    Break                                     \
                                }                                             \
                                Sleep (1)                                     \
                                Decrement (Local1)                            \
                            }                                                 \
                            Acquire (\_SB.CCU0.CKMX, 0xFFFF)                  \
                            And (CRST, 0xFFFFFFBF, CRST)                      \
                            Release (\_SB.CCU0.CKMX)                          \
                        }                                                     \
                        Sleep (100)                                           \
                    }                                                         \
                    Or (CLGC, 0x83000000, CLGC)                               \
                    Local1 = ISTS                                             \
                    If (LNotEqual (Local1, Zero))                             \
                    {                                                         \
                        ISTS = Local1                                         \
                    }                                                         \
                    Local1 = MSTS                                             \
                    If (LNotEqual (Local1, Zero))                             \
                    {                                                         \
                        MSTS = Local1                                         \
                    }                                                         \
                    Local1 = ASTS                                             \
                    If (LNotEqual (Local1, Zero))                             \
                    {                                                         \
                        ASTS = Local1                                         \
                    }                                                         \
                    Or (Or (IMSK, SINT), 0x00000800, IMSK)                    \
                    Or (IRQE, 0x00000001, IRQE)                               \
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)                          \
                    Or (And (CRST, 0x3FFFFFFF), 0x00000240, CRST)             \
                    Release (\_SB.CCU0.CKMX)                                  \
                    If (LEqual (LKUP, Zero))                                  \
                    {                                                         \
                        Return ()                                             \
                    }                                                         \
                    Local1 = 100                                              \
                    While (LGreater (Local1, Zero))                           \
                    {                                                         \
                        If (LEqual (And (LSTS, 0x1FC2), 0x1442))              \
                        {                                                     \
                            Sleep (100)                                       \
                            Return ()                                         \
                        }                                                     \
                        Sleep (10)                                            \
                        Decrement (Local1)                                    \
                    }                                                         \
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)                          \
                    And (CRST, 0xFFFFFFBF, CRST)                              \
                    Release (\_SB.CCU0.CKMX)                                  \
                    And (Or (CLGC, 0x81000000), 0xFDFFFFFF, CLGC)             \
                    Sleep (100)                                               \
                    Or (CLGC, 0x83000000, CLGC)                               \
                    Sleep (150)                                               \
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)                          \
                    Or (And (CRST, 0x3FFFFFFF), 0x00000240, CRST)             \
                    Release (\_SB.CCU0.CKMX)                                  \
                    Local1 = 100                                              \
                    While (LGreater (Local1, Zero))                           \
                    {                                                         \
                        If (LEqual (And (LSTS, 0x1FC2), 0x1442))              \
                        {                                                     \
                            Sleep (100)                                       \
                            Return ()                                         \
                        }                                                     \
                        Sleep (10)                                            \
                        Decrement (Local1)                                    \
                    }                                                         \
                }                                                             \
            }                                                                 \
            Name (_PR0, Package () { RPPR })                                  \
            Name (_PR3, Package () { RPPR })                                  \
        }                                                                     \
        Device (RES0)                                                        \
        {                                                                     \
            Name (_HID, "PNP0C02")                                           \
            Name (_CRS, ResourceTemplate ()                                  \
            {                                                                 \
                QWordMemory (                                                 \
                    ResourceProducer, PosDecode, MinFixed, MaxFixed,          \
                    NonCacheable, ReadWrite,                                  \
                    0x0, ConfigBase, ConfigLimit, 0x0, 0x10000000             \
                    )                                                         \
            })                                                                \
        }                                                                     \
    }                                                                         \
    Device (DbiName)                                                         \
    {                                                                         \
        Name (_HID, "AMZN0001")                                              \
        Name (_CID, "PNP0C02")                                               \
        Name (_UID, Segment)                                                 \
        Name (_CRS, ResourceTemplate ()                                      \
        {                                                                     \
            QWordMemory (                                                     \
                ResourceProducer, PosDecode, MinFixed, MaxFixed,              \
                NonCacheable, ReadWrite,                                      \
                0x0, DbiBase, DbiLimit, 0x0, 0x1000                           \
                )                                                             \
        })                                                                    \
    }

#define K3_PCIE_PORT0()                                                      \
    K3_PCIE_ROOT_BRIDGE (                                                     \
        PCI0, DBI0, "PCI0", 0,                                               \
        0x1100000000, 0x110FFFFFFF,                                          \
        0x00000000, 0x00000FFF, 0x86000000,                                \
        0x10000000, 0x7FFFFFFF, 0x1100000000, 0x70000000,                    \
        0x1800000000, 0x18FFFFFFFF, 0x100000000,                             \
        0x80000000, 0x80000FFF,                                              \
        0xD42829F0, 0x82900000                                               \
        )

#define K3_PCIE_PORT1()                                                      \
    K3_PCIE_ROOT_BRIDGE (                                                     \
        PCI1, DBI1, "PCI1", 1,                                               \
        0x1180000000, 0x118FFFFFFF,                                          \
        0x00020000, 0x00020FFF, 0x0,                                       \
        0x90000000, 0xFFFFFFFF, 0x1100000000, 0x70000000,                    \
        0x1600000000, 0x16FFFFFFFF, 0x100000000,                             \
        0x80400000, 0x80400FFF,                                              \
        0xD42829D0, 0x82C00000                                               \
        )

#define K3_PCIE_PORT2()                                                      \
    K3_PCIE_ROOT_BRIDGE (                                                     \
        PCI2, DBI2, "PCI2", 2,                                               \
        0x1200000000, 0x120FFFFFFF,                                          \
        0x00030000, 0x00030FFF, 0x0,                                       \
        0x10000000, 0x7FFFFFFF, 0x1200000000, 0x70000000,                    \
        0x1500000000, 0x15FFFFFFFF, 0x100000000,                             \
        0x80800000, 0x80800FFF,                                              \
        0xD42829C8, 0x82D00000                                               \
        )

#define K3_PCIE_PORT3()                                                      \
    K3_PCIE_ROOT_BRIDGE (                                                     \
        PCI3, DBI3, "PCI3", 3,                                               \
        0x1280000000, 0x128FFFFFFF,                                          \
        0x00040000, 0x00040FFF, 0x0,                                       \
        0x90000000, 0xBFFFFFFF, 0x1200000000, 0x30000000,                    \
        0x1400000000, 0x14FFFFFFFF, 0x100000000,                             \
        0x80C00000, 0x80C00FFF,                                              \
        0xD42829E0, 0x82A00000                                               \
        )

#define K3_PCIE_PORT4()                                                      \
    K3_PCIE_ROOT_BRIDGE (                                                     \
        PCI4, DBI4, "PCI4", 4,                                               \
        0x12C0000000, 0x12CFFFFFFF,                                          \
        0x00050000, 0x00050FFF, 0x0,                                       \
        0xD0000000, 0xFFFFFFFF, 0x1200000000, 0x30000000,                    \
        0x1300000000, 0x13FFFFFFFF, 0x100000000,                             \
        0x81000000, 0x81000FFF,                                              \
        0xD42829E8, 0x82B00000                                               \
        )
