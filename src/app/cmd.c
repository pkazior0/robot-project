#include "cmd.h"
#include "checksum.h"

void cmd_init(cmd_parser_t *p)
{
    p->len = 0U;
    p->overflow = false;
    p->line[0] = '\0';
    p->need_checksum = false;
}

void cmd_init_checksum(cmd_parser_t *p)
{
    cmd_init(p);
    p->need_checksum = true;
}

// Reads a number from the text, starting at position *i.
// Example: line = "v 120 80", *i = 2  ->  value = 120, *i = 5 (behind the number)
// Returns false if there is no correct number at this place.
static bool read_number(const char *line, uint32_t *i, int32_t *value)
{
    uint32_t pos = *i;
    bool negative = false;
    int32_t result = 0;

    // optional minus sign
    if (line[pos] == '-') {
        negative = true;
        pos++;
    }

    // there must be at least one digit
    if ((line[pos] < '0') || (line[pos] > '9')) {
        return false;
    }

    // digit by digit: "120" -> 1 -> 12 -> 120
    while ((line[pos] >= '0') && (line[pos] <= '9')) {
        result = (result * 10) + (line[pos] - '0'); // '7' - '0' = 7
        if (result > 10000) {
            return false; // absurd value
        }
        pos++;
    }

    // after a number there must be a space or the end ("1a0" is wrong)
    if ((line[pos] != ' ') && (line[pos] != '\0')) {
        return false;
    }

    if (negative) {
        result = -result;
    }
    *value = result;
    *i = pos; // tell the caller where the number ended
    return true;
}

// Skip spaces: move i to the first character that is not a space
static uint32_t skip_spaces(const char *line, uint32_t i)
{
    while (line[i] == ' ') {
        i++;
    }
    return i;
}

// "v 120 80" or "v 100". i points just behind the 'v'.
static cmd_t parse_speed(const char *line, uint32_t i)
{
    cmd_t cmd = { .type = CMD_INVALID, .l_rpm = 0, .r_rpm = 0 };
    int32_t numbers[2] = { 0, 0 };
    uint32_t count = 0U;

    // read up to 2 numbers
    i = skip_spaces(line, i);
    while (line[i] != '\0') {
        if (count == 2U) {
            return cmd; // a third number: wrong
        }
        if (!read_number(line, &i, &numbers[count])) {
            return cmd; // not a number
        }
        count++;
        i = skip_spaces(line, i);
    }

    if (count == 0U) {
        return cmd; // "v" without a number
    }
    if (count == 1U) {
        numbers[1] = numbers[0]; // "v 100": the same for both wheels
    }

    // speed range check
    if ((numbers[0] < -CMD_RPM_LIMIT) || (numbers[0] > CMD_RPM_LIMIT)
        || (numbers[1] < -CMD_RPM_LIMIT) || (numbers[1] > CMD_RPM_LIMIT)) {
        return cmd;
    }

    cmd.type = CMD_SPEED;
    cmd.l_rpm = numbers[0];
    cmd.r_rpm = numbers[1];
    return cmd;
}

// "t xx" or "t -xx"
static cmd_t parse_turn(const char *line, uint32_t i)
{
    cmd_t cmd = { .type = CMD_INVALID, .l_rpm = 0, .r_rpm = 0, .angle = 0 };
    int32_t angle = 0;

    i = skip_spaces(line, i);
    if (!read_number(line, &i, &angle)) {
        return cmd; // "t" without a number, or not a number
    }
    if (line[skip_spaces(line, i)] != '\0') {
        return cmd; // something after the number
    }
    if ((angle < -CMD_ANGLE_LIMIT) || (angle > CMD_ANGLE_LIMIT)) {
        return cmd;
    }

    cmd.type = CMD_TURN;
    cmd.angle = angle;
    return cmd;
}

// Parse one complete line, "v 120 80", "v 100", "s", "r" or "t 90"
static cmd_t parse_line(const char *line)
{
    cmd_t cmd = { .type = CMD_INVALID, .l_rpm = 0, .r_rpm = 0 };
    uint32_t i = skip_spaces(line, 0U); // position of the first letter

    // "s" = stop: only the letter s
    if (line[i] == 's') {
        if (line[skip_spaces(line, i + 1U)] == '\0') { // nothing after s
            cmd.type = CMD_STOP;
        }
        return cmd;
    }

    // "r" = reset fault: only the letter r
    if (line[i] == 'r') {
        if (line[skip_spaces(line, i + 1U)] == '\0') { // nothing after r
            cmd.type = CMD_RESET;
        }
        return cmd;
    }

    // "v ..." = speed: the letter v and a space behind it
    if ((line[i] == 'v') && (line[i + 1U] == ' ')) {
        return parse_speed(line, i + 1U);
    }

    // "t ..." = turn: the letter t and a space behind it
    if ((line[i] == 't') && (line[i + 1U] == ' ')) {
        return parse_turn(line, i + 1U);
    }

    return cmd; // unknown command
}

bool cmd_feed(cmd_parser_t *p, char c, cmd_t *out)
{
    if ((c == '\n') || (c == '\r')) {
        const bool overflow = p->overflow;
        const uint32_t len = p->len;

        p->line[p->len] = '\0';
        p->len = 0U;
        p->overflow = false;

        if (overflow) {
            out->type = CMD_INVALID;
            out->l_rpm = 0;
            out->r_rpm = 0;
            out->angle = 0;
            return true; // too long line: report it as invalid
        }
        if (len == 0U) {
            return false; // empty line (e.g. '\n' after '\r'): ignore
        }

        // link from the ESP32: wrong or missing checksum = the line was damaged
        if (p->need_checksum && !checksum_check(p->line)) {
            out->type = CMD_INVALID;
            out->l_rpm = 0;
            out->r_rpm = 0;
            out->angle = 0;
            return true;
        }

        *out = parse_line(p->line);
        return true;
    }

    if (p->len < CMD_LINE_MAX) {
        p->line[p->len] = c;
        p->len++;
    } else {
        p->overflow = true; // drop the rest of this line
    }
    return false;
}