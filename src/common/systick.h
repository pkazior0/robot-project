#ifndef SYSTICK_H
#define SYSTICK_H

#include "stm32l476xx.h"
#include <stdint.h>

/* SysTick 1 ms. using SystemCoreClock */
void systick_init(void);

/* Number of milliseconds since systick_init(). Overflow after approximately 49 days. */
uint32_t millis(void);

/* Active waiting. Works correctly even during counter overflow. */
void delay_ms(uint32_t ms);

#endif /* SYSTICK_H */
