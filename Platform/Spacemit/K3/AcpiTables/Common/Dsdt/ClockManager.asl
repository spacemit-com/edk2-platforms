/** @file
  Generated K3 clock PowerResources. Do not edit manually.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

// Mux selectors MUST remain fixed after ACPI device initialization.
// Never call these resources' _ON/_OFF directly from AML.
External (\_SB.DPWR, PowerResObj)
Scope (\_SB)
{
    Device (CCU0)
    {
        Name (_HID, "SPMT000C")
        Name (_STA, Zero)
        Mutex (CKMX, 0)

        Device (APBC)
        {
            Name (_ADR, Zero)
            Device (REGS)
            {
                Name (_ADR, Zero)
                // apbc:APBC_UART2_CLK_RST
                OperationRegion (M001, SystemMemory, 0xD4015004, 4)
                Field (M001, DWordAcc, NoLock, Preserve)
                {
                    R001, 32
                }
                // apbc:APBC_GPIO_CLK_RST
                OperationRegion (M002, SystemMemory, 0xD4015008, 4)
                Field (M002, DWordAcc, NoLock, Preserve)
                {
                    R002, 32
                }
                // apbc:APBC_TWSI0_CLK_RST
                OperationRegion (M00B, SystemMemory, 0xD401502C, 4)
                Field (M00B, DWordAcc, NoLock, Preserve)
                {
                    R00B, 32
                }
                // apbc:APBC_TWSI1_CLK_RST
                OperationRegion (M00C, SystemMemory, 0xD4015030, 4)
                Field (M00C, DWordAcc, NoLock, Preserve)
                {
                    R00C, 32
                }
                // apbc:APBC_TWSI2_CLK_RST
                OperationRegion (M00E, SystemMemory, 0xD4015038, 4)
                Field (M00E, DWordAcc, NoLock, Preserve)
                {
                    R00E, 32
                }
                // apbc:APBC_TWSI6_CLK_RST
                OperationRegion (M00O, SystemMemory, 0xD4015060, 4)
                Field (M00O, DWordAcc, NoLock, Preserve)
                {
                    R00O, 32
                }
                // apbc:APBC_TSEN_CLK_RST
                OperationRegion (M00R, SystemMemory, 0xD401506C, 4)
                Field (M00R, DWordAcc, NoLock, Preserve)
                {
                    R00R, 32
                }
            }

            // apbc:CLK_APBC_GPIO_BUS
            // MMIO 0xD4015008, mask 0x1; ResourceOrder 1
            PowerResource (GPOB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R002, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R002, 0x1, \_SB.CCU0.APBC.REGS.R002)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R002, 0xFFFFFFFE, \_SB.CCU0.APBC.REGS.R002)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_GPIO
            // MMIO 0xD4015008, mask 0x2; ResourceOrder 2
            PowerResource (GPOF, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R002, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R002, 0x2, \_SB.CCU0.APBC.REGS.R002)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R002, 0xFFFFFFFD, \_SB.CCU0.APBC.REGS.R002)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_TSEN_BUS
            // MMIO 0xD401506C, mask 0x1; ResourceOrder 1
            PowerResource (TSNB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R00R, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R00R, 0x1, \_SB.CCU0.APBC.REGS.R00R)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R00R, 0xFFFFFFFE, \_SB.CCU0.APBC.REGS.R00R)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_TSEN
            // MMIO 0xD401506C, mask 0x2; ResourceOrder 2
            PowerResource (TSNF, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R00R, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R00R, 0x2, \_SB.CCU0.APBC.REGS.R00R)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R00R, 0xFFFFFFFD, \_SB.CCU0.APBC.REGS.R00R)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_TWSI0_BUS
            // MMIO 0xD401502C, mask 0x1; ResourceOrder 1
            PowerResource (TW0B, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R00B, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R00B, 0x1, \_SB.CCU0.APBC.REGS.R00B)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R00B, 0xFFFFFFFE, \_SB.CCU0.APBC.REGS.R00B)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_TWSI0
            // MMIO 0xD401502C, mask 0x2; ResourceOrder 2
            PowerResource (TW0F, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R00B, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R00B, 0x2, \_SB.CCU0.APBC.REGS.R00B)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R00B, 0xFFFFFFFD, \_SB.CCU0.APBC.REGS.R00B)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_TWSI1_BUS
            // MMIO 0xD4015030, mask 0x1; ResourceOrder 1
            PowerResource (TW1B, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R00C, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R00C, 0x1, \_SB.CCU0.APBC.REGS.R00C)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R00C, 0xFFFFFFFE, \_SB.CCU0.APBC.REGS.R00C)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_TWSI1
            // MMIO 0xD4015030, mask 0x2; ResourceOrder 2
            PowerResource (TW1F, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R00C, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R00C, 0x2, \_SB.CCU0.APBC.REGS.R00C)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R00C, 0xFFFFFFFD, \_SB.CCU0.APBC.REGS.R00C)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_TWSI2_BUS
            // MMIO 0xD4015038, mask 0x1; ResourceOrder 1
            PowerResource (TW2B, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R00E, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R00E, 0x1, \_SB.CCU0.APBC.REGS.R00E)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R00E, 0xFFFFFFFE, \_SB.CCU0.APBC.REGS.R00E)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_TWSI2
            // MMIO 0xD4015038, mask 0x2; ResourceOrder 2
            PowerResource (TW2F, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R00E, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R00E, 0x2, \_SB.CCU0.APBC.REGS.R00E)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R00E, 0xFFFFFFFD, \_SB.CCU0.APBC.REGS.R00E)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_TWSI6_BUS
            // MMIO 0xD4015060, mask 0x1; ResourceOrder 1
            PowerResource (TW6B, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R00O, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R00O, 0x1, \_SB.CCU0.APBC.REGS.R00O)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R00O, 0xFFFFFFFE, \_SB.CCU0.APBC.REGS.R00O)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_TWSI6
            // MMIO 0xD4015060, mask 0x2; ResourceOrder 2
            PowerResource (TW6F, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R00O, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R00O, 0x2, \_SB.CCU0.APBC.REGS.R00O)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R00O, 0xFFFFFFFD, \_SB.CCU0.APBC.REGS.R00O)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_UART2_BUS
            // MMIO 0xD4015004, mask 0x1; ResourceOrder 1
            PowerResource (UR2B, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R001, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R001, 0x1, \_SB.CCU0.APBC.REGS.R001)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R001, 0xFFFFFFFE, \_SB.CCU0.APBC.REGS.R001)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc:CLK_APBC_UART2
            // MMIO 0xD4015004, mask 0x2; ResourceOrder 2
            PowerResource (UR2F, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APBC.REGS.R001, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APBC.REGS.R001, 0x2, \_SB.CCU0.APBC.REGS.R001)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APBC.REGS.R001, 0xFFFFFFFD, \_SB.CCU0.APBC.REGS.R001)
                    Release (\_SB.CCU0.CKMX)
                }
            }
        }

        Device (APC2)
        {
            Name (_ADR, Zero)
            Device (REGS)
            {
                Name (_ADR, Zero)
                // apbc2:APBC2_TWSI3_CLK_RST
                OperationRegion (M002, SystemMemory, 0xF0610008, 4)
                Field (M002, DWordAcc, NoLock, Preserve)
                {
                    R002, 32
                }
            }

            // apbc2:CLK_APBC2_SEC_TWSI3_BUS
            // MMIO 0xF0610008, mask 0x1; ResourceOrder 1
            PowerResource (TW3B, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APC2.REGS.R002, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APC2.REGS.R002, 0x1, \_SB.CCU0.APC2.REGS.R002)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APC2.REGS.R002, 0xFFFFFFFE, \_SB.CCU0.APC2.REGS.R002)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apbc2:CLK_APBC2_SEC_TWSI3
            // MMIO 0xF0610008, mask 0x2; ResourceOrder 2
            PowerResource (TW3F, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APC2.REGS.R002, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APC2.REGS.R002, 0x2, \_SB.CCU0.APC2.REGS.R002)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APC2.REGS.R002, 0xFFFFFFFD, \_SB.CCU0.APC2.REGS.R002)
                    Release (\_SB.CCU0.CKMX)
                }
            }
        }

        Device (APMU)
        {
            Name (_ADR, Zero)
            Device (REGS)
            {
                Name (_ADR, Zero)
                // apmu:APMU_SDH0_CLK_RES_CTRL
                OperationRegion (M00L, SystemMemory, 0xD4282854, 4)
                Field (M00L, DWordAcc, NoLock, Preserve)
                {
                    R00L, 32
                }
                // apmu:APMU_SDH1_CLK_RES_CTRL
                OperationRegion (M00M, SystemMemory, 0xD4282858, 4)
                Field (M00M, DWordAcc, NoLock, Preserve)
                {
                    R00M, 32
                }
                // apmu:APMU_USB_CLK_RES_CTRL
                OperationRegion (M00N, SystemMemory, 0xD428285C, 4)
                Field (M00N, DWordAcc, NoLock, Preserve)
                {
                    R00N, 32
                }
                // apmu:APMU_QSPI_CLK_RES_CTRL
                OperationRegion (M00O, SystemMemory, 0xD4282860, 4)
                Field (M00O, DWordAcc, NoLock, Preserve)
                {
                    R00O, 32
                }
                // apmu:APMU_DMA_CLK_RES_CTRL
                OperationRegion (M00P, SystemMemory, 0xD4282864, 4)
                Field (M00P, DWordAcc, NoLock, Preserve)
                {
                    R00P, 32
                }
                // apmu:APMU_VPU_CLK_RES_CTRL
                OperationRegion (M015, SystemMemory, 0xD42828A4, 4)
                Field (M015, DWordAcc, NoLock, Preserve)
                {
                    R015, 32
                }
                // apmu:APMU_GPU_CLK_RES_CTRL
                OperationRegion (M01F, SystemMemory, 0xD42828CC, 4)
                Field (M01F, DWordAcc, NoLock, Preserve)
                {
                    R01F, 32
                }
                // apmu:APMU_SDH2_CLK_RES_CTRL
                OperationRegion (M01K, SystemMemory, 0xD42828E0, 4)
                Field (M01K, DWordAcc, NoLock, Preserve)
                {
                    R01K, 32
                }
                // apmu:APMU_PCIE_CLK_RES_CTRL_C
                OperationRegion (M036, SystemMemory, 0xD42829C8, 4)
                Field (M036, DWordAcc, NoLock, Preserve)
                {
                    R036, 32
                }
                // apmu:APMU_PCIE_CLK_RES_CTRL_B
                OperationRegion (M038, SystemMemory, 0xD42829D0, 4)
                Field (M038, DWordAcc, NoLock, Preserve)
                {
                    R038, 32
                }
                // apmu:APMU_PCIE_CLK_RES_CTRL_D
                OperationRegion (M03C, SystemMemory, 0xD42829E0, 4)
                Field (M03C, DWordAcc, NoLock, Preserve)
                {
                    R03C, 32
                }
                // apmu:APMU_PCIE_CLK_RES_CTRL_E
                OperationRegion (M03E, SystemMemory, 0xD42829E8, 4)
                Field (M03E, DWordAcc, NoLock, Preserve)
                {
                    R03E, 32
                }
                // apmu:APMU_PCIE_CLK_RES_CTRL_A
                OperationRegion (M03G, SystemMemory, 0xD42829F0, 4)
                Field (M03G, DWordAcc, NoLock, Preserve)
                {
                    R03G, 32
                }
                // apmu:APMU_LCD_EDP_CTRL
                OperationRegion (M03Z, SystemMemory, 0xD4282A3C, 4)
                Field (M03Z, DWordAcc, NoLock, Preserve)
                {
                    R03Z, 32
                }
                // apmu:APMU_EMAC2_CLK_RES_CTRL
                OperationRegion (M042, SystemMemory, 0xD4282A48, 4)
                Field (M042, DWordAcc, NoLock, Preserve)
                {
                    R042, 32
                }
                // apmu:APMU_UFS_CLK_RES_CTRL
                OperationRegion (M04A, SystemMemory, 0xD4282A68, 4)
                Field (M04A, DWordAcc, NoLock, Preserve)
                {
                    R04A, 32
                }
                // apmu:APMU_LCD_CLK_RES_CTRL3
                OperationRegion (M04B, SystemMemory, 0xD4282A6C, 4)
                Field (M04B, DWordAcc, NoLock, Preserve)
                {
                    R04B, 32
                }
                // apmu:APMU_LCD_CLK_RES_CTRL4
                OperationRegion (M04C, SystemMemory, 0xD4282A70, 4)
                Field (M04C, DWordAcc, NoLock, Preserve)
                {
                    R04C, 32
                }
                // apmu:APMU_LCD_CLK_RES_CTRL5
                OperationRegion (M04D, SystemMemory, 0xD4282A74, 4)
                Field (M04D, DWordAcc, NoLock, Preserve)
                {
                    R04D, 32
                }
                // apmu:APMU_EMAC0_CLK_RES_CTRL
                OperationRegion (M06X, SystemMemory, 0xD4282BE4, 4)
                Field (M06X, DWordAcc, NoLock, Preserve)
                {
                    R06X, 32
                }
                // apmu:APMU_EMAC1_CLK_RES_CTRL
                OperationRegion (M06Z, SystemMemory, 0xD4282BEC, 4)
                Field (M06Z, DWordAcc, NoLock, Preserve)
                {
                    R06Z, 32
                }
            }

            // apmu:CLK_APMU_DSI4LN2_DPU_ACLK
            // MMIO 0xD4282A74, mask 0x2; ResourceOrder 4
            PowerResource (D2AC, 0, 4)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R04D, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R04D, 0x2, \_SB.CCU0.APMU.REGS.R04D)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R04D, 0xFFFFFFFD, \_SB.CCU0.APMU.REGS.R04D)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_DSI4LN2_LCD_DSC
            // MMIO 0xD4282A70, mask 0x4000; ResourceOrder 6
            PowerResource (D2DS, 0, 6)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R04C, 0x4000), 0x4000))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R04C, 0x4000, \_SB.CCU0.APMU.REGS.R04C)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R04C, 0xFFFFBFFF, \_SB.CCU0.APMU.REGS.R04C)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_DSI4LN2_DSI_ESC
            // MMIO 0xD4282A6C, mask 0x4; ResourceOrder 5
            PowerResource (D2ES, 0, 5)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R04B, 0x4), 0x4))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R04B, 0x4, \_SB.CCU0.APMU.REGS.R04B)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R04B, 0xFFFFFFFB, \_SB.CCU0.APMU.REGS.R04B)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_DSI4LN2_LCD_MCLK
            // MMIO 0xD4282A70, mask 0x1; ResourceOrder 3
            PowerResource (D2MC, 0, 3)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R04C, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R04C, 0x1, \_SB.CCU0.APMU.REGS.R04C)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R04C, 0xFFFFFFFE, \_SB.CCU0.APMU.REGS.R04C)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK
            // MMIO 0xD4282A70, mask 0x10000; ResourceOrder 2
            PowerResource (D2PX, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R04C, 0x10000), 0x10000))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R04C, 0x10000, \_SB.CCU0.APMU.REGS.R04C)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R04C, 0xFFFEFFFF, \_SB.CCU0.APMU.REGS.R04C)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_DMA
            // MMIO 0xD4282864, mask 0x8; ResourceOrder 1
            PowerResource (DMAC, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R00P, 0x8), 0x8))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R00P, 0x8, \_SB.CCU0.APMU.REGS.R00P)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R00P, 0xFFFFFFF7, \_SB.CCU0.APMU.REGS.R00P)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_EDP1_PXCLK
            // MMIO 0xD4282A3C, mask 0x20000; ResourceOrder 3
            PowerResource (ED1P, 0, 3)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R03Z, 0x20000), 0x20000))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R03Z, 0x20000, \_SB.CCU0.APMU.REGS.R03Z)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R03Z, 0xFFFDFFFF, \_SB.CCU0.APMU.REGS.R03Z)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_EMAC0_BUS
            // MMIO 0xD4282BE4, mask 0x1; ResourceOrder 1
            PowerResource (EM0B, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R06X, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R06X, 0x1, \_SB.CCU0.APMU.REGS.R06X)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R06X, 0xFFFFFFFE, \_SB.CCU0.APMU.REGS.R06X)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_EMAC1_BUS
            // MMIO 0xD4282BEC, mask 0x1; ResourceOrder 1
            PowerResource (EM1B, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R06Z, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R06Z, 0x1, \_SB.CCU0.APMU.REGS.R06Z)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R06Z, 0xFFFFFFFE, \_SB.CCU0.APMU.REGS.R06Z)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_EMAC2_BUS
            // MMIO 0xD4282A48, mask 0x1; ResourceOrder 1
            PowerResource (EM2B, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R042, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R042, 0x1, \_SB.CCU0.APMU.REGS.R042)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R042, 0xFFFFFFFE, \_SB.CCU0.APMU.REGS.R042)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_GPU
            // MMIO 0xD42828CC, mask 0x10; ResourceOrder 2
            PowerResource (GPUC, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R01F, 0x10), 0x10))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R01F, 0x10, \_SB.CCU0.APMU.REGS.R01F)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R01F, 0xFFFFFFEF, \_SB.CCU0.APMU.REGS.R01F)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTA_BUS
            // MMIO 0xD42829F0, mask 0x1; ResourceOrder 1
            PowerResource (PCAB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R03G, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R03G, 0x1, \_SB.CCU0.APMU.REGS.R03G)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R03G, 0xFFFFFFFE, \_SB.CCU0.APMU.REGS.R03G)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTA_MSTR
            // MMIO 0xD42829F0, mask 0x4; ResourceOrder 2
            PowerResource (PCAM, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R03G, 0x4), 0x4))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R03G, 0x4, \_SB.CCU0.APMU.REGS.R03G)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R03G, 0xFFFFFFFB, \_SB.CCU0.APMU.REGS.R03G)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTA_SLV
            // MMIO 0xD42829F0, mask 0x2; ResourceOrder 3
            PowerResource (PCAS, 0, 3)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R03G, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R03G, 0x2, \_SB.CCU0.APMU.REGS.R03G)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R03G, 0xFFFFFFFD, \_SB.CCU0.APMU.REGS.R03G)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTB_BUS
            // MMIO 0xD42829D0, mask 0x1; ResourceOrder 1
            PowerResource (PCBB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R038, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R038, 0x1, \_SB.CCU0.APMU.REGS.R038)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R038, 0xFFFFFFFE, \_SB.CCU0.APMU.REGS.R038)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTB_MSTR
            // MMIO 0xD42829D0, mask 0x4; ResourceOrder 2
            PowerResource (PCBM, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R038, 0x4), 0x4))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R038, 0x4, \_SB.CCU0.APMU.REGS.R038)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R038, 0xFFFFFFFB, \_SB.CCU0.APMU.REGS.R038)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTB_SLV
            // MMIO 0xD42829D0, mask 0x2; ResourceOrder 3
            PowerResource (PCBS, 0, 3)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R038, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R038, 0x2, \_SB.CCU0.APMU.REGS.R038)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R038, 0xFFFFFFFD, \_SB.CCU0.APMU.REGS.R038)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTC_BUS
            // MMIO 0xD42829C8, mask 0x1; ResourceOrder 1
            PowerResource (PCCB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R036, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R036, 0x1, \_SB.CCU0.APMU.REGS.R036)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R036, 0xFFFFFFFE, \_SB.CCU0.APMU.REGS.R036)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTC_MSTR
            // MMIO 0xD42829C8, mask 0x4; ResourceOrder 2
            PowerResource (PCCM, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R036, 0x4), 0x4))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R036, 0x4, \_SB.CCU0.APMU.REGS.R036)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R036, 0xFFFFFFFB, \_SB.CCU0.APMU.REGS.R036)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTC_SLV
            // MMIO 0xD42829C8, mask 0x2; ResourceOrder 3
            PowerResource (PCCS, 0, 3)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R036, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R036, 0x2, \_SB.CCU0.APMU.REGS.R036)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R036, 0xFFFFFFFD, \_SB.CCU0.APMU.REGS.R036)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTD_BUS
            // MMIO 0xD42829E0, mask 0x1; ResourceOrder 1
            PowerResource (PCDB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R03C, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R03C, 0x1, \_SB.CCU0.APMU.REGS.R03C)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R03C, 0xFFFFFFFE, \_SB.CCU0.APMU.REGS.R03C)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTD_MSTR
            // MMIO 0xD42829E0, mask 0x4; ResourceOrder 2
            PowerResource (PCDM, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R03C, 0x4), 0x4))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R03C, 0x4, \_SB.CCU0.APMU.REGS.R03C)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R03C, 0xFFFFFFFB, \_SB.CCU0.APMU.REGS.R03C)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTD_SLV
            // MMIO 0xD42829E0, mask 0x2; ResourceOrder 3
            PowerResource (PCDS, 0, 3)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R03C, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R03C, 0x2, \_SB.CCU0.APMU.REGS.R03C)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R03C, 0xFFFFFFFD, \_SB.CCU0.APMU.REGS.R03C)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTE_BUS
            // MMIO 0xD42829E8, mask 0x1; ResourceOrder 1
            PowerResource (PCEB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R03E, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R03E, 0x1, \_SB.CCU0.APMU.REGS.R03E)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R03E, 0xFFFFFFFE, \_SB.CCU0.APMU.REGS.R03E)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTE_MSTR
            // MMIO 0xD42829E8, mask 0x4; ResourceOrder 2
            PowerResource (PCEM, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R03E, 0x4), 0x4))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R03E, 0x4, \_SB.CCU0.APMU.REGS.R03E)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R03E, 0xFFFFFFFB, \_SB.CCU0.APMU.REGS.R03E)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_PCIE_PORTE_SLV
            // MMIO 0xD42829E8, mask 0x2; ResourceOrder 3
            PowerResource (PCES, 0, 3)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R03E, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R03E, 0x2, \_SB.CCU0.APMU.REGS.R03E)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R03E, 0xFFFFFFFD, \_SB.CCU0.APMU.REGS.R03E)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_QSPI_BUS
            // MMIO 0xD4282860, mask 0x8; ResourceOrder 1
            PowerResource (QSPB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R00O, 0x8), 0x8))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R00O, 0x8, \_SB.CCU0.APMU.REGS.R00O)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R00O, 0xFFFFFFF7, \_SB.CCU0.APMU.REGS.R00O)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_QSPI
            // MMIO 0xD4282860, mask 0x10; ResourceOrder 2
            PowerResource (QSPF, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R00O, 0x10), 0x10))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R00O, 0x10, \_SB.CCU0.APMU.REGS.R00O)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R00O, 0xFFFFFFEF, \_SB.CCU0.APMU.REGS.R00O)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_SDH_AXI
            // MMIO 0xD4282854, mask 0x8; ResourceOrder 1
            PowerResource (SDAX, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R00L, 0x8), 0x8))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R00L, 0x8, \_SB.CCU0.APMU.REGS.R00L)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R00L, 0xFFFFFFF7, \_SB.CCU0.APMU.REGS.R00L)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_SDH0
            // MMIO 0xD4282854, mask 0x10; ResourceOrder 2
            PowerResource (SDH0, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R00L, 0x10), 0x10))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R00L, 0x10, \_SB.CCU0.APMU.REGS.R00L)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R00L, 0xFFFFFFEF, \_SB.CCU0.APMU.REGS.R00L)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_SDH1
            // MMIO 0xD4282858, mask 0x10; ResourceOrder 2
            PowerResource (SDH1, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R00M, 0x10), 0x10))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R00M, 0x10, \_SB.CCU0.APMU.REGS.R00M)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R00M, 0xFFFFFFEF, \_SB.CCU0.APMU.REGS.R00M)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_SDH2
            // MMIO 0xD42828E0, mask 0x10; ResourceOrder 2
            PowerResource (SDH2, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R01K, 0x10), 0x10))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R01K, 0x10, \_SB.CCU0.APMU.REGS.R01K)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R01K, 0xFFFFFFEF, \_SB.CCU0.APMU.REGS.R01K)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_USB2_BUS
            // MMIO 0xD428285C, mask 0x2; ResourceOrder 1
            PowerResource (U2BS, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R00N, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R00N, 0x2, \_SB.CCU0.APMU.REGS.R00N)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R00N, 0xFFFFFFFD, \_SB.CCU0.APMU.REGS.R00N)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_USB3_PORTA_BUS
            // MMIO 0xD428285C, mask 0x10; ResourceOrder 1
            PowerResource (U3AB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R00N, 0x10), 0x10))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R00N, 0x10, \_SB.CCU0.APMU.REGS.R00N)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R00N, 0xFFFFFFEF, \_SB.CCU0.APMU.REGS.R00N)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_USB3_PORTB_BUS
            // MMIO 0xD428285C, mask 0x100; ResourceOrder 1
            PowerResource (U3BB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R00N, 0x100), 0x100))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R00N, 0x100, \_SB.CCU0.APMU.REGS.R00N)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R00N, 0xFFFFFEFF, \_SB.CCU0.APMU.REGS.R00N)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_USB3_PORTC_BUS
            // MMIO 0xD428285C, mask 0x1000; ResourceOrder 1
            PowerResource (U3CB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R00N, 0x1000), 0x1000))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R00N, 0x1000, \_SB.CCU0.APMU.REGS.R00N)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R00N, 0xFFFFEFFF, \_SB.CCU0.APMU.REGS.R00N)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_USB3_PORTD_BUS
            // MMIO 0xD428285C, mask 0x10000; ResourceOrder 1
            PowerResource (U3DB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R00N, 0x10000), 0x10000))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R00N, 0x10000, \_SB.CCU0.APMU.REGS.R00N)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R00N, 0xFFFEFFFF, \_SB.CCU0.APMU.REGS.R00N)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_UFS_ACLK
            // MMIO 0xD4282A68, mask 0x2; ResourceOrder 2
            PowerResource (UFSA, 0, 2)
            {
                // Reset once per AML namespace lifetime, as in the original UFSP.
                Name (UFIN, Zero)
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R04A, 0x2), 0x2))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    // Keep the UFS reference source running before ACLK.
                    Or (\_SB.CCU0.PLLS.REGS.R01T, 0x80000000, \_SB.CCU0.PLLS.REGS.R01T)
                    Stall (1)
                    Or (\_SB.CCU0.APMU.REGS.R04A, 0x2, \_SB.CCU0.APMU.REGS.R04A)
                    If (LEqual (UFIN, Zero))
                    {
                        And (\_SB.CCU0.APMU.REGS.R04A, 0xFFFFFFFE, \_SB.CCU0.APMU.REGS.R04A)
                        Stall (1)
                        Or (\_SB.CCU0.APMU.REGS.R04A, One, \_SB.CCU0.APMU.REGS.R04A)
                        Store (One, UFIN)
                    }
                    Stall (5)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R04A, 0xFFFFFFFD, \_SB.CCU0.APMU.REGS.R04A)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // apmu:CLK_APMU_VPU
            // MMIO 0xD42828A4, mask 0x8; ResourceOrder 2
            PowerResource (VPUC, 0, 2)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.APMU.REGS.R015, 0x8), 0x8))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.APMU.REGS.R015, 0x8, \_SB.CCU0.APMU.REGS.R015)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.APMU.REGS.R015, 0xFFFFFFF7, \_SB.CCU0.APMU.REGS.R015)
                    Release (\_SB.CCU0.CKMX)
                }
            }
        }

        Device (MPMU)
        {
            Name (_ADR, Zero)
            Device (REGS)
            {
                Name (_ADR, Zero)
                // mpmu:MPMU_ACGR
                OperationRegion (M0SP, SystemMemory, 0xD4051024, 4)
                Field (M0SP, DWordAcc, NoLock, Preserve)
                {
                    R0SP, 32
                }
            }

            // mpmu:CLK_MPMU_PLL1_31P5
            // MMIO 0xD4051024, mask 0x40; ResourceOrder 1
            PowerResource (P315, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.MPMU.REGS.R0SP, 0x40), 0x40))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.MPMU.REGS.R0SP, 0x40, \_SB.CCU0.MPMU.REGS.R0SP)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.MPMU.REGS.R0SP, 0xFFFFFFBF, \_SB.CCU0.MPMU.REGS.R0SP)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // mpmu:CLK_MPMU_PLL1_47P26
            // MMIO 0xD4051024, mask 0x400; ResourceOrder 1
            PowerResource (P472, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.MPMU.REGS.R0SP, 0x400), 0x400))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.MPMU.REGS.R0SP, 0x400, \_SB.CCU0.MPMU.REGS.R0SP)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.MPMU.REGS.R0SP, 0xFFFFFBFF, \_SB.CCU0.MPMU.REGS.R0SP)
                    Release (\_SB.CCU0.CKMX)
                }
            }
        }

        Device (PLLS)
        {
            Name (_ADR, Zero)
            Device (REGS)
            {
                Name (_ADR, Zero)
                // pll:APBS_PLL1_SWCR2
                OperationRegion (M01T, SystemMemory, 0xD4090104, 4)
                Field (M01T, DWordAcc, NoLock, Preserve)
                {
                    R01T, 32
                }
                // pll:APBS_PLL2_SWCR2
                OperationRegion (M01Z, SystemMemory, 0xD409011C, 4)
                Field (M01Z, DWordAcc, NoLock, Preserve)
                {
                    R01Z, 32
                }
                // pll:APBS_PLL6_SWCR2
                OperationRegion (M02B, SystemMemory, 0xD409014C, 4)
                Field (M02B, DWordAcc, NoLock, Preserve)
                {
                    R02B, 32
                }
                // pll:APBS_PLL7_SWCR2
                OperationRegion (M02F, SystemMemory, 0xD409015C, 4)
                Field (M02F, DWordAcc, NoLock, Preserve)
                {
                    R02F, 32
                }
            }

            // pll:CLK_PLL1_DX
            // MMIO 0xD4090104, mask 0x400000; ResourceOrder 1
            PowerResource (P1DX, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.PLLS.REGS.R01T, 0x400000), 0x400000))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.PLLS.REGS.R01T, 0x400000, \_SB.CCU0.PLLS.REGS.R01T)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.PLLS.REGS.R01T, 0xFFBFFFFF, \_SB.CCU0.PLLS.REGS.R01T)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // pll:CLK_PLL2_D4
            // MMIO 0xD409011C, mask 0x8; ResourceOrder 1
            PowerResource (P2D4, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.PLLS.REGS.R01Z, 0x8), 0x8))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.PLLS.REGS.R01Z, 0x8, \_SB.CCU0.PLLS.REGS.R01Z)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.PLLS.REGS.R01Z, 0xFFFFFFF7, \_SB.CCU0.PLLS.REGS.R01Z)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // pll:CLK_PLL2_D6
            // MMIO 0xD409011C, mask 0x20; ResourceOrder 1
            PowerResource (P2D6, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.PLLS.REGS.R01Z, 0x20), 0x20))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.PLLS.REGS.R01Z, 0x20, \_SB.CCU0.PLLS.REGS.R01Z)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.PLLS.REGS.R01Z, 0xFFFFFFDF, \_SB.CCU0.PLLS.REGS.R01Z)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // pll:CLK_PLL2_D7
            // MMIO 0xD409011C, mask 0x40; ResourceOrder 1
            PowerResource (P2D7, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.PLLS.REGS.R01Z, 0x40), 0x40))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.PLLS.REGS.R01Z, 0x40, \_SB.CCU0.PLLS.REGS.R01Z)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.PLLS.REGS.R01Z, 0xFFFFFFBF, \_SB.CCU0.PLLS.REGS.R01Z)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // pll:CLK_PLL2_D8
            // MMIO 0xD409011C, mask 0x80; ResourceOrder 1
            PowerResource (P2D8, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.PLLS.REGS.R01Z, 0x80), 0x80))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.PLLS.REGS.R01Z, 0x80, \_SB.CCU0.PLLS.REGS.R01Z)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.PLLS.REGS.R01Z, 0xFFFFFF7F, \_SB.CCU0.PLLS.REGS.R01Z)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // pll:CLK_PLL6_D6
            // MMIO 0xD409014C, mask 0x20; ResourceOrder 1
            PowerResource (P6D6, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.PLLS.REGS.R02B, 0x20), 0x20))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.PLLS.REGS.R02B, 0x20, \_SB.CCU0.PLLS.REGS.R02B)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.PLLS.REGS.R02B, 0xFFFFFFDF, \_SB.CCU0.PLLS.REGS.R02B)
                    Release (\_SB.CCU0.CKMX)
                }
            }

            // pll:CLK_PLL7_D5
            // MMIO 0xD409015C, mask 0x10; ResourceOrder 1
            PowerResource (P7D5, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.PLLS.REGS.R02F, 0x10), 0x10))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.PLLS.REGS.R02F, 0x10, \_SB.CCU0.PLLS.REGS.R02F)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.PLLS.REGS.R02F, 0xFFFFFFEF, \_SB.CCU0.PLLS.REGS.R02F)
                    Release (\_SB.CCU0.CKMX)
                }
            }
        }

        Device (RSYS)
        {
            Name (_ADR, Zero)
            Device (REGS)
            {
                Name (_ADR, Zero)
                // rcpu_sysctrl:RCPU_GMAC_CLK_RST
                OperationRegion (M01L, SystemMemory, 0xC08800E4, 4)
                Field (M01L, DWordAcc, NoLock, Preserve)
                {
                    R01L, 32
                }
            }

            // rcpu_sysctrl:CLK_RCPU_SYSCTRL_REMAC_BUS
            // MMIO 0xC08800E4, mask 0x1; ResourceOrder 1
            PowerResource (EMCB, 0, 1)
            {
                Method (_STA, 0, Serialized)
                {
                    If (LEqual (And (\_SB.CCU0.RSYS.REGS.R01L, 0x1), 0x1))
                    {
                        Return (One)
                    }
                    Return (Zero)
                }
                Method (_ON, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    Or (\_SB.CCU0.RSYS.REGS.R01L, 0x1, \_SB.CCU0.RSYS.REGS.R01L)
                    Release (\_SB.CCU0.CKMX)
                }
                Method (_OFF, 0, Serialized)
                {
                    Acquire (\_SB.CCU0.CKMX, 0xFFFF)
                    And (\_SB.CCU0.RSYS.REGS.R01L, 0xFFFFFFFE, \_SB.CCU0.RSYS.REGS.R01L)
                    Release (\_SB.CCU0.CKMX)
                }
            }
        }

        Device (LIST)
        {
            Name (_ADR, Zero)

            // COM0: \_SB.COM0; 1 distinct resource lists
            Method (PRC0, 0, NotSerialized)
            {
                Return (Package ()
                {
                })
            }

            // COM2: \_SB.COM2; 1 distinct resource lists
            Method (PRC2, 0, NotSerialized)
            {
                // Mux: apbc:CLK_APBC_UART2
                Store (And (ShiftRight (\_SB.CCU0.APBC.REGS.R001, 4), 0x7), Local0)
                // apbc:CLK_APBC_UART2: selector 0 -> mpmu:CLK_MPMU_PLL1_57P6
                // apbc:CLK_APBC_UART2: selector 1 -> mpmu:CLK_MPMU_SLOW_UART1
                // apbc:CLK_APBC_UART2: selector 2 -> mpmu:CLK_MPMU_SLOW_UART2
                If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APBC.UR2B,
                        \_SB.CCU0.APBC.UR2F,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD4015004 [6:4]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // DP01: \_SB.DP01; 7 distinct resource lists
            Method (PRDP, 0, NotSerialized)
            {
                // Mux: apmu:CLK_APMU_EDP1_PXCLK
                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R03Z, 18), 0x1), Local0)
                // apmu:CLK_APMU_EDP1_PXCLK: selector 0 -> apmu:CLK_APMU_DSI4LN2_LCD_PXCLK
                If (LEqual (Local0, 0))
                {
                    // Mux: apmu:CLK_APMU_DSI4LN2_LCD_PXCLK
                    Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 21), 0x7), Local0)
                    // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                    // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                    // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                    If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 6)))
                    {
                        Return (Package ()
                        {
                            \_SB.DPWR,
                            \_SB.CCU0.APMU.D2PX,
                            \_SB.CCU0.APMU.ED1P,
                        })
                    }
                    // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 2 -> pll:CLK_PLL7_D5
                    If (LEqual (Local0, 2))
                    {
                        Return (Package ()
                        {
                            \_SB.DPWR,
                            \_SB.CCU0.PLLS.P7D5,
                            \_SB.CCU0.APMU.D2PX,
                            \_SB.CCU0.APMU.ED1P,
                        })
                    }
                    // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 3 -> pll:CLK_PLL6_D6
                    If (LEqual (Local0, 3))
                    {
                        Return (Package ()
                        {
                            \_SB.DPWR,
                            \_SB.CCU0.PLLS.P6D6,
                            \_SB.CCU0.APMU.D2PX,
                            \_SB.CCU0.APMU.ED1P,
                        })
                    }
                    // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 4 -> pll:CLK_PLL2_D7
                    If (LEqual (Local0, 4))
                    {
                        Return (Package ()
                        {
                            \_SB.DPWR,
                            \_SB.CCU0.PLLS.P2D7,
                            \_SB.CCU0.APMU.D2PX,
                            \_SB.CCU0.APMU.ED1P,
                        })
                    }
                    // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 5 -> pll:CLK_PLL2_D4
                    If (LEqual (Local0, 5))
                    {
                        Return (Package ()
                        {
                            \_SB.DPWR,
                            \_SB.CCU0.PLLS.P2D4,
                            \_SB.CCU0.APMU.D2PX,
                            \_SB.CCU0.APMU.ED1P,
                        })
                    }
                    // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 7 -> pll:CLK_PLL2_D8
                    If (LEqual (Local0, 7))
                    {
                        Return (Package ()
                        {
                            \_SB.DPWR,
                            \_SB.CCU0.PLLS.P2D8,
                            \_SB.CCU0.APMU.D2PX,
                            \_SB.CCU0.APMU.ED1P,
                        })
                    }
                    Store ("K3 CCU: reserved mux at 0xD4282A70 [23:21]", Debug)
                    Store (Local0, Debug)
                    Return (Zero)
                }
                // apmu:CLK_APMU_EDP1_PXCLK: selector 1 -> external_clk
                If (LEqual (Local0, 1))
                {
                    Return (Package ()
                    {
                        \_SB.DPWR,
                        \_SB.CCU0.APMU.ED1P,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD4282A3C [18:18]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // DPU1: \_SB.DPU1; 44 distinct resource lists
            Method (PRD1, 0, NotSerialized)
            {
                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_PXCLK
                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 21), 0x7), Local0)
                // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 6)))
                {
                    // Mux: apmu:CLK_APMU_DSI4LN2_LCD_MCLK
                    Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 5), 0x7), Local0)
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 2 -> mpmu:CLK_MPMU_PLL1_614
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 3 -> mpmu:CLK_MPMU_PLL1_307P2
                    If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)))
                    {
                        // Mux: apmu:CLK_APMU_DSI4LN2_DPU_ACLK
                        Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04D, 5), 0x7), Local0)
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 2 -> mpmu:CLK_MPMU_PLL1_614
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 3 -> mpmu:CLK_MPMU_PLL1_307P2
                        If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)))
                        {
                            // Mux: apmu:CLK_APMU_DSI4LN2_DSI_ESC
                            Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04B, 0), 0x3), Local0)
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 0 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 2 -> mpmu:CLK_MPMU_PLL1_25P6
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 3 -> mpmu:CLK_MPMU_PLL1_76P8
                            If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 2)), LEqual (Local0, 3)))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 1 -> mpmu:CLK_MPMU_PLL1_47P26
                            If (LEqual (Local0, 1))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            Store ("K3 CCU: reserved mux at 0xD4282A6C [1:0]", Debug)
                            Store (Local0, Debug)
                            Return (Zero)
                        }
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 4 -> pll:CLK_PLL2_D4
                        If (LEqual (Local0, 4))
                        {
                            // Mux: apmu:CLK_APMU_DSI4LN2_DSI_ESC
                            Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04B, 0), 0x3), Local0)
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 0 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 2 -> mpmu:CLK_MPMU_PLL1_25P6
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 3 -> mpmu:CLK_MPMU_PLL1_76P8
                            If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 2)), LEqual (Local0, 3)))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 1 -> mpmu:CLK_MPMU_PLL1_47P26
                            If (LEqual (Local0, 1))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            Store ("K3 CCU: reserved mux at 0xD4282A6C [1:0]", Debug)
                            Store (Local0, Debug)
                            Return (Zero)
                        }
                        Store ("K3 CCU: reserved mux at 0xD4282A74 [7:5]", Debug)
                        Store (Local0, Debug)
                        Return (Zero)
                    }
                    Store ("K3 CCU: reserved mux at 0xD4282A70 [7:5]", Debug)
                    Store (Local0, Debug)
                    Return (Zero)
                }
                // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 2 -> pll:CLK_PLL7_D5
                If (LEqual (Local0, 2))
                {
                    // Mux: apmu:CLK_APMU_DSI4LN2_LCD_MCLK
                    Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 5), 0x7), Local0)
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 2 -> mpmu:CLK_MPMU_PLL1_614
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 3 -> mpmu:CLK_MPMU_PLL1_307P2
                    If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)))
                    {
                        // Mux: apmu:CLK_APMU_DSI4LN2_DPU_ACLK
                        Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04D, 5), 0x7), Local0)
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 2 -> mpmu:CLK_MPMU_PLL1_614
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 3 -> mpmu:CLK_MPMU_PLL1_307P2
                        If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)))
                        {
                            // Mux: apmu:CLK_APMU_DSI4LN2_DSI_ESC
                            Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04B, 0), 0x3), Local0)
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 0 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 2 -> mpmu:CLK_MPMU_PLL1_25P6
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 3 -> mpmu:CLK_MPMU_PLL1_76P8
                            If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 2)), LEqual (Local0, 3)))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 1 -> mpmu:CLK_MPMU_PLL1_47P26
                            If (LEqual (Local0, 1))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            Store ("K3 CCU: reserved mux at 0xD4282A6C [1:0]", Debug)
                            Store (Local0, Debug)
                            Return (Zero)
                        }
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 4 -> pll:CLK_PLL2_D4
                        If (LEqual (Local0, 4))
                        {
                            // Mux: apmu:CLK_APMU_DSI4LN2_DSI_ESC
                            Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04B, 0), 0x3), Local0)
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 0 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 2 -> mpmu:CLK_MPMU_PLL1_25P6
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 3 -> mpmu:CLK_MPMU_PLL1_76P8
                            If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 2)), LEqual (Local0, 3)))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 1 -> mpmu:CLK_MPMU_PLL1_47P26
                            If (LEqual (Local0, 1))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            Store ("K3 CCU: reserved mux at 0xD4282A6C [1:0]", Debug)
                            Store (Local0, Debug)
                            Return (Zero)
                        }
                        Store ("K3 CCU: reserved mux at 0xD4282A74 [7:5]", Debug)
                        Store (Local0, Debug)
                        Return (Zero)
                    }
                    Store ("K3 CCU: reserved mux at 0xD4282A70 [7:5]", Debug)
                    Store (Local0, Debug)
                    Return (Zero)
                }
                // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 3 -> pll:CLK_PLL6_D6
                If (LEqual (Local0, 3))
                {
                    // Mux: apmu:CLK_APMU_DSI4LN2_LCD_MCLK
                    Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 5), 0x7), Local0)
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 2 -> mpmu:CLK_MPMU_PLL1_614
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 3 -> mpmu:CLK_MPMU_PLL1_307P2
                    If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)))
                    {
                        // Mux: apmu:CLK_APMU_DSI4LN2_DPU_ACLK
                        Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04D, 5), 0x7), Local0)
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 2 -> mpmu:CLK_MPMU_PLL1_614
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 3 -> mpmu:CLK_MPMU_PLL1_307P2
                        If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)))
                        {
                            // Mux: apmu:CLK_APMU_DSI4LN2_DSI_ESC
                            Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04B, 0), 0x3), Local0)
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 0 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 2 -> mpmu:CLK_MPMU_PLL1_25P6
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 3 -> mpmu:CLK_MPMU_PLL1_76P8
                            If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 2)), LEqual (Local0, 3)))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 3)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 1 -> mpmu:CLK_MPMU_PLL1_47P26
                            If (LEqual (Local0, 1))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 3)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            Store ("K3 CCU: reserved mux at 0xD4282A6C [1:0]", Debug)
                            Store (Local0, Debug)
                            Return (Zero)
                        }
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 4 -> pll:CLK_PLL2_D4
                        If (LEqual (Local0, 4))
                        {
                            // Mux: apmu:CLK_APMU_DSI4LN2_DSI_ESC
                            Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04B, 0), 0x3), Local0)
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 0 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 2 -> mpmu:CLK_MPMU_PLL1_25P6
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 3 -> mpmu:CLK_MPMU_PLL1_76P8
                            If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 2)), LEqual (Local0, 3)))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 3)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 1 -> mpmu:CLK_MPMU_PLL1_47P26
                            If (LEqual (Local0, 1))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 3)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            Store ("K3 CCU: reserved mux at 0xD4282A6C [1:0]", Debug)
                            Store (Local0, Debug)
                            Return (Zero)
                        }
                        Store ("K3 CCU: reserved mux at 0xD4282A74 [7:5]", Debug)
                        Store (Local0, Debug)
                        Return (Zero)
                    }
                    Store ("K3 CCU: reserved mux at 0xD4282A70 [7:5]", Debug)
                    Store (Local0, Debug)
                    Return (Zero)
                }
                // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 4 -> pll:CLK_PLL2_D7
                If (LEqual (Local0, 4))
                {
                    // Mux: apmu:CLK_APMU_DSI4LN2_LCD_MCLK
                    Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 5), 0x7), Local0)
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 2 -> mpmu:CLK_MPMU_PLL1_614
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 3 -> mpmu:CLK_MPMU_PLL1_307P2
                    If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)))
                    {
                        // Mux: apmu:CLK_APMU_DSI4LN2_DPU_ACLK
                        Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04D, 5), 0x7), Local0)
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 2 -> mpmu:CLK_MPMU_PLL1_614
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 3 -> mpmu:CLK_MPMU_PLL1_307P2
                        If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)))
                        {
                            // Mux: apmu:CLK_APMU_DSI4LN2_DSI_ESC
                            Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04B, 0), 0x3), Local0)
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 0 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 2 -> mpmu:CLK_MPMU_PLL1_25P6
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 3 -> mpmu:CLK_MPMU_PLL1_76P8
                            If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 2)), LEqual (Local0, 3)))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 4)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 1 -> mpmu:CLK_MPMU_PLL1_47P26
                            If (LEqual (Local0, 1))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 4)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            Store ("K3 CCU: reserved mux at 0xD4282A6C [1:0]", Debug)
                            Store (Local0, Debug)
                            Return (Zero)
                        }
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 4 -> pll:CLK_PLL2_D4
                        If (LEqual (Local0, 4))
                        {
                            // Mux: apmu:CLK_APMU_DSI4LN2_DSI_ESC
                            Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04B, 0), 0x3), Local0)
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 0 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 2 -> mpmu:CLK_MPMU_PLL1_25P6
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 3 -> mpmu:CLK_MPMU_PLL1_76P8
                            If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 2)), LEqual (Local0, 3)))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 4)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 1 -> mpmu:CLK_MPMU_PLL1_47P26
                            If (LEqual (Local0, 1))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 4)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            Store ("K3 CCU: reserved mux at 0xD4282A6C [1:0]", Debug)
                            Store (Local0, Debug)
                            Return (Zero)
                        }
                        Store ("K3 CCU: reserved mux at 0xD4282A74 [7:5]", Debug)
                        Store (Local0, Debug)
                        Return (Zero)
                    }
                    Store ("K3 CCU: reserved mux at 0xD4282A70 [7:5]", Debug)
                    Store (Local0, Debug)
                    Return (Zero)
                }
                // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 5 -> pll:CLK_PLL2_D4
                If (LEqual (Local0, 5))
                {
                    // Mux: apmu:CLK_APMU_DSI4LN2_LCD_MCLK
                    Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 5), 0x7), Local0)
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 2 -> mpmu:CLK_MPMU_PLL1_614
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 3 -> mpmu:CLK_MPMU_PLL1_307P2
                    If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)))
                    {
                        // Mux: apmu:CLK_APMU_DSI4LN2_DPU_ACLK
                        Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04D, 5), 0x7), Local0)
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 2 -> mpmu:CLK_MPMU_PLL1_614
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 3 -> mpmu:CLK_MPMU_PLL1_307P2
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 4 -> pll:CLK_PLL2_D4
                        If (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)), LEqual (Local0, 4)))
                        {
                            // Mux: apmu:CLK_APMU_DSI4LN2_DSI_ESC
                            Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04B, 0), 0x3), Local0)
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 0 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 2 -> mpmu:CLK_MPMU_PLL1_25P6
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 3 -> mpmu:CLK_MPMU_PLL1_76P8
                            If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 2)), LEqual (Local0, 3)))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 1 -> mpmu:CLK_MPMU_PLL1_47P26
                            If (LEqual (Local0, 1))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            Store ("K3 CCU: reserved mux at 0xD4282A6C [1:0]", Debug)
                            Store (Local0, Debug)
                            Return (Zero)
                        }
                        Store ("K3 CCU: reserved mux at 0xD4282A74 [7:5]", Debug)
                        Store (Local0, Debug)
                        Return (Zero)
                    }
                    Store ("K3 CCU: reserved mux at 0xD4282A70 [7:5]", Debug)
                    Store (Local0, Debug)
                    Return (Zero)
                }
                // apmu:CLK_APMU_DSI4LN2_LCD_PXCLK: selector 7 -> pll:CLK_PLL2_D8
                If (LEqual (Local0, 7))
                {
                    // Mux: apmu:CLK_APMU_DSI4LN2_LCD_MCLK
                    Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 5), 0x7), Local0)
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 2 -> mpmu:CLK_MPMU_PLL1_614
                    // apmu:CLK_APMU_DSI4LN2_LCD_MCLK: selector 3 -> mpmu:CLK_MPMU_PLL1_307P2
                    If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)))
                    {
                        // Mux: apmu:CLK_APMU_DSI4LN2_DPU_ACLK
                        Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04D, 5), 0x7), Local0)
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 2 -> mpmu:CLK_MPMU_PLL1_614
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 3 -> mpmu:CLK_MPMU_PLL1_307P2
                        If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)))
                        {
                            // Mux: apmu:CLK_APMU_DSI4LN2_DSI_ESC
                            Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04B, 0), 0x3), Local0)
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 0 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 2 -> mpmu:CLK_MPMU_PLL1_25P6
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 3 -> mpmu:CLK_MPMU_PLL1_76P8
                            If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 2)), LEqual (Local0, 3)))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 1 -> mpmu:CLK_MPMU_PLL1_47P26
                            If (LEqual (Local0, 1))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            Store ("K3 CCU: reserved mux at 0xD4282A6C [1:0]", Debug)
                            Store (Local0, Debug)
                            Return (Zero)
                        }
                        // apmu:CLK_APMU_DSI4LN2_DPU_ACLK: selector 4 -> pll:CLK_PLL2_D4
                        If (LEqual (Local0, 4))
                        {
                            // Mux: apmu:CLK_APMU_DSI4LN2_DSI_ESC
                            Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04B, 0), 0x3), Local0)
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 0 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 2 -> mpmu:CLK_MPMU_PLL1_25P6
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 3 -> mpmu:CLK_MPMU_PLL1_76P8
                            If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 2)), LEqual (Local0, 3)))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            // apmu:CLK_APMU_DSI4LN2_DSI_ESC: selector 1 -> mpmu:CLK_MPMU_PLL1_47P26
                            If (LEqual (Local0, 1))
                            {
                                // Mux: apmu:CLK_APMU_DSI4LN2_LCD_DSC
                                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04C, 29), 0x7), Local0)
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 5 -> mpmu:CLK_MPMU_PLL1_409P6
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 6 -> mpmu:CLK_MPMU_PLL1_51P2_AP
                                If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 5)), LEqual (Local0, 6)))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 2 -> pll:CLK_PLL7_D5
                                If (LEqual (Local0, 2))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.PLLS.P7D5,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 3 -> pll:CLK_PLL6_D6
                                If (LEqual (Local0, 3))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.PLLS.P6D6,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                // apmu:CLK_APMU_DSI4LN2_LCD_DSC: selector 4 -> pll:CLK_PLL2_D7
                                If (LEqual (Local0, 4))
                                {
                                    Return (Package ()
                                    {
                                        \_SB.DPWR,
                                        \_SB.CCU0.MPMU.P472,
                                        \_SB.CCU0.PLLS.P2D4,
                                        \_SB.CCU0.PLLS.P2D7,
                                        \_SB.CCU0.PLLS.P2D8,
                                        \_SB.CCU0.APMU.D2PX,
                                        \_SB.CCU0.APMU.D2MC,
                                        \_SB.CCU0.APMU.D2AC,
                                        \_SB.CCU0.APMU.D2ES,
                                        \_SB.CCU0.APMU.D2DS,
                                    })
                                }
                                Store ("K3 CCU: reserved mux at 0xD4282A70 [31:29]", Debug)
                                Store (Local0, Debug)
                                Return (Zero)
                            }
                            Store ("K3 CCU: reserved mux at 0xD4282A6C [1:0]", Debug)
                            Store (Local0, Debug)
                            Return (Zero)
                        }
                        Store ("K3 CCU: reserved mux at 0xD4282A74 [7:5]", Debug)
                        Store (Local0, Debug)
                        Return (Zero)
                    }
                    Store ("K3 CCU: reserved mux at 0xD4282A70 [7:5]", Debug)
                    Store (Local0, Debug)
                    Return (Zero)
                }
                Store ("K3 CCU: reserved mux at 0xD4282A70 [23:21]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // EFU0: \_SB.EFU0; 1 distinct resource lists
            Method (PRF0, 0, NotSerialized)
            {
                Return (Package ()
                {
                })
            }

            // EFU7: \_SB.EFU7; 1 distinct resource lists
            Method (PRF7, 0, NotSerialized)
            {
                Return (Package ()
                {
                })
            }

            // ESPI: \_SB.ESPI; 1 distinct resource lists
            Method (PRES, 0, NotSerialized)
            {
                Return (Package ()
                {
                })
            }

            // ETH0: \_SB.ETH0; 1 distinct resource lists
            Method (PRE0, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.EM0B,
                })
            }

            // ETH1: \_SB.ETH1; 1 distinct resource lists
            Method (PRE1, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.EM1B,
                })
            }

            // ETH2: \_SB.ETH2; 1 distinct resource lists
            Method (PRE2, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.EM2B,
                })
            }

            // ETH3: \_SB.ETH3; 1 distinct resource lists
            Method (PRE3, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.RSYS.EMCB,
                })
            }

            // GPIO: \_SB.GPIO; 1 distinct resource lists
            Method (PRGP, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APBC.GPOB,
                    \_SB.CCU0.APBC.GPOF,
                })
            }

            // GPU0: \_SB.GPU0; 2 distinct resource lists
            Method (PRG0, 0, NotSerialized)
            {
                // Mux: apmu:CLK_APMU_GPU
                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R01F, 18), 0x7), Local0)
                // apmu:CLK_APMU_GPU: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                // apmu:CLK_APMU_GPU: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                // apmu:CLK_APMU_GPU: selector 2 -> mpmu:CLK_MPMU_PLL1_819
                // apmu:CLK_APMU_GPU: selector 3 -> mpmu:CLK_MPMU_PLL1_409P6
                // apmu:CLK_APMU_GPU: selector 4 -> mpmu:CLK_MPMU_PLL1_1228
                // apmu:CLK_APMU_GPU: selector 5 -> pll:CLK_PLL2_D3
                // apmu:CLK_APMU_GPU: selector 7 -> pll:CLK_PLL2_D5
                If (LOr (LOr (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)), LEqual (Local0, 4)), LEqual (Local0, 5)), LEqual (Local0, 7)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.GPUC,
                    })
                }
                // apmu:CLK_APMU_GPU: selector 6 -> pll:CLK_PLL2_D4
                If (LEqual (Local0, 6))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.PLLS.P2D4,
                        \_SB.CCU0.APMU.GPUC,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD42828CC [20:18]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // I2C0: \_SB.I2C0; 2 distinct resource lists
            Method (PR00, 0, NotSerialized)
            {
                // Mux: apbc:CLK_APBC_TWSI0
                Store (And (ShiftRight (\_SB.CCU0.APBC.REGS.R00B, 4), 0x7), Local0)
                // apbc:CLK_APBC_TWSI0: selector 0 -> mpmu:CLK_MPMU_PLL1_31P5
                If (LEqual (Local0, 0))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APBC.TW0B,
                        \_SB.CCU0.MPMU.P315,
                        \_SB.CCU0.APBC.TW0F,
                    })
                }
                // apbc:CLK_APBC_TWSI0: selector 1 -> mpmu:CLK_MPMU_PLL1_51P2
                // apbc:CLK_APBC_TWSI0: selector 2 -> mpmu:CLK_MPMU_PLL1_61P44
                If (LOr (LEqual (Local0, 1), LEqual (Local0, 2)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APBC.TW0B,
                        \_SB.CCU0.APBC.TW0F,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD401502C [6:4]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // I2C1: \_SB.I2C1; 2 distinct resource lists
            Method (PR01, 0, NotSerialized)
            {
                // Mux: apbc:CLK_APBC_TWSI1
                Store (And (ShiftRight (\_SB.CCU0.APBC.REGS.R00C, 4), 0x7), Local0)
                // apbc:CLK_APBC_TWSI1: selector 0 -> mpmu:CLK_MPMU_PLL1_31P5
                If (LEqual (Local0, 0))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APBC.TW1B,
                        \_SB.CCU0.MPMU.P315,
                        \_SB.CCU0.APBC.TW1F,
                    })
                }
                // apbc:CLK_APBC_TWSI1: selector 1 -> mpmu:CLK_MPMU_PLL1_51P2
                // apbc:CLK_APBC_TWSI1: selector 2 -> mpmu:CLK_MPMU_PLL1_61P44
                If (LOr (LEqual (Local0, 1), LEqual (Local0, 2)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APBC.TW1B,
                        \_SB.CCU0.APBC.TW1F,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD4015030 [6:4]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // I2C2: \_SB.I2C2; 2 distinct resource lists
            Method (PR02, 0, NotSerialized)
            {
                // Mux: apbc:CLK_APBC_TWSI2
                Store (And (ShiftRight (\_SB.CCU0.APBC.REGS.R00E, 4), 0x7), Local0)
                // apbc:CLK_APBC_TWSI2: selector 0 -> mpmu:CLK_MPMU_PLL1_31P5
                If (LEqual (Local0, 0))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APBC.TW2B,
                        \_SB.CCU0.MPMU.P315,
                        \_SB.CCU0.APBC.TW2F,
                    })
                }
                // apbc:CLK_APBC_TWSI2: selector 1 -> mpmu:CLK_MPMU_PLL1_51P2
                // apbc:CLK_APBC_TWSI2: selector 2 -> mpmu:CLK_MPMU_PLL1_61P44
                If (LOr (LEqual (Local0, 1), LEqual (Local0, 2)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APBC.TW2B,
                        \_SB.CCU0.APBC.TW2F,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD4015038 [6:4]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // I2C3: \_SB.I2C3; 2 distinct resource lists
            Method (PR03, 0, NotSerialized)
            {
                // Mux: apbc2:CLK_APBC2_SEC_TWSI3
                Store (And (ShiftRight (\_SB.CCU0.APC2.REGS.R002, 4), 0x7), Local0)
                // apbc2:CLK_APBC2_SEC_TWSI3: selector 0 -> mpmu:CLK_MPMU_PLL1_31P5
                If (LEqual (Local0, 0))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APC2.TW3B,
                        \_SB.CCU0.MPMU.P315,
                        \_SB.CCU0.APC2.TW3F,
                    })
                }
                // apbc2:CLK_APBC2_SEC_TWSI3: selector 1 -> mpmu:CLK_MPMU_PLL1_51P2
                // apbc2:CLK_APBC2_SEC_TWSI3: selector 2 -> mpmu:CLK_MPMU_PLL1_61P44
                If (LOr (LEqual (Local0, 1), LEqual (Local0, 2)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APC2.TW3B,
                        \_SB.CCU0.APC2.TW3F,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xF0610008 [6:4]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // I2C6: \_SB.I2C6; 2 distinct resource lists
            Method (PR06, 0, NotSerialized)
            {
                // Mux: apbc:CLK_APBC_TWSI6
                Store (And (ShiftRight (\_SB.CCU0.APBC.REGS.R00O, 4), 0x7), Local0)
                // apbc:CLK_APBC_TWSI6: selector 0 -> mpmu:CLK_MPMU_PLL1_31P5
                If (LEqual (Local0, 0))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APBC.TW6B,
                        \_SB.CCU0.MPMU.P315,
                        \_SB.CCU0.APBC.TW6F,
                    })
                }
                // apbc:CLK_APBC_TWSI6: selector 1 -> mpmu:CLK_MPMU_PLL1_51P2
                // apbc:CLK_APBC_TWSI6: selector 2 -> mpmu:CLK_MPMU_PLL1_61P44
                If (LOr (LEqual (Local0, 1), LEqual (Local0, 2)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APBC.TW6B,
                        \_SB.CCU0.APBC.TW6F,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD4015060 [6:4]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // IC06: \_SB.IC06; 2 distinct resource lists
            Method (PRC6, 0, NotSerialized)
            {
                // Mux: apbc:CLK_APBC_TWSI6
                Store (And (ShiftRight (\_SB.CCU0.APBC.REGS.R00O, 4), 0x7), Local0)
                // apbc:CLK_APBC_TWSI6: selector 0 -> mpmu:CLK_MPMU_PLL1_31P5
                If (LEqual (Local0, 0))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APBC.TW6B,
                        \_SB.CCU0.MPMU.P315,
                        \_SB.CCU0.APBC.TW6F,
                    })
                }
                // apbc:CLK_APBC_TWSI6: selector 1 -> mpmu:CLK_MPMU_PLL1_51P2
                // apbc:CLK_APBC_TWSI6: selector 2 -> mpmu:CLK_MPMU_PLL1_61P44
                If (LOr (LEqual (Local0, 1), LEqual (Local0, 2)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APBC.TW6B,
                        \_SB.CCU0.APBC.TW6F,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD4015060 [6:4]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // KBC0: \_SB.KBC0; 1 distinct resource lists
            Method (PRKB, 0, NotSerialized)
            {
                Return (Package ()
                {
                })
            }

            // PCI0: \_SB.PCI0; 1 distinct resource lists
            Method (PRP0, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.PCAB,
                    \_SB.CCU0.PLLS.P2D6,
                    \_SB.CCU0.APMU.PCAM,
                    \_SB.CCU0.APMU.PCAS,
                })
            }

            // PCI1: \_SB.PCI1; 1 distinct resource lists
            Method (PRP1, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.PCBB,
                    \_SB.CCU0.PLLS.P2D6,
                    \_SB.CCU0.APMU.PCBM,
                    \_SB.CCU0.APMU.PCBS,
                })
            }

            // PCI2: \_SB.PCI2; 1 distinct resource lists
            Method (PRP2, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.PCCB,
                    \_SB.CCU0.PLLS.P2D6,
                    \_SB.CCU0.APMU.PCCM,
                    \_SB.CCU0.APMU.PCCS,
                })
            }

            // PCI3: \_SB.PCI3; 1 distinct resource lists
            Method (PRP3, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.PCDB,
                    \_SB.CCU0.PLLS.P2D6,
                    \_SB.CCU0.APMU.PCDM,
                    \_SB.CCU0.APMU.PCDS,
                })
            }

            // PCI4: \_SB.PCI4; 1 distinct resource lists
            Method (PRP4, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.PCEB,
                    \_SB.CCU0.PLLS.P2D6,
                    \_SB.CCU0.APMU.PCEM,
                    \_SB.CCU0.APMU.PCES,
                })
            }

            // PDMA: \_SB.PDMA; 1 distinct resource lists
            Method (PRDM, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.DMAC,
                })
            }

            // QSPI: \_SB.QSPI; 3 distinct resource lists
            Method (PRQS, 0, NotSerialized)
            {
                // Mux: apmu:CLK_APMU_QSPI
                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R00O, 6), 0x7), Local0)
                // apmu:CLK_APMU_QSPI: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                // apmu:CLK_APMU_QSPI: selector 2 -> mpmu:CLK_MPMU_PLL1_307P2
                // apmu:CLK_APMU_QSPI: selector 3 -> mpmu:CLK_MPMU_PLL1_245P76
                // apmu:CLK_APMU_QSPI: selector 6 -> mpmu:CLK_MPMU_PLL1_491
                If (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 2)), LEqual (Local0, 3)), LEqual (Local0, 6)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.QSPB,
                        \_SB.CCU0.APMU.QSPF,
                    })
                }
                // apmu:CLK_APMU_QSPI: selector 1 -> pll:CLK_PLL2_D8
                If (LEqual (Local0, 1))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.QSPB,
                        \_SB.CCU0.PLLS.P2D8,
                        \_SB.CCU0.APMU.QSPF,
                    })
                }
                // apmu:CLK_APMU_QSPI: selector 4 -> reserved_clk
                // apmu:CLK_APMU_QSPI: selector 7 -> reserved_clk
                If (LOr (LEqual (Local0, 4), LEqual (Local0, 7)))
                {
                    Store ("K3 CCU: invalid parent for apmu:CLK_APMU_QSPI", Debug)
                    Return (Zero)
                }
                // apmu:CLK_APMU_QSPI: selector 5 -> pll:CLK_PLL1_DX
                If (LEqual (Local0, 5))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.QSPB,
                        \_SB.CCU0.PLLS.P1DX,
                        \_SB.CCU0.APMU.QSPF,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD4282860 [8:6]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // SDC0: \_SB.SDC0; 3 distinct resource lists
            Method (PRS0, 0, NotSerialized)
            {
                // Mux: apmu:CLK_APMU_SDH0
                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R00L, 5), 0x7), Local0)
                // apmu:CLK_APMU_SDH0: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                // apmu:CLK_APMU_SDH0: selector 1 -> mpmu:CLK_MPMU_PLL1_614
                // apmu:CLK_APMU_SDH0: selector 3 -> pll:CLK_PLL2_D5
                If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 3)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.SDAX,
                        \_SB.CCU0.APMU.SDH0,
                    })
                }
                // apmu:CLK_APMU_SDH0: selector 2 -> pll:CLK_PLL2_D8
                If (LEqual (Local0, 2))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.SDAX,
                        \_SB.CCU0.PLLS.P2D8,
                        \_SB.CCU0.APMU.SDH0,
                    })
                }
                // apmu:CLK_APMU_SDH0: selector 4 -> reserved_clk
                // apmu:CLK_APMU_SDH0: selector 5 -> reserved_clk
                If (LOr (LEqual (Local0, 4), LEqual (Local0, 5)))
                {
                    Store ("K3 CCU: invalid parent for apmu:CLK_APMU_SDH0", Debug)
                    Return (Zero)
                }
                // apmu:CLK_APMU_SDH0: selector 6 -> pll:CLK_PLL1_DX
                If (LEqual (Local0, 6))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.SDAX,
                        \_SB.CCU0.PLLS.P1DX,
                        \_SB.CCU0.APMU.SDH0,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD4282854 [7:5]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // SDC1: \_SB.SDC1; 3 distinct resource lists
            Method (PRS1, 0, NotSerialized)
            {
                // Mux: apmu:CLK_APMU_SDH1
                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R00M, 5), 0x7), Local0)
                // apmu:CLK_APMU_SDH1: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                // apmu:CLK_APMU_SDH1: selector 1 -> mpmu:CLK_MPMU_PLL1_614
                // apmu:CLK_APMU_SDH1: selector 3 -> pll:CLK_PLL2_D5
                If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 3)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.SDAX,
                        \_SB.CCU0.APMU.SDH1,
                    })
                }
                // apmu:CLK_APMU_SDH1: selector 2 -> pll:CLK_PLL2_D8
                If (LEqual (Local0, 2))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.SDAX,
                        \_SB.CCU0.PLLS.P2D8,
                        \_SB.CCU0.APMU.SDH1,
                    })
                }
                // apmu:CLK_APMU_SDH1: selector 4 -> reserved_clk
                // apmu:CLK_APMU_SDH1: selector 5 -> reserved_clk
                If (LOr (LEqual (Local0, 4), LEqual (Local0, 5)))
                {
                    Store ("K3 CCU: invalid parent for apmu:CLK_APMU_SDH1", Debug)
                    Return (Zero)
                }
                // apmu:CLK_APMU_SDH1: selector 6 -> pll:CLK_PLL1_DX
                If (LEqual (Local0, 6))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.SDAX,
                        \_SB.CCU0.PLLS.P1DX,
                        \_SB.CCU0.APMU.SDH1,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD4282858 [7:5]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // SDC2: \_SB.SDC2; 3 distinct resource lists
            Method (PRS2, 0, NotSerialized)
            {
                // Mux: apmu:CLK_APMU_SDH2
                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R01K, 5), 0x7), Local0)
                // apmu:CLK_APMU_SDH2: selector 0 -> mpmu:CLK_MPMU_PLL1_409P6
                // apmu:CLK_APMU_SDH2: selector 1 -> mpmu:CLK_MPMU_PLL1_614
                // apmu:CLK_APMU_SDH2: selector 3 -> mpmu:CLK_MPMU_PLL1_819
                If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 3)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.SDAX,
                        \_SB.CCU0.APMU.SDH2,
                    })
                }
                // apmu:CLK_APMU_SDH2: selector 2 -> pll:CLK_PLL2_D8
                If (LEqual (Local0, 2))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.SDAX,
                        \_SB.CCU0.PLLS.P2D8,
                        \_SB.CCU0.APMU.SDH2,
                    })
                }
                // apmu:CLK_APMU_SDH2: selector 4 -> reserved_clk
                // apmu:CLK_APMU_SDH2: selector 5 -> reserved_clk
                If (LOr (LEqual (Local0, 4), LEqual (Local0, 5)))
                {
                    Store ("K3 CCU: invalid parent for apmu:CLK_APMU_SDH2", Debug)
                    Return (Zero)
                }
                // apmu:CLK_APMU_SDH2: selector 6 -> pll:CLK_PLL1_DX
                If (LEqual (Local0, 6))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.SDAX,
                        \_SB.CCU0.PLLS.P1DX,
                        \_SB.CCU0.APMU.SDH2,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD42828E0 [7:5]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // TSEN: \_SB.TSEN; 1 distinct resource lists
            Method (PRTS, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APBC.TSNB,
                    \_SB.CCU0.APBC.TSNF,
                })
            }

            // UFS0: \_SB.UFS0; 2 distinct resource lists
            Method (PRUF, 0, NotSerialized)
            {
                // Mux: apmu:CLK_APMU_UFS_ACLK
                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R04A, 2), 0x7), Local0)
                // apmu:CLK_APMU_UFS_ACLK: selector 0 -> mpmu:CLK_MPMU_PLL1_491
                // apmu:CLK_APMU_UFS_ACLK: selector 1 -> mpmu:CLK_MPMU_PLL1_409P6
                // apmu:CLK_APMU_UFS_ACLK: selector 3 -> pll:CLK_PLL2_D5
                If (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 3)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.UFSA,
                    })
                }
                // apmu:CLK_APMU_UFS_ACLK: selector 2 -> pll:CLK_PLL2_D6
                If (LEqual (Local0, 2))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.PLLS.P2D6,
                        \_SB.CCU0.APMU.UFSA,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD4282A68 [4:2]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }

            // USB2: \_SB.USB2; 1 distinct resource lists
            Method (PRU2, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.U2BS,
                })
            }

            // USBA: \_SB.USBA; 1 distinct resource lists
            Method (PRUA, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.U3AB,
                })
            }

            // USBB: \_SB.USBB; 1 distinct resource lists
            Method (PRUB, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.U3BB,
                })
            }

            // USBC: \_SB.USBC; 1 distinct resource lists
            Method (PRUC, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.U3CB,
                })
            }

            // USBD: \_SB.USBD; 1 distinct resource lists
            Method (PRUD, 0, NotSerialized)
            {
                Return (Package ()
                {
                    \_SB.CCU0.APMU.U3DB,
                })
            }

            // VPU0: \_SB.VPU0; 2 distinct resource lists
            Method (PRV0, 0, NotSerialized)
            {
                // Mux: apmu:CLK_APMU_VPU
                Store (And (ShiftRight (\_SB.CCU0.APMU.REGS.R015, 10), 0x7), Local0)
                // apmu:CLK_APMU_VPU: selector 0 -> mpmu:CLK_MPMU_PLL1_614
                // apmu:CLK_APMU_VPU: selector 1 -> mpmu:CLK_MPMU_PLL1_491
                // apmu:CLK_APMU_VPU: selector 2 -> mpmu:CLK_MPMU_PLL1_819
                // apmu:CLK_APMU_VPU: selector 3 -> mpmu:CLK_MPMU_PLL1_409P6
                // apmu:CLK_APMU_VPU: selector 4 -> mpmu:CLK_MPMU_PLL1_1228
                // apmu:CLK_APMU_VPU: selector 5 -> pll:CLK_PLL2_D3
                // apmu:CLK_APMU_VPU: selector 7 -> pll:CLK_PLL2_D5
                If (LOr (LOr (LOr (LOr (LOr (LOr (LEqual (Local0, 0), LEqual (Local0, 1)), LEqual (Local0, 2)), LEqual (Local0, 3)), LEqual (Local0, 4)), LEqual (Local0, 5)), LEqual (Local0, 7)))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.APMU.VPUC,
                    })
                }
                // apmu:CLK_APMU_VPU: selector 6 -> pll:CLK_PLL2_D4
                If (LEqual (Local0, 6))
                {
                    Return (Package ()
                    {
                        \_SB.CCU0.PLLS.P2D4,
                        \_SB.CCU0.APMU.VPUC,
                    })
                }
                Store ("K3 CCU: reserved mux at 0xD42828A4 [12:10]", Debug)
                Store (Local0, Debug)
                Return (Zero)
            }
        }

        Method (CKPR, 1, Serialized)
        {
            If (LNotEqual (ObjectType (Arg0), 2))
            {
                Store ("K3 CCU: CKPR expects a string identifier", Debug)
                Return (Zero)
            }
            If (LEqual (Arg0, "COM0"))
            {
                Return (\_SB.CCU0.LIST.PRC0 ())
            }
            If (LEqual (Arg0, "COM2"))
            {
                Return (\_SB.CCU0.LIST.PRC2 ())
            }
            If (LEqual (Arg0, "DP01"))
            {
                Return (\_SB.CCU0.LIST.PRDP ())
            }
            If (LEqual (Arg0, "DPU1"))
            {
                Return (\_SB.CCU0.LIST.PRD1 ())
            }
            If (LEqual (Arg0, "EFU0"))
            {
                Return (\_SB.CCU0.LIST.PRF0 ())
            }
            If (LEqual (Arg0, "EFU7"))
            {
                Return (\_SB.CCU0.LIST.PRF7 ())
            }
            If (LEqual (Arg0, "ESPI"))
            {
                Return (\_SB.CCU0.LIST.PRES ())
            }
            If (LEqual (Arg0, "ETH0"))
            {
                Return (\_SB.CCU0.LIST.PRE0 ())
            }
            If (LEqual (Arg0, "ETH1"))
            {
                Return (\_SB.CCU0.LIST.PRE1 ())
            }
            If (LEqual (Arg0, "ETH2"))
            {
                Return (\_SB.CCU0.LIST.PRE2 ())
            }
            If (LEqual (Arg0, "ETH3"))
            {
                Return (\_SB.CCU0.LIST.PRE3 ())
            }
            If (LEqual (Arg0, "GPIO"))
            {
                Return (\_SB.CCU0.LIST.PRGP ())
            }
            If (LEqual (Arg0, "GPU0"))
            {
                Return (\_SB.CCU0.LIST.PRG0 ())
            }
            If (LEqual (Arg0, "I2C0"))
            {
                Return (\_SB.CCU0.LIST.PR00 ())
            }
            If (LEqual (Arg0, "I2C1"))
            {
                Return (\_SB.CCU0.LIST.PR01 ())
            }
            If (LEqual (Arg0, "I2C2"))
            {
                Return (\_SB.CCU0.LIST.PR02 ())
            }
            If (LEqual (Arg0, "I2C3"))
            {
                Return (\_SB.CCU0.LIST.PR03 ())
            }
            If (LEqual (Arg0, "I2C6"))
            {
                Return (\_SB.CCU0.LIST.PR06 ())
            }
            If (LEqual (Arg0, "IC06"))
            {
                Return (\_SB.CCU0.LIST.PRC6 ())
            }
            If (LEqual (Arg0, "KBC0"))
            {
                Return (\_SB.CCU0.LIST.PRKB ())
            }
            If (LEqual (Arg0, "PCI0"))
            {
                Return (\_SB.CCU0.LIST.PRP0 ())
            }
            If (LEqual (Arg0, "PCI1"))
            {
                Return (\_SB.CCU0.LIST.PRP1 ())
            }
            If (LEqual (Arg0, "PCI2"))
            {
                Return (\_SB.CCU0.LIST.PRP2 ())
            }
            If (LEqual (Arg0, "PCI3"))
            {
                Return (\_SB.CCU0.LIST.PRP3 ())
            }
            If (LEqual (Arg0, "PCI4"))
            {
                Return (\_SB.CCU0.LIST.PRP4 ())
            }
            If (LEqual (Arg0, "PDMA"))
            {
                Return (\_SB.CCU0.LIST.PRDM ())
            }
            If (LEqual (Arg0, "QSPI"))
            {
                Return (\_SB.CCU0.LIST.PRQS ())
            }
            If (LEqual (Arg0, "SDC0"))
            {
                Return (\_SB.CCU0.LIST.PRS0 ())
            }
            If (LEqual (Arg0, "SDC1"))
            {
                Return (\_SB.CCU0.LIST.PRS1 ())
            }
            If (LEqual (Arg0, "SDC2"))
            {
                Return (\_SB.CCU0.LIST.PRS2 ())
            }
            If (LEqual (Arg0, "TSEN"))
            {
                Return (\_SB.CCU0.LIST.PRTS ())
            }
            If (LEqual (Arg0, "UFS0"))
            {
                Return (\_SB.CCU0.LIST.PRUF ())
            }
            If (LEqual (Arg0, "USB2"))
            {
                Return (\_SB.CCU0.LIST.PRU2 ())
            }
            If (LEqual (Arg0, "USBA"))
            {
                Return (\_SB.CCU0.LIST.PRUA ())
            }
            If (LEqual (Arg0, "USBB"))
            {
                Return (\_SB.CCU0.LIST.PRUB ())
            }
            If (LEqual (Arg0, "USBC"))
            {
                Return (\_SB.CCU0.LIST.PRUC ())
            }
            If (LEqual (Arg0, "USBD"))
            {
                Return (\_SB.CCU0.LIST.PRUD ())
            }
            If (LEqual (Arg0, "VPU0"))
            {
                Return (\_SB.CCU0.LIST.PRV0 ())
            }
            Store ("K3 CCU: unknown CKPR identifier", Debug)
            Store (Arg0, Debug)
            Return (Zero)
        }
    }
}
