# Hardware Design — 3×3 Prototype

This document describes the hardware architecture, schematic connectivity, PCB layout, and firmware-facing hardware notes for the **3×3 prototype** revision (`3x3-prototype` branch) of the **custom-60-keyboard** project.

---

## 1. Overview

| Parameter | Specification |
| :--- | :--- |
| **Target Function** | USB 2.0 Full-Speed HID Mechanical Keyboard (3×3 / 9-key prototype) |
| **MCU** | `U1` — STMicroelectronics `STM32F072C8Tx` (ARM Cortex-M0, 48-pin LQFP) |
| **USB Connector** | `J1` — USB-C Receptacle (`GT-USB-7010ASV`, USB 2.0 16-pin) |
| **Power Regulation** | `U4` — `AP2112K-3.3` (3.3V LDO) with `F1` 500mA polyfuse |
| **ESD Protection** | `U3` — `USBLC6-2SC6` (USB D+/D- & VBUS) |
| **Key Matrix** | 3×3 (`COL0`–`COL2`, `ROW0`–`ROW2`), COL2ROW diode orientation |
| **PCB Dimensions** | `60.05 mm × 80.05 mm`, 2-layer (`F.Cu`, `B.Cu`) |
| **Component Placement** | 39 footprints total (10 on `F.Cu`: `SW1`–`SW9`, `J2`; 29 on `B.Cu`: MCU, USB-C, passives, diodes) |

```mermaid
flowchart LR
    USBC["J1 USB-C (5V VBUS, D+/D-, CC1/CC2)"] --> ESD["U3 USBLC6-2SC6 ESD"]
    USBC --> FUSE["F1 500mA Polyfuse"]
    FUSE --> LDO["U4 AP2112K-3.3 LDO (+3.3V)"]
    LDO --> MCU["U1 STM32F072C8Tx"]
    ESD --> MCU
    SWD["J2 1x4 SWD Header"] <--> MCU
    RST["SW0 Reset + C8"] --> MCU
    MCU <--> MATRIX["3x3 Key Matrix (SW1-SW9, D1-D9)"]
```

---

## 2. Power Delivery & Decoupling

1. **USB-C Input (`J1`)**:
   - `CC1` (`A5`) and `CC2` (`B5`) each have dedicated **5.1kΩ pull-down resistors** (`R1`, `R2`) to `GND`, advertising a standard USB-C UFP (sink) for both USB-A-to-C and USB-C-to-C cables.
   - `VBUS` (`A4`, `B4`, `A9`, `B9`) feeds `U3` pin 5 (`VBUS` ESD clamp) and `F1` (`500mA` 0805 polyfuse).
2. **3.3V Regulation (`U4`)**:
   - `F1` outputs `+5V` to `U4` (`AP2112K-3.3`) pins 1 (`VIN`) and 3 (`EN`), with input capacitor `C1` (`1µF`).
   - `U4` pin 5 (`VOUT`) generates `+3.3V`, filtered by `C9` (`1µF`) and `C2` (`10µF`).
3. **MCU Power & Decoupling (`U1`)**:
   - All power pins (`VBAT` pin 1, `VDDA` pin 9, `VDD` pins 24 & 48, `VDDIO2` pin 36) are tied to `+3.3V`.
   - All ground pins (`VSSA` pin 8, `VSS` pins 23, 35, 47) are tied to `GND`.
   - Local decoupling capacitors: `C3`, `C4`, `C5`, `C6` (`100nF` each) and `C7` (`1µF` near `VDDA`).

---

## 3. USB Interface & ESD Protection

- **ESD Protection (`U3`: `USBLC6-2SC6`)**:
  - `J1` `D-` (`A7`/`B7`) → `U3` pin 1 ↔ pin 6 (`/USB_D-`) → `U1` pin 32 (`PA11`).
  - `J1` `D+` (`A6`/`B6`) → `U3` pin 3 ↔ pin 4 (`/USB_D+`) → `U1` pin 33 (`PA12`).
- **PCB Routing**:
  - `/USB_D+`: `27.82 mm`, 0 vias.
  - `/USB_D-`: `29.73 mm`, 0 vias.
  - Differential pair length mismatch is ~1.9 mm, well within USB 2.0 Full-Speed (12 Mbps) requirements.

### Firmware Note: External 1.5kΩ Pull-Up (`R3`)

> **Important for this revision**: `R3` (`1.5kΩ`) is populated between `+3.3V` and `/USB_D+`. Because the `STM32F072` also has an internal 1.5kΩ D+ pull-up enabled by default in STM32 HAL (`HAL_PCD_Start()` → `USB_DevConnect()`), leaving both active results in a **750Ω** pull-up (out of USB 2.0 spec).
>
> **Required firmware workaround**: Disable the internal pull-up in firmware by clearing `USB_BCDR_DPPU` after USB initialization:
> ```c
> USB->BCDR &= ~USB_BCDR_DPPU;
> ```
> Because `R3` is permanently tied to `+3.3V`, software-triggered USB disconnect/re-enumeration is not available on this revision; unplug and replug USB if re-enumeration is needed after a reset.

---

## 4. Microcontroller, Clocking, Reset & Debug

