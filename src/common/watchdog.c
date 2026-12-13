#include "watchdog.h"

// Values written to IWDG->KR key register at regular intervals
#define IWDG_KEY_START 0xCCCCU // start the watchdog
#define IWDG_KEY_UNLOCK 0x5555U // allow writing PR, RLR and WINR
#define IWDG_KEY_REFRESH 0xAAAAU // reload the counter
#define IWDG_RLR 200U // reload ticks

void iwdg_init(void)
{
    // Freeze the watchdog when the debugger stops the CPU
    DBGMCU->APB1FZR1 |= DBGMCU_APB1FZR1_DBG_IWDG_STOP;

    IWDG->KR = IWDG_KEY_START;
    IWDG->KR = IWDG_KEY_UNLOCK;

    // LSI 32 kHz / 32 = 1 kHz -> 1 tick = 1 ms
    IWDG->PR = IWDG_PR_PR_1 | IWDG_PR_PR_0; // prescaler = 011 = divide by 32
    IWDG->RLR = IWDG_RLR; // reload = 200 ticks = ~200 ms

    // wait until the new prescaler and reload values are applied
    while (IWDG->SR != 0U) { }

    iwdg_refresh();
}

void iwdg_refresh(void)
{
    IWDG->KR = IWDG_KEY_REFRESH;
}

const char *reset_cause_get(void)
{
    const char *cause = "UNKNOWN";

    if ((RCC->CSR & RCC_CSR_IWDGRSTF) != 0U) {
        cause = "WATCHDOG";
    } else if ((RCC->CSR & RCC_CSR_SFTRSTF) != 0U) {
        cause = "SOFTWARE";
    } else if ((RCC->CSR & RCC_CSR_BORRSTF) != 0U) {
        cause = "POWER";
    } else if ((RCC->CSR & RCC_CSR_PINRSTF) != 0U) {
        cause = "RESET BUTTON";
    }

    RCC->CSR |= RCC_CSR_RMVF; // clear all reset flags for the next boot
    return cause;
}