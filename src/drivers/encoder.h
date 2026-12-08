#ifndef ENCODER_H
#define ENCODER_H

#include "stm32l476xx.h"
#include <stdint.h>

void encoder_init(void);
uint32_t encoder_get_period(void);   // time between two pulses, in 10 us ticks
uint32_t encoder_get_rpm(void);      // wheel speed, revolutions per minute

#endif /* ENCODER_H */