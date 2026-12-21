#ifndef CHECKSUM_H
#define CHECKSUM_H

#include <stdbool.h>
#include <stdint.h>

// The sum = XOR of all chars before *, written as 2 hex digits

uint8_t checksum_calc(const char *text);
void checksum_to_chars(uint8_t sum, char *first, char *second);
bool checksum_check(char *line);

#endif /* CHECKSUM_H */