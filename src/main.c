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

    uint32_t last = millis();
    while (1) {
        /*
        const uint32_t now = millis();

        if ((now - last) >= 500U) {
            last = now;
            PIN_LED.port->ODR ^= (1UL << PIN_LED.pin);
            MOT_L_IN1.port->ODR ^= (1UL << MOT_L_IN1.pin);
            uart_puts("t=");
            uart_put_u32(now);
            uart_puts(" ms\r\n");
        }

        */
        motor_set(MOTOR_LEFT, MOTOR_FWD, 500U);
        delay_ms(2000U);
        motor_set(MOTOR_LEFT, MOTOR_REV, 500U);
        delay_ms(2000U);
        motor_set(MOTOR_LEFT, MOTOR_STOP, 0U);
        delay_ms(1000U);

        motor_set(MOTOR_RIGHT, MOTOR_FWD, 500U);
        delay_ms(2000U);
        motor_set(MOTOR_RIGHT, MOTOR_REV, 500U);
        delay_ms(2000U);
        motor_set(MOTOR_RIGHT, MOTOR_STOP, 0U);
    }
}
