#include "main.h"

int main(void)
{
    clock_init_80mhz();
    systick_init();
    gpio_init();
    uart_init();
    motor_init();
    encoder_init();

    pid_ctrl_t pid_l = {
        .kp = 2.0f, .ff = 370.0f, .out_min = 0.0f, .out_max = 900.0f, .ki = 5.0f, .integral = 0.0f
    };
    float setpoint = 150.0f; // rpm

    uint32_t last_pid = millis();
    uint32_t last_setpoint = millis();
    while (1) {
        const uint32_t now_pid = millis();
        const uint32_t now_setpoint = millis();

        if ((now_pid - last_pid) >= 50U) {
            const float dt = (float)(now_pid - last_pid) / 1000.0f;
            last_pid = now_pid;

            float measured = (float)encoder_get_rpm(ENC_LEFT);
            float duty = pid_update(&pid_l, setpoint, measured, dt);
            motor_set(MOTOR_LEFT, MOTOR_FWD, (uint16_t)duty);

            // log: setpoint, measured, duty
            uart_puts("PID,");
            uart_put_u32(now_pid);
            uart_puts(",");
            uart_put_u32((uint32_t)setpoint);
            uart_puts(",");
            uart_put_u32((uint32_t)measured);
            uart_puts(",");
            uart_put_u32((uint32_t)duty);
            uart_puts("\r\n");
        }

        if ((now_setpoint - last_setpoint) >= 2000) {
            if (setpoint < 150) {
                setpoint = setpoint + 20;
            } else {
                setpoint = 70;
            }
            last_setpoint = now_setpoint;
        }
    }
}
