#ifndef CLOCK_H
#define CLOCK_H

#include "stm32l476xx.h"
#include <stdint.h>

 //   HSI16 -> PLL -> SYSCLK = 80 MHz.
void clock_init_80mhz(void);


#endif /* CLOCK_H */
