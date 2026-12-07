/** @file
  Differentiated System Description Table Fields (DSDT)

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#define CPU_CPPC(Highest, Nominal, Domain) \
  Name (_CPC, Package () {                                        \
    23,      /* NumEntries */                                     \
    3,       /* Revision */                                       \
    Highest, /* Highest Performance */                            \
    Nominal, /* Nominal Performance */                            \
    614,     /* Lowest Nonlinear Performance */                   \
    614,     /* Lowest Performance */                             \
    ResourceTemplate () { /* Guaranteed Performance Register */   \
      Register (SystemMemory, 0, 0, 0, 0)                         \
    },                                                            \
    ResourceTemplate () { /* Desired Performance Register */      \
      Register (FFixedHW, 64, 0, 0x1000000000000005, 4)           \
    },                                                            \
    ResourceTemplate () { /* Minimum Performance Register */      \
      Register (SystemMemory, 0, 0, 0, 0)                         \
    },                                                            \
    ResourceTemplate () { /* Maximum Performance Register */      \
      Register (SystemMemory, 0, 0, 0, 0)                         \
    },                                                            \
    ResourceTemplate () { /* Performance Reduction Tolerance */   \
      Register (SystemMemory, 0, 0, 0, 0)                         \
    },                                                            \
    ResourceTemplate () { /* Time Window Register */              \
      Register (SystemMemory, 0, 0, 0, 0)                         \
    },                                                            \
    ResourceTemplate () { /* Counter Wraparound Time */           \
      Register (SystemMemory, 0, 0, 0, 0)                         \
    },                                                            \
    ResourceTemplate () { /* Reference Performance Counter */     \
      Register (FFixedHW, 64, 0, 0x2000000000000C01, 4)           \
    },                                                            \
    ResourceTemplate () { /* Delivered Performance Counter */     \
      Register (FFixedHW, 64, 0, 0x100000000000000C, 4)           \
    },                                                            \
    ResourceTemplate () { /* Performance Limited Register */      \
      Register (SystemMemory, 0, 0, 0, 0)                         \
    },                                                            \
    ResourceTemplate () { /* CPPC Enable Register */              \
      Register (SystemMemory, 0, 0, 0, 0)                         \
    },                                                            \
    ResourceTemplate () { /* Autonomous Selection Enable */       \
      Register (SystemMemory, 0, 0, 0, 0)                         \
    },                                                            \
    ResourceTemplate () { /* Autonomous Activity Window */        \
      Register (SystemMemory, 0, 0, 0, 0)                         \
    },                                                            \
    ResourceTemplate () { /* Energy Performance Preference */     \
      Register (SystemMemory, 0, 0, 0, 0)                         \
    },                                                            \
    Nominal, /* Reference Performance */                          \
    614,     /* Lowest Frequency */                               \
    Nominal, /* Nominal Frequency */                              \
  })                                                              \
  Name (_PSD, Package () {                                        \
    Package () {                                                  \
      5,        /* NumEntries */                                  \
      0,        /* Revision */                                    \
      Domain,   /* Domain */                                      \
      0xFD,     /* CoordType */                                   \
      8         /* NumProcessors */                               \
    }                                                             \
  })

#define CPU_DEVICE_X100(CpuName, Uid)                     \
Device (CpuName) {                                        \
  Name (_HID, "ACPI0007")                                 \
  Name (_UID, Uid)                                        \
  Method (_LPI, 0, NotSerialized) { Return (\_SB.LPI0) }  \
  CPU_CPPC (2400, 2200, 0)                                \
}

#define CPU_DEVICE_A100(CpuName, Uid)  \
Device (CpuName) {                     \
  Name (_HID, "ACPI0007")              \
  Name (_UID, Uid)                     \
  CPU_CPPC (2000, 1800, 1)             \
}

