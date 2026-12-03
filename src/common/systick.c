#include "systick.h"

static volatile uint32_t s_ticks_ms;

void systick_init(void)
{
    /* SysTick_Config: LOAD = ticks - 1, source= HCLK, enables interrupt. */
    (void)SysTick_Config(SystemCoreClock / 1000U);
}

void SysTick_Handler(void)
{
    s_ticks_ms++;
}

uint32_t millis(void)
{
    /* Read 32-bit value is atomic, critical section not needed. */
    return s_ticks_ms;
}

void delay_ms(uint32_t ms)
{
    const uint32_t start = millis();
    while ((millis() - start) < ms) { }
}
