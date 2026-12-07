/** @file
  K3 I2C (TWSI) controller definitions.

  Each board instantiates only the controllers exposed by its DSDT.
  K3_I2C_BUS_FREQUENCY matches PcdI2cControllerConfigs.ClockRate and is
  published as the "clock-frequency" device property.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#define K3_I2C_BUS_FREQUENCY  400000
#define K3_I2C_FUNC_FREQUENCY 31507692
#define K3_I2C_REGISTER_SIZE  0x38

#define K3_I2C_CONTROLLER(I2cName, Uid, Base, Irq, TcrAddr)                   \
    Device (I2cName)                                                         \
    {                                                                        \
        Name (_HID, "SPMT0002")                                             \
        Name (_UID, Uid)                                                    \
        Name (_DEP, Package () { \_SB.IC00 })                               \
        Name (_CRS, ResourceTemplate ()                                     \
        {                                                                    \
            Memory32Fixed (                                                  \
                ReadWrite,                                                   \
                Base,                                                        \
                K3_I2C_REGISTER_SIZE                                         \
                )                                                            \
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive)       \
            {                                                                \
                Irq                                                          \
            }                                                                \
        })                                                                   \
        Name (_DSD, Package ()                                              \
        {                                                                    \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),                \
            Package ()                                                       \
            {                                                                \
                Package (2) { "clock-frequency", K3_I2C_BUS_FREQUENCY },     \
                Package (2) { "spacemit,func-clock-frequency", K3_I2C_FUNC_FREQUENCY }, \
            }                                                                \
        })                                                                   \
    }

#define K3_I2C_CLOCKS(I2cName, ClockId)                                       \
    Scope (I2cName)                                                          \
    {                                                                        \
        Method (_PR0, 0, Serialized)                                         \
        {                                                                    \
            Return (\_SB.CCU0.CKPR (ClockId))                                \
        }                                                                    \
    }

#define K3_I2C0()                                                            \
    K3_I2C_CONTROLLER (I2C0, 0, 0xD4010800, 36, 0xD401502C)                  \
    K3_I2C_CLOCKS (I2C0, "I2C0")
#define K3_I2C1()                                                            \
    K3_I2C_CONTROLLER (I2C1, 1, 0xD4011000, 37, 0xD4015030)                  \
    K3_I2C_CLOCKS (I2C1, "I2C1")
#define K3_I2C2()                                                            \
    K3_I2C_CONTROLLER (I2C2, 2, 0xD4012000, 38, 0xD4015038)                  \
    K3_I2C_CLOCKS (I2C2, "I2C2")
#define K3_I2C3()                                                            \
    K3_I2C_CONTROLLER (I2C3, 3, 0xF0614000, 39, 0xF0610008)                  \
    K3_I2C_CLOCKS (I2C3, "I2C3")
#define K3_I2C4()  K3_I2C_CONTROLLER (I2C4, 4, 0xD4012800, 40, 0xD4015040)
#define K3_I2C5()  K3_I2C_CONTROLLER (I2C5, 5, 0xD4013800, 41, 0xD401504C)
#define K3_I2C6()                                                            \
    K3_I2C_CONTROLLER (I2C6, 6, 0xD4018800, 70, 0xD4015060)                  \
    K3_I2C_CLOCKS (I2C6, "I2C6")
#define K3_I2C8()  K3_I2C_CONTROLLER (I2C8, 8, 0xD401D800, 19, 0xD4015020)
