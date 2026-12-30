# Firmware Design — 3×3 Prototype

This document describes the firmware architecture, peripheral configuration, key matrix scanning, and USB HID implementation for the **3×3 prototype** revision (`3x3-prototype` branch) of the **custom-60-keyboard** project.

Hardware details and pin assignments are defined in [hardware-design.md](hardware-design.md).

---

## 1. Overview

| Parameter | Specification |
| :--- | :--- |
| **Target MCU** | `STM32F072C8Tx` (ARM Cortex-M0, 48 MHz, 64 KB Flash, 16 KB SRAM) |
| **HAL / Project Base** | STM32CubeMX HAL + CMake (`60-keyboard-firmware/`) |
| **USB Stack** | TinyUSB `0.17.0` (git submodule at `60-keyboard-firmware/Middlewares/Third_Party/tinyusb`) |
| **USB Class** | USB 2.0 Full-Speed HID Boot Keyboard (6KRO, 1000 Hz polling) |
| **Key Matrix** | 3×3 (`COL0`–`COL2`, `ROW0`–`ROW2`), `COL2ROW` diode topology |
| **Prototype Keymap** | Numpad `1`–`9` (`HID_KEY_KEYPAD_1` – `HID_KEY_KEYPAD_9`) |

---

## 2. System Architecture

The firmware uses a simple, deterministic super-loop architecture with interrupt-driven USB packet handling and a 1 ms `SysTick` timebase.

```mermaid
flowchart TD
    subgraph Interrupts
        USB_IRQ["USB_IRQHandler()"] --> TUD_INT["tud_int_handler(0)"]
        SYSTICK["SysTick_Handler()"] --> TICK["HAL_IncTick() (1 ms)"]
    end

    subgraph MainLoop["Main Super-Loop"]
        TUD_TASK["tud_task()"] --> SCAN_CHK{"1 ms elapsed?"}
        SCAN_CHK -- Yes --> MATRIX["matrix_scan() + debounce"]
        MATRIX --> CHANGED{"Key state changed?"}
        CHANGED -- Yes --> REPORT["Build 6KRO HID report"]
        REPORT --> SEND["tud_hid_keyboard_report()"]
        SCAN_CHK -- No --> TUD_TASK
        CHANGED -- No --> TUD_TASK
        SEND --> TUD_TASK
    end
```

### Design Principles
- **CubeMX-safe separation**: All application logic (`matrix`, `keymap`, `usb_descriptors`, `tusb_config`) lives in dedicated files outside CubeMX-managed sections, with minimal hooks in `main.c` and `stm32f0xx_it.c`.
- **Scalable to 60%**: Matrix dimensions, pin tables, and keymap arrays are parameterized so scaling from 3×3 to the full 60% layout only requires updating pin/size definitions and the keymap.

---

## 3. Clocking & USB Peripheral Configuration

### 3.1 Crystal-less 48 MHz Clocking (HSI48 + CRS)
Because no external HSE crystal is populated on the PCB (`PF0`/`PF1` are unconnected), the MCU uses its internal **HSI48** oscillator synchronized to USB Start-of-Frame (SOF) packets via the **Clock Recovery System (CRS)**:

- **Oscillator**: `RCC_OSCILLATORTYPE_HSI48` enabled (`HSI48State = RCC_HSI48_ON`).
- **System Clock (`SYSCLK`)**: `HSI48` (48 MHz), `AHB = 48 MHz`, `APB1 = 48 MHz`.
- **Flash Latency**: `FLASH_LATENCY_1` (required for `SYSCLK > 24 MHz` on STM32F0).
- **USB Clock**: `RCC_USBCLKSOURCE_HSI48`.
- **CRS**:
  - Enable CRS clock (`__HAL_RCC_CRS_CLK_ENABLE()`).
  - Sync source: `RCC_CRS_SYNC_SOURCE_USB` (USB SOF, 1 kHz).
  - Auto-trim enabled so HSI48 stays within USB 2.0 Full-Speed tolerance (±0.25%).

