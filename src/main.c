#include "main.h"

int main(void)
{
    clock_init_80mhz();
    systick_init();
    gpio_init();
    uart_init();

    uart_puts("reset cause: ");
    uart_puts(reset_cause_get());
    uart_puts("\r\n");

    robot_init();
    iwdg_init();

    while (1) {
        // feed the watchdog only when the control step was done
        if (robot_update(millis())) {
            iwdg_refresh();
        }
    }
}
