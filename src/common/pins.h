#ifndef PINS_H
#define PINS_H

#include "gpio.h"

extern const gpio_cfg_t PIN_LED;
extern const gpio_cfg_t UART2_TX;
extern const gpio_cfg_t UART2_RX;

extern const gpio_cfg_t MOT_L_PWM;
extern const gpio_cfg_t MOT_R_PWM;
extern const gpio_cfg_t MOT_L_IN1;
extern const gpio_cfg_t MOT_L_IN2;
extern const gpio_cfg_t MOT_R_IN3;
extern const gpio_cfg_t MOT_R_IN4;
extern const gpio_cfg_t ENC_L;
extern const gpio_cfg_t ENC_R;

extern const gpio_cfg_t USER_BUTTON;
extern const gpio_cfg_t BATTERY_CHECK;

extern const gpio_cfg_t US_TRIG;
extern const gpio_cfg_t US_ECHO;

extern const gpio_cfg_t I2C_SCL;
extern const gpio_cfg_t I2C_SDA;

extern const gpio_cfg_t LINK_TX;
extern const gpio_cfg_t LINK_RX;

void gpio_init(void);

#endif /* PINS_H */