- **Crystal-less USB Clocking**:
  - No external HSE crystal is populated (`PF0`/`PF1` are unconnected).
  - Firmware must configure the `STM32F072` internal **HSI48 (48 MHz)** oscillator with the **Clock Recovery System (CRS)** synchronized to USB SOF frames.
- **Reset (`SW0`, `C8`)**:
  - `U1` pin 7 (`NRST`) connects to `SW0` (momentary tactile switch to `GND`) and `C8` (`100nF` to `GND`). The MCU's internal ~40kΩ pull-up holds `NRST` high.
- **Boot Configuration (`R4`, `R5`)**:
  - `BOOT0` (`U1` pin 44) → `R4` (`10kΩ`) → `GND`.
  - `BOOT1` (`U1` pin 20 / `PB2`) → `R5` (`10kΩ`) → `GND`.
  - The MCU boots directly into main Flash memory. Initial flashing is performed via SWD (`J2`).
- **SWD Debug Header (`J2`, 1×4 2.54mm vertical pin header)**:
  - Pin 1: `+3.3V`
  - Pin 2: `SWDIO` (`PA13`, `U1` pin 34)
  - Pin 3: `SWCLK` (`PA14`, `U1` pin 37)
  - Pin 4: `GND`

### MCU Pinout Summary (`U1` — `STM32F072C8Tx`)

| Pin | MCU Name | Net | Function |
| :--- | :--- | :--- | :--- |
| 1 | `VBAT` | `+3.3V` | Backup power |
| 7 | `NRST` | `/RST` | Hardware reset (`SW0`, `C8`) |
| 8 / 9 | `VSSA` / `VDDA` | `GND` / `+3.3V` | Analog power |
| 13 | `PA3` | `ROW2` | Matrix Row 2 (Cathode side of `D7`–`D9`) |
| 14 | `PA4` | `ROW1` | Matrix Row 1 (Cathode side of `D4`–`D6`) |
| 15 | `PA5` | `ROW0` | Matrix Row 0 (Cathode side of `D1`–`D3`) |
| 20 | `PB2` | `/BOOT1` | 10kΩ pull-down (`R5`) |
| 23 / 24 | `VSS` / `VDD` | `GND` / `+3.3V` | Digital power |
| 25 | `PB12` | `COL2` | Matrix Column 2 (`SW3`, `SW6`, `SW9`) |
| 26 | `PB13` | `COL1` | Matrix Column 1 (`SW2`, `SW5`, `SW8`) |
| 27 | `PB14` | `COL0` | Matrix Column 0 (`SW1`, `SW4`, `SW7`) |
| 32 | `PA11` | `/USB_D-` | USB Data− |
| 33 | `PA12` | `/USB_D+` | USB Data+ |
| 34 | `PA13` | `/SWDIO` | SWD Data |
| 35 / 36 | `VSS` / `VDDIO2` | `GND` / `+3.3V` | I/O power |
| 37 | `PA14` | `/SWCLK` | SWD Clock |
| 44 | `BOOT0` | `/BOOT0` | 10kΩ pull-down (`R4`) |
| 47 / 48 | `VSS` / `VDD` | `GND` / `+3.3V` | Digital power |

---

## 5. Key Matrix (3×3)

- **Topology**: **COL2ROW** — `COLx` → Switch (`SWx` pin 1→2) → Diode Anode (`Dx` pin 2) → Diode Cathode (`Dx` pin 1) → `ROWy`.
- **Switches**: `SW1`–`SW9` (`SW_Cherry_MX_PCB_1.00u` on `F.Cu`, 19.05 mm pitch).
- **Diodes**: `D1`–`D9` (SOD-123 on `B.Cu`; populate with standard switching diodes such as `1N4148W`).

| | `COL0` (`PB14`) | `COL1` (`PB13`) | `COL2` (`PB12`) |
| :--- | :---: | :---: | :---: |
| **`ROW0` (`PA5`)** | `SW1` / `D1` | `SW2` / `D2` | `SW3` / `D3` |
| **`ROW1` (`PA4`)** | `SW4` / `D4` | `SW5` / `D5` | `SW6` / `D6` |
| **`ROW2` (`PA3`)** | `SW7` / `D7` | `SW8` / `D8` | `SW9` / `D9` |

---

## 6. PCB Verification & Revision Notes

### Current Verification Status
- **Connectivity & Schematic Parity**: 0 unrouted nets, 0 schematic-parity mismatches.
- **DRC**: 4 `hole_clearance` errors (`0.1944 mm` actual vs. `0.2500 mm` rule) between `J1` outer `GND` pads (`A1/B12`, `A12/B1`) and `J1`'s own NPTH alignment holes. This is intrinsic to the `GT-USB-7010ASV` footprint and manufacturable by standard fabs.
- **ERC**: 26 `Pin not connected` errors on unused `U1` GPIO pins (cosmetic; missing KiCad No-Connect flags).

### Planned Improvements for Next Revision (60% Layout)
1. **Remove `R3`** (1.5kΩ external pull-up on `/USB_D+`) and rely solely on the `STM32F072` internal pull-up.
2. **Add a `BOOT0` button or jumper** to allow entering the STM32 USB DFU bootloader without an SWD programmer.
3. **Add KiCad No-Connect (`X`) flags** to unused MCU pins for a clean ERC.
4. **Specify explicit part numbers** in schematic values (e.g., `1N4148W` for `D1`–`D9`).