### 3.2 USB Peripheral & External Pull-Up (`R3`) Workaround
- Enable USB peripheral clock (`__HAL_RCC_USB_CLK_ENABLE()`) and NVIC interrupt (`USB_IRQn`).
- Route `USB_IRQHandler()` in `stm32f0xx_it.c` to `tud_int_handler(0)`.
- **Required Hardware Workaround (`R3`)**:
  - On the 3×3 prototype PCB, an external 1.5 kΩ pull-up resistor (`R3`) is permanently connected between `+3.3V` and `USB_D+`.
  - TinyUSB's `stm32_fsdev` driver enables the MCU's internal 1.5 kΩ pull-up (`USB_BCDR_DPPU`) during `tusb_init()` / `dcd_connect()`, which would put both resistors in parallel (750 Ω, out of USB spec).
  - Firmware **must clear `USB_BCDR_DPPU`** immediately after `tusb_init()`:
    ```c
    tusb_init();
    USB->BCDR &= ~USB_BCDR_DPPU;
    ```
  - Because `R3` is permanently tied to `+3.3V`, software USB disconnect/re-enumeration is not supported on this revision; unplug and replug USB if re-enumeration is needed after a reset.

---

## 4. Key Matrix Scanning & Debouncing

### 4.1 GPIO Pin Configuration
The 3×3 matrix uses a **COL2ROW** diode orientation (`COLx` → Switch → Diode Anode → Diode Cathode → `ROWy`):

| Signal | MCU Pin | GPIO Mode | Pull | Idle State |
| :--- | :--- | :--- | :--- | :--- |
| `COL0` | `PB14` | Output Push-Pull (Low Speed) | No Pull | `LOW` |
| `COL1` | `PB13` | Output Push-Pull (Low Speed) | No Pull | `LOW` |
| `COL2` | `PB12` | Output Push-Pull (Low Speed) | No Pull | `LOW` |
| `ROW0` | `PA5` | Input | Pull-Down | `LOW` (unpressed) |
| `ROW1` | `PA4` | Input | Pull-Down | `LOW` (unpressed) |
| `ROW2` | `PA3` | Input | Pull-Down | `LOW` (unpressed) |

### 4.2 Scan Algorithm
Executed every **1 ms** (1 kHz scan rate):
1. For each column `c` in `0..2`:
   - Drive `COL[c]` **HIGH**.
   - Wait a brief settling delay (~5–10 µs) for line capacitance to charge.
   - Read `ROW0`, `ROW1`, `ROW2` (`HIGH` = pressed, `LOW` = released).
   - Drive `COL[c]` **LOW**.
2. Pass the raw 3×3 state into the debouncer.

### 4.3 Debouncing
- **Algorithm**: Per-key symmetric defer debounce (5 ms window).
- Each key maintains a debounced state and a stability counter (`0..5` ms).
- When a key's raw reading differs from its debounced state, its counter increments each 1 ms scan; once it remains stable for 5 consecutive scans (5 ms), the debounced state updates and marks the matrix as dirty.
- If the raw reading bounces back before 5 ms, the counter resets to `0`.

---

## 5. Keymap (3×3 Prototype)

For prototyping, `SW1`–`SW9` map to standard USB HID **Numpad `1`–`9`** keycodes:

| | `COL0` (`PB14`) | `COL1` (`PB13`) | `COL2` (`PB12`) |
| :--- | :---: | :---: | :---: |
| **`ROW0` (`PA5`)** | `SW1` → `HID_KEY_KEYPAD_1` | `SW2` → `HID_KEY_KEYPAD_2` | `SW3` → `HID_KEY_KEYPAD_3` |
| **`ROW1` (`PA4`)** | `SW4` → `HID_KEY_KEYPAD_4` | `SW5` → `HID_KEY_KEYPAD_5` | `SW6` → `HID_KEY_KEYPAD_6` |
| **`ROW2` (`PA3`)** | `SW7` → `HID_KEY_KEYPAD_7` | `SW8` → `HID_KEY_KEYPAD_8` | `SW9` → `HID_KEY_KEYPAD_9` |

*(Note: Host OSes interpret `HID_KEY_KEYPAD_1`–`9` as digits `1`–`9` when NumLock is active, or navigation keys when NumLock is off. If needed, this can be trivially switched to top-row `HID_KEY_1`–`9` in `keymap.c`.)*

---

## 6. USB HID Implementation (TinyUSB 0.17.0)

### 6.1 CMake Integration
TinyUSB is added as a git submodule at `60-keyboard-firmware/Middlewares/Third_Party/tinyusb` (tag `0.17.0`). Only the minimal subset of source files required for STM32F072 HID Device is compiled in `60-keyboard-firmware/CMakeLists.txt`:

