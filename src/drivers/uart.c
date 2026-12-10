#include "uart.h"

// picocom -b 115200 /dev/ttyACM0

void uart_init(void)
{
    // clock enable
    RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;
    while ((RCC->APB1ENR1 & RCC_APB1ENR1_USART2EN) == 0U) { }

    // clock selection
    RCC->CCIPR &= ~RCC_CCIPR_USART2SEL;

    // disable USART2 control register
    USART2->CR1 = 0U;

    // uart configuration
    USART2->BRR = ((SystemCoreClock + 115200U / 2U) / 115200U);
    USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

// cppcheck-suppress staticFunction
void uart_putc(char c)
{
    // wait until TX buffer is empty
    while ((USART2->ISR & USART_ISR_TXE) == 0U) { }
    USART2->TDR = (uint8_t)c;
}

void uart_puts(const char *s)
{
    // send chars until '\0'
    while (*s != '\0') {
        uart_putc(*s);
        s++;
    }
}

void uart_put_u32(uint32_t value)
{
    char buf[10];
    uint32_t n = 0U;

    // digits come out from the last one: 123 -> '3', '2', '1'
    do {
        buf[n] = (char)('0' + (value % 10U)); // 0 is ASCII 48, 1 is 49 etc.
        n++;
        value /= 10U;
    } while (value != 0U);

    // send in reverse order: '1', '2', '3'
    while (n > 0U) {
        n--;
        uart_putc(buf[n]);
    }
}
