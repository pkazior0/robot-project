#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include "stm32l476xx.h"
#include <stdint.h>

// HC-SR04 distance sensor
// TRIG: PB10, plain output, 10 us pulse starts a measurement
// ECHO: PA8 is FT_I so its 5V tollerant

#define ULTRA_NO_DATA 0U // returned when no new measurement

void ultrasonic_init(void);
void ultrasonic_update(uint32_t now);
uint32_t ultrasonic_get_cm(void);

#endif /* ULTRASONIC_H */