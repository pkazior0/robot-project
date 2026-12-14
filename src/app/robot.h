#ifndef ROBOT_H
#define ROBOT_H

#include <stdbool.h>
#include <stdint.h>

// Robot: commands from UART, fail-safe, speed PI for both wheels

// Start motors, encoders and the command parser
void robot_init(void);

// Returns true when a control step (every 50 ms) was done.
bool robot_update(uint32_t now);

#endif /* ROBOT_H */