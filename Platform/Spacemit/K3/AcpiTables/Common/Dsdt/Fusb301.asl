/** @file
  K3 FUSB301 USB Type-C DRP port controller (shared by all boards).

  K3_FUSB301 (BusPath, I2cAddr, GpioPin, TryRole)
      FUS0 device + CON0 connector, no graph endpoints
  K3_FUSB301_ROLE_SWITCH (BusName, RsPath)
      adds connector port@0 paired with the USB controller role switch
  K3_FUSB301_MUX (BusName, SwEpPath)
      adds connector port@1 paired with the orientation switch

      BusPath  - I2C controller path, e.g. "\\_SB.I2C0"
      FepPath  - CON0.EP00 path, e.g. "\\_SB.I2C0.FUS0.CON0.EP00"
      I2cAddr  - 7-bit I2C slave address (0x25)
      GpioPin  - interrupt GPIO (58 on COM260, 85 on pico-itx/FML13V05)
      TryRole  - "try-power-role" ("sink"/"source")
      BusName  - I2C controller name, e.g. I2C0 (for Scope injection)
      RsPath   - role-switch endpoint path, e.g. "\\_SB.USBA.EP00"
      SwEpPath - orientation-switch endpoint path, e.g. "\\_SB.TCOR.EP00"

  The TCPC uses SPMT0010 with PRP0001 in _CID so a kernel that knows
  SPMT0010 matches on that first, while one that does not falls back to the
  DT-compatible string "onsemi,fusb301".

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#define K3_FUSB301(BusPath, FepPath, I2cAddr, GpioPin, TryRole)                        \
    Device (FUS0)                                                             \
    {                                                                         \
        Name (_HID, "SPMT0010")                                               \
        Name (_CID, Package () { "PRP0001" })                                 \
                                                                              \
        Name (_CRS, ResourceTemplate ()                                       \
        {                                                                     \
            I2cSerialBusV2 (                                                  \
                I2cAddr, ControllerInitiated, K3_I2C_BUS_FREQUENCY,           \
                AddressingMode7Bit, BusPath,                                  \
                0x00, ResourceConsumer,                                       \
            )                                                                 \
            GpioInt (Edge, ActiveLow, ExclusiveAndWake, PullUp, 0,            \
                     "\\_SB.GPIO") { GpioPin }                                \
        })                                                                    \
                                                                              \
        Name (_DSD, Package ()                                                \
        {                                                                     \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),                 \
            Package ()                                                        \
            {                                                                 \
                Package (2) { "compatible", "onsemi,fusb301" },               \
            },                                                                \
            /* graph entry: lets the fusb301 driver find CON0 without a      */\
            /* named "connector" child (NameSeg is 4 chars max)              */\
            ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b"),                  \
            Package ()                                                        \
            {                                                                 \
                Package (2) { "port@0", "FPRT" },                             \
            }                                                                 \
        })                                                                    \
                                                                              \
        Name (FPRT, Package ()                                                \
        {                                                                     \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),                 \
            Package ()                                                        \
            {                                                                 \
                Package (2) { "reg", 0 },                                     \
            },                                                                \
            ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b"),                  \
            Package ()                                                        \
            {                                                                 \
                Package (2) { "endpoint@0", "FEP0" },                         \
            }                                                                 \
        })                                                                    \
                                                                              \
        Name (FEP0, Package ()                                                \
        {                                                                     \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),                 \
            Package ()                                                        \
            {                                                                 \
                Package (2) { "reg", 0 },                                     \
                Package (2) { "remote-endpoint", FepPath },             \
            }                                                                 \
        })                                                                    \
                                                                              \
        Method (_STA, 0, NotSerialized) {                                     \
            Return (0x0F)                                                     \
        }                                                                     \
                                                                              \
        Device (CON0)                                                         \
        {                                                                     \
            Name (_ADR, 0)                                                    \
            Name (_DSD, Package ()                                            \
            {                                                                 \
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),             \
                Package ()                                                    \
                {                                                             \
                    Package (2) { "compatible", "usb-c-connector" },          \
                    Package (2) { "data-role", "dual" },                      \
                    Package (2) { "power-role", "dual" },                     \
                    Package (2) { "try-power-role", TryRole },                \
                },                                                            \
                ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b"),              \
                Package ()                                                    \
                {                                                             \
                    Package (2) { "port@0", "PRT0" },                         \
                    Package (2) { "port@1", "PRT1" },                         \
                }                                                             \
            })                                                                \
        }                                                                     \
    }

// Connector port@0: pairs the connector with the USB controller's
// role-switch endpoint.  Every FUSB301 is DRP and needs this.
#define K3_FUSB301_ROLE_SWITCH(BusName, RsPath)                               \
    Scope (\_SB.BusName.FUS0.CON0)                                            \
    {                                                                         \
        Name (PRT0, Package ()                                                \
        {                                                                     \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),                 \
            Package ()                                                        \
            {                                                                 \
                Package (2) { "reg", 0 },                                     \
            },                                                                \
            ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b"),                  \
            Package ()                                                        \
            {                                                                 \
                Package (2) { "endpoint@0", "EP00" },                         \
            }                                                                 \
        })                                                                    \
                                                                              \
        Name (EP00, Package ()                                                \
        {                                                                     \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),                 \
            Package ()                                                        \
            {                                                                 \
                Package (2) { "reg", 0 },                                     \
                Package (2) { "remote-endpoint", RsPath },                    \
            }                                                                 \
        })                                                                    \
    }

// Connector port@1: pairs the connector with the SuperSpeed orientation
// switch.  Only for boards whose mux has no hardware auto-detect.
#define K3_FUSB301_MUX(BusName, SwEpPath)                                     \
    Scope (\_SB.BusName.FUS0.CON0)                                            \
    {                                                                         \
        Name (PRT1, Package ()                                                \
        {                                                                     \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),                 \
            Package ()                                                        \
            {                                                                 \
                Package (2) { "reg", 1 },                                     \
            },                                                                \
            ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b"),                  \
            Package ()                                                        \
            {                                                                 \
                Package (2) { "endpoint@0", "EP01" },                         \
            }                                                                 \
        })                                                                    \
                                                                              \
        Name (EP01, Package ()                                                \
        {                                                                     \
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),                 \
            Package ()                                                        \
            {                                                                 \
                Package (2) { "reg", 0 },                                     \
                Package (2) { "remote-endpoint", SwEpPath },                  \
            }                                                                 \
        })                                                                    \
    }
