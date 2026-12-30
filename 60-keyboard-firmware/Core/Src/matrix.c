#include "matrix.h"
#include "stm32f0xx_hal.h"
#include <string.h>

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
} matrix_pin_t;

// COL2ROW topology: COL0=PB14, COL1=PB13, COL2=PB12
static const matrix_pin_t col_pins[MATRIX_COLS] = {
    { GPIOB, GPIO_PIN_14 },
    { GPIOB, GPIO_PIN_13 },
    { GPIOB, GPIO_PIN_12 },
};

// ROW0=PA5, ROW1=PA4, ROW2=PA3
static const matrix_pin_t row_pins[MATRIX_ROWS] = {
    { GPIOA, GPIO_PIN_5 },
    { GPIOA, GPIO_PIN_4 },
    { GPIOA, GPIO_PIN_3 },
};

static bool debounced_state[MATRIX_ROWS][MATRIX_COLS];
static uint8_t debounce_counter[MATRIX_ROWS][MATRIX_COLS];

static void matrix_settle_delay(void)
{
    // ~5-10 us settling delay at 48 MHz SYSCLK
    for (volatile uint32_t i = 0; i < 64U; i++) {
        __NOP();
    }
}

void matrix_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};

    // Configure column pins as push-pull outputs, idle LOW
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    for (uint8_t c = 0; c < MATRIX_COLS; c++) {
        gpio.Pin = col_pins[c].pin;
        HAL_GPIO_Init(col_pins[c].port, &gpio);
        HAL_GPIO_WritePin(col_pins[c].port, col_pins[c].pin, GPIO_PIN_RESET);
    }

    // Configure row pins as inputs with internal pull-down
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLDOWN;
    for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
        gpio.Pin = row_pins[r].pin;
        HAL_GPIO_Init(row_pins[r].port, &gpio);
    }

    memset(debounced_state, 0, sizeof(debounced_state));
    memset(debounce_counter, 0, sizeof(debounce_counter));
}

bool matrix_scan(void)
{
    bool changed = false;

    for (uint8_t c = 0; c < MATRIX_COLS; c++) {
        HAL_GPIO_WritePin(col_pins[c].port, col_pins[c].pin, GPIO_PIN_SET);
        matrix_settle_delay();

        for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
            bool raw = (HAL_GPIO_ReadPin(row_pins[r].port, row_pins[r].pin) == GPIO_PIN_SET);

            if (raw != debounced_state[r][c]) {
                debounce_counter[r][c]++;
                if (debounce_counter[r][c] >= MATRIX_DEBOUNCE_MS) {
                    debounced_state[r][c] = raw;
                    debounce_counter[r][c] = 0;
                    changed = true;
                }
            } else {
                debounce_counter[r][c] = 0;
            }
        }

        HAL_GPIO_WritePin(col_pins[c].port, col_pins[c].pin, GPIO_PIN_RESET);
    }

    return changed;
}

bool matrix_is_pressed(uint8_t row, uint8_t col)
{
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) {
        return false;
    }
    return debounced_state[row][col];
}
