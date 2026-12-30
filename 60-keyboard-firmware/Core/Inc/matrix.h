#ifndef MATRIX_H_
#define MATRIX_H_

#include <stdbool.h>
#include <stdint.h>

#define MATRIX_ROWS 3U
#define MATRIX_COLS 3U

#define MATRIX_DEBOUNCE_MS 5U

void matrix_init(void);
bool matrix_scan(void);
bool matrix_is_pressed(uint8_t row, uint8_t col);

#endif /* MATRIX_H_ */
