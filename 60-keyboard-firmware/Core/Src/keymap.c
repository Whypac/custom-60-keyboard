#include "keymap.h"
#include "matrix.h"
#include "tusb.h"
#include <string.h>

// 3x3 prototype keymap: Numpad 1-9
static const uint8_t keymap[MATRIX_ROWS][MATRIX_COLS] = {
    { HID_KEY_KEYPAD_1, HID_KEY_KEYPAD_2, HID_KEY_KEYPAD_3 },
    { HID_KEY_KEYPAD_4, HID_KEY_KEYPAD_5, HID_KEY_KEYPAD_6 },
    { HID_KEY_KEYPAD_7, HID_KEY_KEYPAD_8, HID_KEY_KEYPAD_9 },
};

void keymap_build_hid_report(uint8_t *modifier, uint8_t keycode[6])
{
    uint8_t mod = 0;
    uint8_t count = 0;

    memset(keycode, 0, 6);

    for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
        for (uint8_t c = 0; c < MATRIX_COLS; c++) {
            if (!matrix_is_pressed(r, c)) {
                continue;
            }

            uint8_t kc = keymap[r][c];
            if (kc == HID_KEY_NONE) {
                continue;
            }

            if (kc >= HID_KEY_CONTROL_LEFT && kc <= HID_KEY_GUI_RIGHT) {
                mod |= (uint8_t)(1U << (kc - HID_KEY_CONTROL_LEFT));
            } else if (count < 6U) {
                keycode[count++] = kc;
            }
        }
    }

    *modifier = mod;
}
