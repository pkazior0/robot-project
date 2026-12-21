#ifndef LINK_H
#define LINK_H

#include "stm32l476xx.h"
#include <stdbool.h>
#include <stdint.h>

void link_init(void);
void link_putc(char c);
void link_puts(const char *s);
bool link_getc(char *c);
void link_line_start(void);
void link_line_end(void);
void link_put_u32(uint32_t value);
void link_put_i32(int32_t value);

#endif /* LINK_H */