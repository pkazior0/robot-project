#include "gpio.h"

static void gpio_clock_enable(const GPIO_TypeDef *port)
{
    if (port == GPIOA) {
        RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    } else if (port == GPIOB) {
        RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;
    } else if (port == GPIOC) {
        RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN;
    }

    (void)RCC->AHB2ENR;
}

void single_gpio_config(const gpio_cfg_t *cfg) // *cfg is pointer to gpio_cfg_t structure, which
                                               // contains configuration for a specific GPIO pin
{
    // pin and port
    GPIO_TypeDef *port = cfg->port;
    uint32_t pin = cfg->pin;

    // clock for GPIO port
    gpio_clock_enable(port);

    // first reset all pin bits, then set the bits according to the configuration
    // alternate function has [0] and [1] index
    if (cfg->mode == GPIO_MODE_AF) {
        uint32_t idx = pin / 8U;
        uint32_t shift = (pin % 8U) * 4U;
        port->AFR[idx] &= ~(0xFU << shift);
        port->AFR[idx] |= ((uint32_t)cfg->af << shift);
    }

    port->OTYPER &= ~(1U << pin);
    port->OTYPER |= ((uint32_t)cfg->otype << pin);

    port->OSPEEDR &= ~(3U << (pin * 2U));
    port->OSPEEDR |= ((uint32_t)cfg->speed << (pin * 2U));

    port->PUPDR &= ~(3U << (pin * 2U));
    port->PUPDR |= ((uint32_t)cfg->pull << (pin * 2U));

    port->MODER &= ~(3U << (pin * 2U));
    port->MODER |= ((uint32_t)cfg->mode << (pin * 2U));
}