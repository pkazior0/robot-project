#include "main.h"

int main(void)
{
    clock_init_80mhz();
    systick_init();
    gpio_init();
    uart_init();

    uart_puts("\r\nSYSCLK=");
    uart_put_u32(SystemCoreClock);
    uart_puts(" Hz");

    uint32_t last = millis();
    while (1) {
        const uint32_t now = millis();

        if ((now - last) >= 500U) {
            last = now;
            PIN_LED.port->ODR ^= (1 << PIN_LED.pin);
            uart_puts("t=");
            uart_put_u32(now);
            uart_puts(" ms\r\n");
        }
    }
}