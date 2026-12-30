#ifndef KEYMAP_H_
#define KEYMAP_H_

#include <stdint.h>

void keymap_build_hid_report(uint8_t *modifier, uint8_t keycode[6]);

#endif /* KEYMAP_H_ */
