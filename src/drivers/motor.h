#ifndef MOTOR_H
#define MOTOR_H

#include "stm32l476xx.h"
#include <stdint.h>

// DC motors via L298N
//   Left:  ENA = PA0 (TIM2_CH1, PWM), IN1 = PB0, IN2 = PB1
//   Right: ENB = PA1 (TIM2_CH2, PWM), IN3 = PB4, IN4 = PB5

#define MOTOR_PWM_PSC    19U    // 80 MHz / (19 + 1) = 4 MHz
#define MOTOR_PWM_ARR    3999U  // 4 MHz / (3999 + 1) = 1 kHz
#define MOTOR_DUTY_MAX   900U   // 90.0 % in permille (6V max on motor)

typedef enum {
    MOTOR_LEFT = 0,
    MOTOR_RIGHT,
} motor_id_t;

void motor_init(void);
void motor_set_duty(motor_id_t id, uint16_t duty_permille);   // 0..1000

typedef enum {
    MOTOR_STOP = 0,
    MOTOR_FWD,
    MOTOR_REV,
} motor_dir_t;

void motor_set_dir(motor_id_t id, motor_dir_t dir);
void motor_set(motor_id_t id, motor_dir_t dir, uint16_t duty_permille);

#endif /* MOTOR_H */
