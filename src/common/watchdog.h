#ifndef WATCHDOG_H
#define WATCHDOG_H

#include "stm32l476xx.h"
#include <stdint.h>

void iwdg_init(void);    // start watchdog: ~200 ms timeout
void iwdg_refresh(void); // feed watchdog

// Last reset cause as text
const char *reset_cause_get(void);

#endif /* WATCHDOG_H */