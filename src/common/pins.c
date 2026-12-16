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

// PWM to L298N ENA/ENB. AF1 = TIM2_CH1/CH2
// Pull-down: EN stays low (motors off) until TIM2 starts driving the pin
const gpio_cfg_t MOT_L_PWM = { .port = GPIOA,
                               .pin = 0U,
                               .mode = GPIO_MODE_AF,
                               .otype = GPIO_OTYPE_PUSH_PULL,
                               .speed = GPIO_SPEED_LOW,
                               .pull = GPIO_PULL_DOWN,
                               .af = 1U };

const gpio_cfg_t MOT_R_PWM = { .port = GPIOA,
                               .pin = 1U,
                               .mode = GPIO_MODE_AF,
                               .otype = GPIO_OTYPE_PUSH_PULL,
                               .speed = GPIO_SPEED_LOW,
                               .pull = GPIO_PULL_DOWN,
                               .af = 1U };

// Direction pins IN1..IN4
const gpio_cfg_t MOT_L_IN1 = { .port = GPIOB,
                               .pin = 0U,
                               .mode = GPIO_MODE_OUTPUT,
                               .otype = GPIO_OTYPE_PUSH_PULL,
                               .speed = GPIO_SPEED_LOW,
                               .pull = GPIO_PULL_NONE,
                               .af = 0U };

const gpio_cfg_t MOT_L_IN2 = { .port = GPIOB,
                               .pin = 1U,
                               .mode = GPIO_MODE_OUTPUT,
                               .otype = GPIO_OTYPE_PUSH_PULL,
                               .speed = GPIO_SPEED_LOW,
                               .pull = GPIO_PULL_NONE,
                               .af = 0U };

const gpio_cfg_t MOT_R_IN3 = { .port = GPIOB,
                               .pin = 4U,
                               .mode = GPIO_MODE_OUTPUT,
                               .otype = GPIO_OTYPE_PUSH_PULL,
                               .speed = GPIO_SPEED_LOW,
                               .pull = GPIO_PULL_NONE,
                               .af = 0U };

const gpio_cfg_t MOT_R_IN4 = { .port = GPIOB,
                               .pin = 5U,
                               .mode = GPIO_MODE_OUTPUT,
                               .otype = GPIO_OTYPE_PUSH_PULL,
                               .speed = GPIO_SPEED_LOW,
                               .pull = GPIO_PULL_NONE,
                               .af = 0U };
// Encoders: AF2 = TIM3_CH3 / TIM3_CH4
const gpio_cfg_t ENC_L = { .port = GPIOC,
                           .pin = 8U,
                           .mode = GPIO_MODE_AF,
                           .otype = GPIO_OTYPE_PUSH_PULL,
                           .speed = GPIO_SPEED_LOW,
                           .pull = GPIO_PULL_UP,
                           .af = 2U };

const gpio_cfg_t ENC_R = { .port = GPIOC,
                           .pin = 9U,
                           .mode = GPIO_MODE_AF,
                           .otype = GPIO_OTYPE_PUSH_PULL,
                           .speed = GPIO_SPEED_LOW,
                           .pull = GPIO_PULL_UP,
                           .af = 2U };

// USER BUTTON
const gpio_cfg_t USER_BUTTON = { .port = GPIOC,
                                 .pin = 13U,
                                 .mode = GPIO_MODE_INPUT,
                                 .otype = GPIO_OTYPE_PUSH_PULL,
                                 .speed = GPIO_SPEED_LOW,
                                 .pull = GPIO_PULL_NONE,
                                 .af = 0U };

// BATTERY CHECK
const gpio_cfg_t BATTERY_CHECK = { .port = GPIOA,
                                   .pin = 4U,
                                   .mode = GPIO_MODE_ANALOG,
                                   .otype = GPIO_OTYPE_PUSH_PULL,
                                   .speed = GPIO_SPEED_LOW,
                                   .pull = GPIO_PULL_NONE,
                                   .af = 0U };

// ULTRASONIC
const gpio_cfg_t US_TRIG = { .port = GPIOB,
                             .pin = 10U,
                             .mode = GPIO_MODE_OUTPUT,
                             .otype = GPIO_OTYPE_PUSH_PULL,
                             .speed = GPIO_SPEED_LOW,
                             .pull = GPIO_PULL_NONE,
                             .af = 0U };
const gpio_cfg_t US_ECHO = { .port = GPIOA,
                             .pin = 8U,
                             .mode = GPIO_MODE_AF,
                             .otype = GPIO_OTYPE_PUSH_PULL,
                             .speed = GPIO_SPEED_LOW,
                             .pull = GPIO_PULL_NONE,
                             .af = 1U };

// I2C
const gpio_cfg_t I2C_SCL = { .port = GPIOB,
                             .pin = 8U,
                             .mode = GPIO_MODE_AF,
                             .otype = GPIO_OTYPE_OPEN_DRAIN,
                             .speed = GPIO_SPEED_LOW,
                             .pull = GPIO_PULL_NONE,
                             .af = 4U };
const gpio_cfg_t I2C_SDA = { .port = GPIOB,
                             .pin = 9U,
                             .mode = GPIO_MODE_AF,
                             .otype = GPIO_OTYPE_OPEN_DRAIN,
                             .speed = GPIO_SPEED_LOW,
                             .pull = GPIO_PULL_NONE,
                             .af = 4U };

// LINK to ESP32: USART1
const gpio_cfg_t LINK_TX = { .port = GPIOA,
                             .pin = 9U,
                             .mode = GPIO_MODE_AF,
                             .otype = GPIO_OTYPE_PUSH_PULL,
                             .speed = GPIO_SPEED_LOW,
                             .pull = GPIO_PULL_NONE,
                             .af = 7U };

const gpio_cfg_t LINK_RX = { .port = GPIOA,
                             .pin = 10U,
                             .mode = GPIO_MODE_AF,
                             .otype = GPIO_OTYPE_PUSH_PULL,
                             .speed = GPIO_SPEED_LOW,
                             .pull = GPIO_PULL_UP, // important when ESP disconnected
                             .af = 7U };

// list of pins to initialize
static const gpio_cfg_t *const s_all_pins[] = {
    &PIN_LED,   &UART2_TX,  &UART2_RX, &MOT_L_PWM, &MOT_R_PWM,   &MOT_L_IN1,     &MOT_L_IN2,
    &MOT_R_IN3, &MOT_R_IN4, &ENC_L,    &ENC_R,     &USER_BUTTON, &BATTERY_CHECK, &US_TRIG,
    &US_ECHO,   &I2C_SCL,   &I2C_SDA,  &LINK_TX,   &LINK_RX
};

void gpio_init(void)
{
    const uint32_t count = sizeof(s_all_pins)
        / sizeof(s_all_pins[0]); // divade whole table size by size of one element

    for (uint32_t i = 0U; i < count; i++) {
        single_gpio_config(s_all_pins[i]);
    }
}