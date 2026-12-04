#include "pins.h"

// here is the place to define all pin bits
const gpio_cfg_t PIN_LED = { .port = GPIOA,
                             .pin = 5U,
                             .mode = GPIO_MODE_OUTPUT,
                             .otype = GPIO_OTYPE_PUSH_PULL,
                             .speed = GPIO_SPEED_LOW,
                             .pull = GPIO_PULL_NONE,
                             .af = 0U };

const gpio_cfg_t UART2_TX = { .port = GPIOA,
                              .pin = 2U,
                              .mode = GPIO_MODE_AF,
                              .otype = GPIO_OTYPE_PUSH_PULL,
                              .speed = GPIO_SPEED_LOW,
                              .pull = GPIO_PULL_NONE,
                              .af = 7U };

const gpio_cfg_t UART2_RX = { .port = GPIOA,
                              .pin = 3U,
                              .mode = GPIO_MODE_AF,
                              .otype = GPIO_OTYPE_PUSH_PULL,
                              .speed = GPIO_SPEED_LOW,
                              .pull = GPIO_PULL_NONE,
                              .af = 7U };

// list of pins to initialize
static const gpio_cfg_t *const s_all_pins[] = {
    &PIN_LED,
    &UART2_TX,
    &UART2_RX,
};

void gpio_init(void)
{
    const uint32_t count = sizeof(s_all_pins)
        / sizeof(s_all_pins[0]); // divade whole table size by size of one element

    for (uint32_t i = 0U; i < count; i++) {
        single_gpio_config(s_all_pins[i]);
    }
}