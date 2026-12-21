#include "link.h"
#include "checksum.h"

// USART1 = link to ESP32, 115200 8N1
// PA9 = TX -> ESP32 RX, PA10 = RX <- ESP32 TX, common GND
// The same as uart.c, but USART1 (APB2) instead of USART2

// Receive (ring buffer)
#define LINK_BUF_SIZE 64U

static volatile char s_rx_buf[LINK_BUF_SIZE];
static volatile uint32_t s_write = 0U;
static volatile uint32_t s_read = 0U;

// Transmit with DMA, link_putc only writes into this buffer
// link_line_end() starts the DMA
#define LINK_TX_SIZE 96U

static char s_tx_buf[LINK_TX_SIZE];
static uint32_t s_tx_len = 0U; // chars in the buffer
static uint8_t s_tx_sum = 0U; // checksum: XOR of all chars since link_line_start()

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

    // DMA1 channel 4, request 2 = (0010) in DMA1_CSELR
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
    DMA1_CSELR->CSELR &= ~DMA_CSELR_C4S;
    DMA1_CSELR->CSELR |= (2U << DMA_CSELR_C4S_Pos);
    DMA1_Channel4->CPAR = (uint32_t)&USART1->TDR; // palce where DMA writes

    USART1->CR3 |= USART_CR3_DMAT; // USART1 asks the DMA for the next char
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

// check DMA still sending
static bool tx_busy(void)
{
    return ((DMA1_Channel4->CCR & DMA_CCR_EN) != 0U) && (DMA1_Channel4->CNDTR != 0U);
}

// Add one char to the line
void link_putc(char c)
{
    if (s_tx_len < LINK_TX_SIZE) {
        s_tx_buf[s_tx_len] = c;
        s_tx_len++;
    }
    s_tx_sum = s_tx_sum ^ (uint8_t)c; // every char goes into the checksum
}

void link_puts(const char *s)
{
    while (*s != '\0') {
        link_putc(*s);
        s++;
    }
}

// The same as uart_put_u32: number -> text
void link_put_u32(uint32_t value)
{
    char buf[10];
    uint32_t n = 0U;

    // 123 -> '3', '2', '1'
    do {
        buf[n] = (char)('0' + (value % 10U));
        n++;
        value /= 10U;
    } while (value != 0U);

    // send in reverse: '1', '2', '3'
    while (n > 0U) {
        n--;
        link_putc(buf[n]);
    }
}

// First send "-" if number is negative, then number without sign
void link_put_i32(int32_t value)
{
    if (value < 0) {
        link_putc('-');
        value = -value;
    }
    link_put_u32((uint32_t)value);
}

void link_line_start(void)
{
    // the buffer is still being sent
    while (tx_busy()) { }

    s_tx_len = 0U; // a new line starts
    s_tx_sum = 0U; // checksum too
}

void link_line_end(void)
{
    char first;
    char second;
    checksum_to_chars(s_tx_sum, &first, &second); // before link_putc changes s_tx_sum

    link_putc('*');
    link_putc(first);
    link_putc(second);
    link_putc('\n');
    // start DMA: from s_tx_buf, s_tx_len chars, to USART1->TDR
    DMA1_Channel4->CCR = 0U; // channel off
    DMA1->IFCR = DMA_IFCR_CGIF4; // clear old flags
    DMA1_Channel4->CMAR = (uint32_t)s_tx_buf; // our buffer
    DMA1_Channel4->CNDTR = s_tx_len; // how many chars
    DMA1_Channel4->CCR = DMA_CCR_MINC | DMA_CCR_DIR | DMA_CCR_EN; // next char, memory -> USART
}