Muse-Pico Platform
=======================

# Summary

This is a port of TianoCore UEFI firmware for SpacemiT K3-based platforms. The firmware supports multiple board configurations through a SKU selection mechanism and can describe hardware to the OS via either ACPI tables or a Device Tree.

## Supported Platforms

This UEFI firmware supports the following SpacemiT K3 hardware platforms:

### MUSE-Pico (SKU ID: 5)
The [Muse-Pico](https://www.spacemit.com/community/development-kit/k3-pico-itx) is a Pico-ITX single-board computer delivering up to 60 TOPS of AI performance. It features a unified memory architecture shared between 8 CPU cores and 8 AI acceleration cores, onboard high-speed UFS storage, and a 10GbE optical networking interface — designed for scientific computing and AI workloads.

**Key features:**
- UFS storage
- GMAC0 ethernet (10GbE optical)
- USB 3.0 Ports A/B/C/D + USB 2.0
- PCIe Ports A/B/C/E
- eDP and DisplayPort output
- FUSB301 Type-C controller on I2C1

### COM260 (SKU ID: 1)
The [CoM260](https://www.spacemit.com/community/development-kit/k3-com260) is a module based on the SpacemiT K3 SoC.

**Key features:**
- UFS storage
- GMAC1 ethernet
- USB 3.0 Ports A/B + USB 2.0
- PCIe Ports A/D/E
- DisplayPort via Type-C
- SD card support
- FUSB301 Type-C controller on I2C0
- CTF2301 FAN controller

### FML13V05 (SKU ID: 2)
A laptop platform powered by the SpacemiT K3 SoC (DeepComputing collaboration).

**Key features:**
- UFS storage
- No wired ethernet (WiFi via PCIe)
- USB 3.0 Ports A/B/C/D (Type-C) + USB 2.0 internal hub
- PCIe Ports A (WiFi) and E
- Internal eDP panel + external DisplayPort via Type-C (ANX7447)
- SD card support

### EVB (SKU ID: 3)
The SpacemiT K3 evaluation board with full hardware capabilities exposed.

**Key features:**
- eMMC storage support
- All 4 GMAC ethernet ports (GMAC0/1/2/3)
- USB 2.0 host only (PCIe/USB combo controllers disabled)
- All 5 PCIe Ports (A/B/C/D/E)
- SD card and SDIO support
- Minimal I2C configuration (EEPROM only)

### AI-BOOK (SKU ID: 4)
A laptop platform powered by the SpacemiT K3 SoC with an embedded controller on eSPI.

**Key features:**
- UFS storage
- No wired ethernet (both GMAC controllers off; WiFi via PCIe)
- 2x Type-C (Port A DRD + Port B) + 2x Type-A (Port C/D) + USB 2.0 internal hub
- PCIe Port A (x4, M.2 M-Key SSD) and Port E (x1, WiFi)
- EC on eSPI providing the 8042 keyboard controller (KBC0)
- I2C1 + I2C2 only; no FUSB301

## SKU Selection

The firmware automatically detects the board type during boot through the `SkuSelectDxe` driver. Board-specific configurations are managed via PCDs (Platform Configuration Database) in the [MUSE-Pico.dsc](MUSE-Pico.dsc) file and its per-board `Boards/*Pcd.dsc.inc` fragments.

| SKU ID | Board        | Detection token(s)               |
|-------:|--------------|----------------------------------|
| 0      | Default      | unrecognized `model` fallback    |
| 1      | COM260       | `COM260`                         |
| 2      | FML13V05     | `FML13V05`                       |
| 3      | EVB          | `K3-EVB` / `K3_EVB` / `K3 EVB`   |
| 4      | AI-BOOK      | `AI-BOOK`                        |
| 5      | PICO-ITX     | `PICO-ITX` / `PICO ITX` / `DEB1` |

# Hardware Supported

All supported platforms are based on the SpacemiT K3 SoC, a 16-core 64-bit RISC-V AI processor.

**Unified AI Compute**

- 8-core K3 processor compliant with the RVA23 profile, delivering 60 TOPS of AI performance with IME extension and full virtualization support
- Unified memory architecture across CPU and AI cores, enabling deployment of 30B-parameter models

**Common Features Across Platforms**

- **Ready Out of the Box**: Onboard storage (UFS/eMMC) with speeds up to 3.4× faster than typical eMMC; Full-featured USB Type-C with 65 W PD and 4K DisplayPort support
- **Flexible Expansion**: Dual M.2 slots (B-Key and M-Key) on applicable platforms; M-Key supports 4-lane PCIe Gen3 for full-bandwidth NVMe SSD
- **Rapid Integration**: Onboard eDP/DP interfaces for HD display integration; Flexible I/O expansion via the RT24 real-time core; MUSE architecture with thermal and workload partitioning

![image](MUSE-Pico.png)


# Building

Build firmware using the GCC toolchain.

```bash
# Set environment
export GCC5_RISCV64_PREFIX=riscv64-unknown-linux-gnu-
export PYTHON_COMMAND=python3
export WORKSPACE=$PWD
export PACKAGES_PATH=$WORKSPACE/edk2:$WORKSPACE/edk2-platforms

# Build tools
source edk2/edksetup.sh
make -C edk2/BaseTools

# Build firmware (all SKUs; SKUID_IDENTIFIER = ALL)
build -a RISCV64 -p Platform/Spacemit/K3/MUSE-Pico/MUSE-Pico.dsc -t GCC5 -b DEBUG

# Build capsule for firmware update
build -a RISCV64 -p Platform/Spacemit/K3/MUSE-Pico/MUSE-PicoCapsule.dsc -t GCC5 -D FIRMWARE_IMAGE=./fitimage/MUSE-Pico/MUSE-Pico.itb
```

**Note:** The firmware includes runtime SKU detection, so a single firmware binary works across all supported boards.

## Hardware Description (ACPI vs Device Tree)

Both the ACPI and Device Tree producers are compiled into the firmware; which one
the OS boots with is a runtime selection made in the setup menu. The default is
Device Tree (`PcdAcpiPrefDefault = FALSE`).

In the FrontPage **Platform Configuration → ACPI/DTB Selection → O/S Hardware
Description**, choose **Device Tree** or **ACPI**, save and reboot. `AcpiConfigDxe`
then installs either `gEdkiiPlatformHasDeviceTreeGuid` or
`gEdkiiPlatformHasAcpiGuid`, gating dispatch of `FdtDxe` vs. `AcpiTableDxe`/
`AcpiFactoryDxe` (and the per-SKU `K3AcpiTables*` modules) accordingly.

The ACPI tables for each board are generated from
`Platform/Spacemit/K3/AcpiTables/` (FADT, MADT, RHCT, PPTT, SPCR, MCFG, CSRT, DSDT),
with board-specific DSDT fragments under `Common/Dsdt/`.

## Firmware Format

The output firmware image (`.itb`) uses the FIT (Flattened Image Tree) format, which bundles:
- The EDK2 firmware image (`.fd`)
- A DTB file used by both OpenSBI and EDK2


# Booting the Firmware

## Boot Flowchart

![image](boot_process_with_edk2.png)

## Boot Stages

**BootROM**

The BootROM is built into the SoC. It loads and transfers control to the FSBL.

**FSBL**

> **Note:** The FSBL is built from U-Boot SPL.

The FSBL is responsible for:
- Initializing DDR
- Loading OpenSBI and EDK2 into memory
- Refreshing the memory map and updating the DTB bundled with EDK2

**OpenSBI**

OpenSBI handles platform initialization for Muse-Pico. It runs as an independent firmware stage before EDK2, operating in M-mode as `FW_DYNAMIC`. It initializes platform-specific functions and transitions the subsequent EDK2 environment into S-mode.

**EDK2**

- **SEC**: Builds HOBs for memory, CPU, FV, stack, and processor SMBIOS information, then loads the DXE Core.
- **PEI**: Not present.
- **DXE**: A dispatcher loads drivers and components.
- **TSL**: The EDK2 Shell launches the GRUB2 EFI application, which loads the OS from the target partition.

# Limitations

## ACPI

ACPI support is implemented for all supported SKUs and enabled by default at
build time (`ACPI_ENABLE = TRUE`). Boot selection between ACPI and Device Tree is
a runtime choice (see [Hardware Description](#hardware-description-acpi-vs-device-tree)).

## Platform-Specific Limitations

### MUSE-Pico
- PCIe Port A/B dynamic lane allocation depends on device detection GPIO

### COM260
- FUSB301 Type-C controller location differs from other platforms (I2C0 vs I2C1)

### FML13V05
- No wired ethernet support (WiFi-only configuration)
- USB controllers share PCIe PHYs with Type-C ports

### EVB
- USB 3.0 combo controllers disabled to avoid PCIe PHY sharing conflicts
- Only independent USB 2.0 host controller is enabled

### AI-BOOK
- USB2 host controller (controller 4) is HS-only hardware
- No FUSB301 Type-C controller on this board
