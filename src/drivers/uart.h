#ifndef UART_H
#define UART_H

#include "stm32l476xx.h"
#include <stdint.h>
#include <stdbool.h>

// USART2 = ST-Link, 115200 8N1
void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);
void uart_put_u32(uint32_t value);

// Non-blocking read
bool uart_getc(char *c);

#endif /* UART_H */