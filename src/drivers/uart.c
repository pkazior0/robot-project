#include "uart.h"

// picocom -b 115200 /dev/ttyACM0

// Receive (ring buffer)
#define RX_BUF_SIZE 64U

static volatile char s_rx_buf[RX_BUF_SIZE];
static volatile uint32_t s_write = 0U; // interrupt writes the next char
static volatile uint32_t s_read = 0U; // main reads the next char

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
    USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE | USART_CR1_RXNEIE;
    NVIC_EnableIRQ(USART2_IRQn);
}

void USART2_IRQHandler(void)
{
    // Overrun: if next char appears before previous was read. Writing 1 to ORECF clears the ORE
    // flag
    if ((USART2->ISR & USART_ISR_ORE) != 0U) {
        USART2->ICR = USART_ICR_ORECF;
    }

    // New char was received
    if ((USART2->ISR & USART_ISR_RXNE) != 0U) {
        char c = (char)USART2->RDR; // read the char (clears RXNE)

        /*
        s_write tells where to put next char
        s_read tells from where we can read next char
        they should be the same only if buffer is empty
        so when putting next char we need 1 place between them to detect full buffer
        */

        uint32_t next = s_write + 1U;
        if (next == RX_BUF_SIZE) {
            next = 0U; // end of the table -> back to the start
        }

        if (next == s_read) {
            return; // buffer full: drop this char
        }

        s_rx_buf[s_write] = c;
        s_write = next;
    }
}

bool uart_getc(char *c)
{
    if (s_read == s_write) {
        return false; // nothing new
    }

    *c = s_rx_buf[s_read]; // take the oldest char

    s_read++;
    if (s_read == RX_BUF_SIZE) {
        s_read = 0U; // end of the table -> back to the start
    }
    return true;
}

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
