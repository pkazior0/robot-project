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
    motor_set(MOTOR_LEFT, MOTOR_FWD, 500U);
    motor_set(MOTOR_RIGHT, MOTOR_FWD, 500U);

    uint32_t last = millis();
    while (1) {
        const uint32_t now = millis();

        if ((now - last) >= 200U) {
            last = now;
            uart_puts("ticks(l)=");
            uart_put_u32(encoder_get_period(ENC_LEFT));
            uart_puts(" rpm(l)=");
            uart_put_u32(encoder_get_rpm(ENC_LEFT));
            uart_puts(" ticks(r)=");
            uart_put_u32(encoder_get_period(ENC_RIGHT));
            uart_puts(" rpm(r)=");
            uart_put_u32(encoder_get_rpm(ENC_RIGHT));
            uart_puts("\r\n");
        }
    }
}
