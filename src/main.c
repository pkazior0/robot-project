#include "main.h"

int main(void)
{
    clock_init_80mhz();
    systick_init();
    gpio_init();
    uart_init();
    motor_init();

    uart_puts("\r\nSYSCLK=");
    uart_put_u32(SystemCoreClock);
    uart_puts(" Hz\r\n");

    encoder_init();
    motor_set(MOTOR_LEFT, MOTOR_FWD, 400U);

    uint32_t last = millis();
    while (1) {
        const uint32_t now = millis();

        if ((now - last) >= 200U) {
            last = now;
            uart_puts("ticks=");
            uart_put_u32(encoder_get_period());
            uart_puts(" rpm=");
            uart_put_u32(encoder_get_rpm());
            uart_puts("\r\n");
        }
    }
}
