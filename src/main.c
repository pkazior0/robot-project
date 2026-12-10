#include "main.h"

int main(void)
{
    clock_init_80mhz();
    systick_init();
    gpio_init();
    uart_init();
    motor_init();
    encoder_init();

    pid_ctrl_t pid_l = { .kp = 8.0f, .ff = 370.0f, .out_min = 0.0f, .out_max = 900.0f };
    const float setpoint = 120.0f; // rpm

    uint32_t last = millis();
    while (1) {
        const uint32_t now = millis();

        if ((now - last) >= 50U) {
            last = now;

            float measured = (float)encoder_get_rpm(ENC_LEFT);
            float duty = pid_update(&pid_l, setpoint, measured);
            motor_set(MOTOR_LEFT, MOTOR_FWD, (uint16_t)duty);

            // log: time, setpoint, measured, duty
            uart_puts("PID,");
            uart_put_u32(now);
            uart_puts(",");
            uart_put_u32((uint32_t)setpoint);
            uart_puts(",");
            uart_put_u32((uint32_t)measured);
            uart_puts(",");
            uart_put_u32((uint32_t)duty);
            uart_puts("\r\n");
        }
    }
}
