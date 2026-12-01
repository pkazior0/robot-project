#include "stm32l476xx.h"

int main(void)
{
    SystemCoreClockUpdate();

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

    while (1) {
        GPIOA->BSRR |= GPIO_BSRR_BS5;
        for (volatile uint32_t i = 0; i < 300000; i++)
;
        GPIOA->BSRR |= GPIO_BSRR_BR5;
        for (volatile uint32_t i = 0; i < 300000; i++)
            ;
    }
}