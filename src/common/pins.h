#ifndef PINS_H
#define PINS_H

#include "gpio.h"

extern const gpio_cfg_t PIN_LED;
extern const gpio_cfg_t UART2_TX;
extern const gpio_cfg_t UART2_RX;

void gpio_init(void);

#endif /* PINS_H */