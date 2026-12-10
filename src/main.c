#include "main.h"

int main(void)
{
    clock_init_80mhz();
    systick_init();
    gpio_init();
    uart_init();
    motor_init();
    encoder_init();

    // PWM -> speed characteristics (no motor load)
    for (uint16_t duty = 300U; duty <= 900U; duty += 50U) {
        motor_set(MOTOR_LEFT, MOTOR_FWD, duty);
        motor_set(MOTOR_RIGHT, MOTOR_FWD, duty);

        delay_ms(1500U); // speed settle

        // average of 5 readings, 100 ms apart
        uint32_t sum_l = 0U;
        uint32_t sum_r = 0U;
        for (uint32_t i = 0U; i < 5U; i++) {
            sum_l += encoder_get_rpm(ENC_LEFT);
            sum_r += encoder_get_rpm(ENC_RIGHT);
            delay_ms(100U);
        }

        // one CSV line: PWM,duty,rpm_left,rpm_right
        uart_puts("PWM,");
        uart_put_u32(duty);
        uart_puts(",");
        uart_put_u32(sum_l / 5U);
        uart_puts(",");
        uart_put_u32(sum_r / 5U);
        uart_puts("\r\n");
    }

    motor_set(MOTOR_LEFT, MOTOR_STOP, 0U);
    motor_set(MOTOR_RIGHT, MOTOR_STOP, 0U);
    uart_puts("PWM_DONE\r\n");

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