- `Middlewares/Third_Party/tinyusb/src/tusb.c`
- `Middlewares/Third_Party/tinyusb/src/common/tusb_fifo.c`
- `Middlewares/Third_Party/tinyusb/src/device/usbd.c`
- `Middlewares/Third_Party/tinyusb/src/device/usbd_control.c`
- `Middlewares/Third_Party/tinyusb/src/class/hid/hid_device.c`
- `Middlewares/Third_Party/tinyusb/src/portable/st/stm32_fsdev/dcd_stm32_fsdev.c`

Include paths:
- `Middlewares/Third_Party/tinyusb/src`
- `Core/Inc` (for `tusb_config.h`)

### 6.2 TinyUSB Configuration (`Core/Inc/tusb_config.h`)
Key compile-time settings:
- `CFG_TUSB_MCU`: `OPT_MCU_STM32F0`
- `CFG_TUSB_OS`: `OPT_OS_NONE`
- `CFG_TUSB_RHPORT0_MODE`: `OPT_MODE_DEVICE`
- `CFG_TUD_ENDPOINT0_SIZE`: `64`
- `CFG_TUD_HID`: `1` (all other device classes `0`)
- `CFG_TUD_HID_EP_BUFSIZE`: `16`

### 6.3 USB Descriptors (`Core/Src/usb_descriptors.c`)
- **Device Descriptor**: USB 2.0, development VID/PID (e.g., `0xCafe` / `0x4001`), max packet size 64.
- **Configuration Descriptor**: 1 HID interface, Boot Keyboard protocol (`HID_ITF_PROTOCOL_KEYBOARD`), 100 mA bus-powered, `bInterval = 1` (1 ms / 1000 Hz polling).
- **HID Report Descriptor**: Standard TinyUSB `TUD_HID_REPORT_DESC_KEYBOARD()` (8-byte boot keyboard report: 1-byte modifier mask, 1-byte reserved, 6-byte keycode array).
- **String Descriptors**: Manufacturer, Product (`"Custom 60 Keyboard 3x3 Prototype"`), Serial (derived from STM32 unique ID or static string).

### 6.4 HID Report Transmission & Callbacks
- When the debounced matrix state changes and `tud_hid_ready()` is true:
  - Populate `uint8_t keycode[6]` with up to 6 currently pressed keys from the keymap.
  - Send via `tud_hid_keyboard_report(0, modifier, keycode)`.
- `tud_hid_get_report_cb()`: Return `0` (not used for basic boot keyboard).
- `tud_hid_set_report_cb()`: Accept host LED output reports (NumLock/CapsLock/ScrollLock); no physical LEDs on the 3×3 prototype, so simply ignore.

---

## 7. Proposed Firmware File Structure

```text
60-keyboard-firmware/
├── CMakeLists.txt                       # Wires TinyUSB + user app sources
├── Middlewares/
│   └── Third_Party/
│       └── tinyusb/                     # Git submodule (v0.17.0)
└── Core/
    ├── Inc/
    │   ├── main.h                       # CubeMX-generated
    │   ├── tusb_config.h                # TinyUSB configuration
    │   ├── matrix.h                     # 3x3 matrix scan & debounce API
    │   └── keymap.h                     # Keymap definitions (Numpad 1-9)
    └── Src/
        ├── main.c                       # Clock (HSI48+CRS), GPIO, USB init, super-loop
        ├── stm32f0xx_it.c               # USB_IRQHandler -> tud_int_handler(0)
        ├── usb_descriptors.c            # USB device/config/HID/string descriptors
        ├── matrix.c                     # Matrix scanning & 5 ms debouncer
        └── keymap.c                     # Keymap lookup & HID report builder
```

---

## 8. Verification & Testing Plan

1. **Build Verification**:
   - Configure and compile with CMake (`Debug` preset) using `arm-none-eabi-gcc` with zero warnings/errors.
2. **Flashing**:
   - Flash `60-keyboard-firmware.elf` via SWD (`J2` header) using ST-Link / OpenOCD / STM32CubeProgrammer.
3. **USB Enumeration**:
   - Connect USB-C cable to host PC; verify device enumerates cleanly as a USB HID Keyboard without reset loops (confirming HSI48 + CRS and the `R3` `DPPU` workaround).
4. **Key Matrix & Rollover Test**:
   - Press each switch `SW1`–`SW9` individually and verify Numpad `1`–`9` output.
   - Hold multiple keys simultaneously (up to 6 keys) to verify 6KRO and diode anti-ghosting.
   - Rapidly tap keys to confirm clean 5 ms debouncing with no double-triggers.
