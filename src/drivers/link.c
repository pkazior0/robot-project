#include "link.h"

// USART1 = link to ESP32, 115200 8N1
// PA9 = TX -> ESP32 RX, PA10 = RX <- ESP32 TX, common GND
// The same as uart.c, but USART1 (APB2) instead of USART2

// Receive (ring buffer)
#define LINK_BUF_SIZE 64U

static volatile char s_rx_buf[LINK_BUF_SIZE];
static volatile uint32_t s_write = 0U;
static volatile uint32_t s_read = 0U;

void link_init(void)
{
    // clock enable: USART1 is on APB2
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    while ((RCC->APB2ENR & RCC_APB2ENR_USART1EN) == 0U) { }

    // clock selection: PCLK2 (80 MHz)
    RCC->CCIPR &= ~RCC_CCIPR_USART1SEL;

    USART1->CR1 = 0U;
    USART1->BRR = ((SystemCoreClock + 115200U / 2U) / 115200U);
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE | USART_CR1_RXNEIE;
    NVIC_EnableIRQ(USART1_IRQn);
}

void USART1_IRQHandler(void)
{
    // Overrun: clear the flag, or the interrupt never stops
    if ((USART1->ISR & USART_ISR_ORE) != 0U) {
        USART1->ICR = USART_ICR_ORECF;
    }

    if ((USART1->ISR & USART_ISR_RXNE) != 0U) {
        char c = (char)USART1->RDR; // read the char (clears RXNE)

        uint32_t next = s_write + 1U;
        if (next == LINK_BUF_SIZE) {
            next = 0U;
        }
        if (next == s_read) {
            return; // buffer full: drop this char
        }
        s_rx_buf[s_write] = c;
        s_write = next;
    }
}

bool link_getc(char *c)
{
    if (s_read == s_write) {
        return false; // nothing new
    }
    *c = s_rx_buf[s_read];

    s_read++;
    if (s_read == LINK_BUF_SIZE) {
        s_read = 0U;
    }
    return true;
}

void link_putc(char c)
{
    while ((USART1->ISR & USART_ISR_TXE) == 0U) { }
    USART1->TDR = (uint8_t)c;
}

void link_puts(const char *s)
{
    while (*s != '\0') {
        link_putc(*s);
        s++;
    }
}