Scope (_SB) {
  Name (LPI0, Package () {
    0,                          // Version
    0,                          // Level Index
#ifdef LPI_NONRET_ENABLE
    2,                          // Count
#else
    1,
#endif

    Package () {
      1,                        // Min Residency
      1,                        // Worst case wake latency
      1,                        // Flags
      0,                        // Arch Context Lost Flags
      0,                        // Residency counter frequency
      0,                        // Enable parent state
      ResourceTemplate () {     // Entry method
        Register (FFixedHW, 64, 0, 0x0000000000000000, 4)
      },
      ResourceTemplate () {     // Residency Counter Register
        Register (SystemMemory, 0, 0, 0, 0)
      },
      ResourceTemplate () {     // Usage Counter Register
        Register (SystemMemory, 0, 0, 0, 0)
      },
      "WFI"                     // State Name
    },

#ifdef LPI_NONRET_ENABLE
    Package () {
      950,                      // Min Residency
      500,                      // Worst case wake latency
      1,                        // Flags
      1,                        // Arch Context Lost Flags
      0,                        // Residency counter frequency
      1,                        // Enable parent state
      ResourceTemplate () {     // Entry method
        Register (FFixedHW, 64, 0, 0x1000000090000000, 4)
      },
      ResourceTemplate () {     // Residency Counter Register
        Register (SystemMemory, 0, 0, 0, 0)
      },
      ResourceTemplate () {     // Usage Counter Register
        Register (SystemMemory, 0, 0, 0, 0)
      },
      "CpuNonRet"               // State Name
    },
#endif
  })

  Device (CL00) {
    Name (_HID, "ACPI0010")
    Name (_UID, 0x02000000)
#ifdef LPI_NONRET_ENABLE
    Name (_LPI, Package () {
      0,                          // Version
      0,                          // Level Index
      1,                          // Count

      Package () {
        2700,                     // Min Residency
        1500,                     // Worst case wake latency
        1,                        // Flags
        1,                        // Arch Context Lost Flags
        0,                        // Residency counter frequency
        0,                        // Enable parent state
        ResourceTemplate () {     // Entry method
          Register (FFixedHW, 64, 0, 0x1000000091000000, 4)
        },
        ResourceTemplate () {     // Residency Counter Register
          Register (SystemMemory, 0, 0, 0, 0)
        },
        ResourceTemplate () {     // Usage Counter Register
          Register (SystemMemory, 0, 0, 0, 0)
        },
        "ClusterNonRet"           // State Name
      },
    })
#endif

    CPU_DEVICE_X100 (CP00, 0)
    CPU_DEVICE_X100 (CP01, 1)
    CPU_DEVICE_X100 (CP02, 2)
    CPU_DEVICE_X100 (CP03, 3)
  } // Device (CL00)

  Device (CL01) {
    Name (_HID, "ACPI0010")
    Name (_UID, 0x02000001)
#ifdef LPI_NONRET_ENABLE
    Name (_LPI, Package () {
      0,                          // Version
      0,                          // Level Index
      1,                          // Count

      Package () {
        2700,                     // Min Residency
        1500,                     // Worst case wake latency
        1,                        // Flags
        1,                        // Arch Context Lost Flags
        0,                        // Residency counter frequency
        0,                        // Enable parent state
        ResourceTemplate () {     // Entry method
          Register (FFixedHW, 64, 0, 0x1000000091000000, 4)
        },
        ResourceTemplate () {     // Residency Counter Register
          Register (SystemMemory, 0, 0, 0, 0)
        },
        ResourceTemplate () {     // Usage Counter Register
          Register (SystemMemory, 0, 0, 0, 0)
        },
        "ClusterNonRet"           // State Name
      },
    })
#endif

    CPU_DEVICE_X100 (CP04, 4)
    CPU_DEVICE_X100 (CP05, 5)
    CPU_DEVICE_X100 (CP06, 6)
    CPU_DEVICE_X100 (CP07, 7)
  } // Device (CL01)

#if FixedPcdGet32 (PcdA100HartCount) > 0
  Device (CL02) {
    Name (_HID, "ACPI0010")
    Name (_UID, 0x02000002)
    CPU_DEVICE_A100 (CP08, 8)
    CPU_DEVICE_A100 (CP09, 9)
    CPU_DEVICE_A100 (CP10, 10)
    CPU_DEVICE_A100 (CP11, 11)
  }

  Device (CL03) {
    Name (_HID, "ACPI0010")
    Name (_UID, 0x02000003)
    CPU_DEVICE_A100 (CP12, 12)
    CPU_DEVICE_A100 (CP13, 13)
    CPU_DEVICE_A100 (CP14, 14)
    CPU_DEVICE_A100 (CP15, 15)
  }
#endif
}
