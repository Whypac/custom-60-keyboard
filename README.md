# custom-60-keyboard

A custom 60% mechanical keyboard project featuring a custom KiCad PCB design and STM32 firmware.

> **Current Branch (`3x3-prototype`)**: This branch implements a **3×3 (9-key) prototype** to validate the MCU, USB-C, power delivery, and key matrix design before scaling up to the full 60% keyboard layout.

## Repository Structure

```text
custom-60-keyboard/
├── 60-keyboard-pcb/        # KiCad schematic, PCB layout, local footprints, Gerbers, and BOM
└── 60-keyboard-firmware/   # STM32CubeMX + CMake firmware project (STM32F072)
```

## Hardware (`3x3-prototype`)

- **MCU**: STM32F072C8Tx (48-pin LQFP)
- **USB & Power**:
  - USB-C 2.0 receptacle (`J1`) with 5.1kΩ CC pull-downs (`R1`, `R2`)
  - 500mA polyfuse (`F1`)
  - USBLC6-2SC6 USB ESD protection (`U3`)
  - AP2112K-3.3 3.3V LDO regulator (`U4`)
- **Debug & Boot**:
  - 1×4 SWD header (`J2`: `SWDIO`, `SWCLK`, `+3.3V`, `GND`)
  - Reset push button (`SW0`) with 100nF debounce capacitor (`C8`)
  - 10kΩ pull-downs on `BOOT0` and `BOOT1` (`R4`, `R5`)
- **Key Matrix**: 3×3 matrix (`COL0`–`COL2`, `ROW0`–`ROW2`) with 9 Cherry MX switches (`SW1`–`SW9`) and 9 anti-ghosting diodes (`D1`–`D9`)
- **PCB**: 2-layer board (`F.Cu`, `B.Cu`), `60.05 mm × 80.05 mm`

## Firmware

- Configured with **STM32CubeMX** (`60-keyboard-firmware/60-keyboard-firmware.ioc`) targeting **STM32F072**
- Built with **CMake** and **Ninja** (`CMakeLists.txt` / `CMakePresets.json`) using the ARM GCC toolchain (`arm-none-eabi-gcc`)
