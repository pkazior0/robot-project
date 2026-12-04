#ifndef GPIO_H
#define GPIO_H

#include "stm32l476xx.h"
#include <stdint.h>

// MODER / OSPEEDR / PUPDR / OTYPER
typedef enum {
    GPIO_MODE_INPUT  = 0U,
    GPIO_MODE_OUTPUT = 1U,
    GPIO_MODE_AF     = 2U,
    GPIO_MODE_ANALOG = 3U,
} gpio_mode_t;

// ONLY FOR OUTPUT MODE
typedef enum {
    GPIO_OTYPE_PUSH_PULL  = 0U,
    GPIO_OTYPE_OPEN_DRAIN = 1U,
} gpio_otype_t;

// ONLY FOR OUTPUT MODE
typedef enum {
    GPIO_SPEED_LOW       = 0U,
    GPIO_SPEED_MEDIUM    = 1U,
    GPIO_SPEED_HIGH      = 2U,
    GPIO_SPEED_VERY_HIGH = 3U,
} gpio_speed_t;

typedef enum {
    GPIO_PULL_NONE = 0U,
    GPIO_PULL_UP   = 1U,
    GPIO_PULL_DOWN = 2U,
} gpio_pull_t;

typedef struct {
    GPIO_TypeDef *port;
    uint8_t pin;  
    gpio_mode_t mode;
    gpio_otype_t otype;
    gpio_speed_t speed;
    gpio_pull_t pull;
    uint8_t af;
} gpio_cfg_t;

void single_gpio_config(const gpio_cfg_t *cfg);

#endif