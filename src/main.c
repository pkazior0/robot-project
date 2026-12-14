#include "main.h"

// y = Ax+B for feedforward in pid
#define PID_L_A 3.0f
#define PID_L_B 70.0f
#define PID_R_A 4.3f
#define PID_R_B 11.0f

// Setpoint profile: speed changes every 1 s, then stop
static float profile_setpoint(uint32_t t_ms)
{
    if (t_ms < 1000U) {
        return 100.0f;
    } else if (t_ms < 2000U) {
        return 60.0f;
    } else if (t_ms < 3000U) {
        return 110.0f;
    }
    return 0.0f;
}

// One log line: TAG,time,setpoint,measured,duty
static void log_pid(const char *tag, uint32_t t, float sp, float meas, float duty)
{
    uart_puts(tag);
    uart_puts(",");
    uart_put_u32(t);
    uart_puts(",");
    uart_put_u32((uint32_t)sp);
    uart_puts(",");
    uart_put_u32((uint32_t)meas);
    uart_puts(",");
    uart_put_u32((uint32_t)duty);
    uart_puts("\r\n");
}

int main(void)
{
    clock_init_80mhz();
    systick_init();
    gpio_init();
    uart_init();
    uart_puts("reset cause: ");
    uart_puts(reset_cause_get());
    uart_puts("\r\n");
    motor_init();
    encoder_init();

    pid_ctrl_t pid_l = {
        .kp = 3.0f, .ki = 4.5f, .ff = 0.0f, .out_min = 150.0f, .out_max = 900.0f, .integral = 0.0f
    };
    pid_ctrl_t pid_r = {
        .kp = 4.0f, .ki = 5.5f, .ff = 0.0f, .out_min = 150.0f, .out_max = 900.0f, .integral = 0.0f
    };

    uart_puts("press B1 to start\r\n");
    while ((GPIOC->IDR & GPIO_IDR_ID13) != 0U) { } // B1 pressed = low
    delay_ms(500U); // time to take your hand away

    const uint32_t start = millis();
    uint32_t last = start;
    iwdg_init();

    cmd_parser_t parser;
    cmd_init(&parser);

    while (1) {
        const uint32_t now = millis();

        char c;
        cmd_t cmd;
        while (uart_getc(&c)) {
            if (cmd_feed(&parser, c, &cmd)) {
                if (cmd.type == CMD_SPEED) {
                    uart_puts("OK speed\r\n");
                } else if (cmd.type == CMD_STOP) {
                    uart_puts("OK stop\r\n");
                } else {
                    uart_puts("ERR\r\n");
                }
            }
        }

        if ((now - last) >= 50U) {
            const float dt = (float)(now - last) / 1000.0f;
            last = now;
            iwdg_refresh();

            const float sp = profile_setpoint(now - start);

            pid_l.ff = PID_L_B + PID_L_A * sp;
            pid_r.ff = PID_R_B + PID_R_A * sp;

            // end of profile: stop both motors, clear integrals
            if (sp == 0.0f) {
                motor_set(MOTOR_LEFT, MOTOR_STOP, 0U);
                motor_set(MOTOR_RIGHT, MOTOR_STOP, 0U);
                pid_reset(&pid_l);
                pid_reset(&pid_r);
                continue;
            }

            const float meas_l = (float)encoder_get_rpm(ENC_LEFT);
            const float meas_r = (float)encoder_get_rpm(ENC_RIGHT);
            const float duty_l = pid_update(&pid_l, sp, meas_l, dt);
            const float duty_r = pid_update(&pid_r, sp, meas_r, dt);
            motor_set(MOTOR_LEFT, MOTOR_FWD, (uint16_t)duty_l);
            motor_set(MOTOR_RIGHT, MOTOR_FWD, (uint16_t)duty_r);

            log_pid("PIDL", now - start, sp, meas_l, duty_l);
            log_pid("PIDR", now - start, sp, meas_r, duty_r);
        }
    }
}
