#ifndef CMD_H
#define CMD_H

#include <stdbool.h>
#include <stdint.h>

// Text commands, one per line (ending with enter):
//   "v 100"      both wheels 100 rpm
//   "v 120 80"   left 120 rpm, right 80 rpm
//   "s"          stop
//   "r"          reset fault

#define CMD_LINE_MAX 24U  // cmd buffer
#define CMD_RPM_LIMIT 200 // above -> CMD_INVALID

// command type
typedef enum {
    CMD_SPEED = 0,  // l_rpm, r_rpm are valid
    CMD_STOP,
    CMD_RESET,      // "r": clear a fault
    CMD_INVALID,    // unknown command
} cmd_type_t;

// command structure
typedef struct {
    cmd_type_t type;
    int32_t l_rpm;
    int32_t r_rpm;
} cmd_t;

// command parser structure
typedef struct {
    char line[CMD_LINE_MAX + 1U]; // + 1 for '\0'
    uint32_t len;
    bool overflow; // ignore it
} cmd_parser_t;

void cmd_init(cmd_parser_t *p);
bool cmd_feed(cmd_parser_t *p, char c, cmd_t *out);

#endif /* CMD_H */