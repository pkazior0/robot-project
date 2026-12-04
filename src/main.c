#include "main.h"

int main(void)
{
    clock_init_80mhz();
    systick_init();

    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    // Mode register - MODER
    GPIOA->MODER |= GPIO_MODER_MODE5_0;
    GPIOA->MODER &= ~GPIO_MODER_MODE5_1;
    // Output type register - OTYPER
    GPIOA->OTYPER &= ~GPIO_OTYPER_OT5;
    // Output speed register - OSPEEDR
    GPIOA->OSPEEDR &= ~(GPIO_OSPEEDER_OSPEEDR5);
    // Pull up pull down register - PUPDR
    GPIOA->PUPDR &= ~(GPIO_PUPDR_PUPD5);

    uint32_t last = millis();
    while (1) {
        const uint32_t now = millis();

        if ((now - last) >= 500U) {
            last = now;
            GPIOA->ODR ^= GPIO_ODR_OD5;
        }
    }
}