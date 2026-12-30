# AGENTS.md

## Project Overview

**custom-60-keyboard** is a custom 60% mechanical keyboard project with its own KiCad PCB design and STM32 firmware.

> **Current Branch (`3x3-prototype`)**: This branch implements a **3×3 (9-key) prototype** used to validate the MCU, USB-C, power, and key matrix design before scaling up to the full 60% layout.

---

## Repository Structure

- `60-keyboard-pcb/` — KiCad hardware design files
  - `60-keyboard-pcb.kicad_pro` — KiCad project file
  - `60-keyboard-pcb.kicad_sch` — Schematic
  - `60-keyboard-pcb.kicad_pcb` — PCB layout
  - `footprints/` — Local footprint libraries (`Switch_Keyboard_Cherry_MX.pretty`, `Mounting_Keyboard_Stabilizer.pretty`)
  - `gerber/` — Generated Gerber and drill files
  - `bom.csv` — Bill of materials
- `60-keyboard-firmware/` — STM32 firmware project
  - `60-keyboard-firmware.ioc` — STM32CubeMX configuration (STM32F072)
  - `CMakeLists.txt` & `CMakePresets.json` — CMake build configuration
  - `Core/Inc/`, `Core/Src/` — Application source and headers
  - `Drivers/` — CMSIS and STM32F0xx HAL drivers
- `docs/` — Project documentation
  - `hardware-design.md` — Detailed hardware design, pinout, power/USB architecture, and revision notes for the 3×3 prototype
  - `firmware-design.md` — Firmware architecture, clocking/USB (TinyUSB) configuration, 3×3 matrix scanning, and keymap design

---

## Current Hardware Summary (`3x3-prototype`)

- **MCU**: `U1` — `STM32F072C8Tx` (48-pin)
- **Power & Protection**:
  - `J1` — USB-C receptacle (`USB_C_Receptacle_USB2.0_16P`) with 5.1kΩ CC pull-downs (`R1`, `R2`)
  - `F1` — 500mA polyfuse
  - `U3` — `USBLC6-2SC6` USB ESD protection
  - `U4` — `AP2112K-3.3` 3.3V LDO regulator
- **Debug & Boot**:
  - `J2` — 1×4 SWD header (`SWDIO`, `SWCLK`, `+3.3V`, `GND`)
  - `SW0` — Reset push button (`RST` with `C8` 100nF)
  - `R4`, `R5` — 10kΩ pull-downs on `BOOT0` and `BOOT1`
- **Key Matrix (3×3)**:
  - 9 switches (`SW1`–`SW9`) and 9 diodes (`D1`–`D9`)
  - Nets: `COL0`–`COL2`, `ROW0`–`ROW2`
- **PCB**:
  - 2-layer board (`F.Cu`, `B.Cu`), `60.05 mm × 80.05 mm`
  - 39 footprints (10 on `F.Cu`, 29 on `B.Cu`)

---

## Reading the Schematic and PCB (KiCad MCP Server)

When inspecting, analyzing, or modifying the schematic or PCB, **use the `kicad` MCP server** rather than manually parsing raw `.kicad_sch` or `.kicad_pcb` S-expression files.

### Recommended Workflow

1. **Open the project first** (required for PCB operations):
   - `open_project` with `filename: "<repo>/60-keyboard-pcb/60-keyboard-pcb.kicad_pro"`
2. **Inspect the schematic** (pass `schematicPath: "<repo>/60-keyboard-pcb/60-keyboard-pcb.kicad_sch"`):
   - `list_schematic_components` — list symbols, values, positions, and pin counts
   - `list_schematic_nets` — inspect net names and pin-level connectivity
   - `get_schematic_component` / `get_schematic_pin_locations` — inspect individual components
   - `run_erc` — run Electrical Rules Check
3. **Inspect the PCB**:
   - `get_board_info` — board dimensions, layers, and general metadata
   - `get_component_list` — list all footprints, layers, and positions (optionally with pads)
   - `get_nets_list` — list PCB nets and routing statistics
   - `get_ratsnest` — check unrouted connections
   - `run_drc` — run Design Rules Check
