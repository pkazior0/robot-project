#ifndef LINK_H
#define LINK_H

#include "stm32l476xx.h"
#include <stdbool.h>
#include <stdint.h>

void link_init(void);
void link_putc(char c);
void link_puts(const char *s);
bool link_getc(char *c);

#endif /* LINK_H */