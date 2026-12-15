#ifndef BATTERY_H
#define BATTERY_H

#include "stm32l476xx.h"
#include <stdint.h>

/*
    VBAT
    |
    [R1 = 20 kΩ]
    |
    +-----------------> PA4 = ADC12_IN9
    |
    [R2 = 10 kΩ]    
    |
    GND
*/

void battery_init(void);

// Battery voltage in mV
uint32_t battery_read_mv(void);

#endif /* BATTERY_H */