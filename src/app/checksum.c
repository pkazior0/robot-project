#include "checksum.h"

/*
    Idea - 1 byte is always 2 chars in hex notation
    We have to get 2 digits from message
*/

// get the XORed sum of message
uint8_t checksum_calc(const char *text)
{
    uint8_t sum = 0U;
    uint32_t i = 0U;

    while ((text[i] != '\0') && (text[i] != '*')) {
        sum = sum ^ (uint8_t)text[i];
        i++;
    }
    return sum;
}

// One hex digit from decimal '0'..'9', 'A'..'F'
static char hex_digit(uint8_t value)
{
    if (value < 10U) {
        return (char)('0' + value); // 0..9 -> '0'..'9'
    }
    return (char)('A' + (value - 10U)); // 10..15 -> 'A'..'F'
}

void checksum_to_chars(uint8_t sum, char *first, char *second)
{
    uint8_t upper = sum >> 4; // get first char of the checksum
    uint8_t lower = sum & 0x0FU; // get second char of the checksum

    *first = hex_digit(upper);
    *second = hex_digit(lower);
}

// checksum main function
bool checksum_check(char *line)
{
    // find the position of "*" or end of line in received message
    uint32_t star = 0U;
    while ((line[star] != '\0') && (line[star] != '*')) {
        star++;
    }
    if (line[star] != '*') {
        return false; // no "*" in the line
    }

    // check end of line after 2 checksum digits
    if ((line[star + 1U] == '\0') || (line[star + 2U] == '\0') || (line[star + 3U] != '\0')) {
        return false;
    }

    // sum as 2 chars
    char first;
    char second;
    checksum_to_chars(checksum_calc(line), &first, &second);

    // compare with the 2 chars that came behind *
    if ((line[star + 1U] != first) || (line[star + 2U] != second)) {
        return false; // the line was damaged
    }

    // correct cut "*67" off, the parser gets "v 100"
    line[star] = '\0';
    return true;
}