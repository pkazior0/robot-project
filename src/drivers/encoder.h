#ifndef ENCODER_H
#define ENCODER_H

#include "stm32l476xx.h"
#include <stdint.h>

typedef enum {
    ENC_LEFT = 0,
    ENC_RIGHT,
} enc_id_t;

void encoder_init(void);
uint32_t encoder_get_period(enc_id_t id); // time of 3 pulses, in 10 us ticks
uint32_t encoder_get_rpm(enc_id_t id);    // wheel speed, revolutions per minute

#endif /* ENCODER_H */