#include "robot.h"
#include "cmd.h"
#include "encoder.h"
#include "motor.h"
#include "pid.h"
#include "systick.h"
#include "uart.h"

// y = Ax+B for feedforward in pid
#define PID_L_A 3.0f
#define PID_L_B 70.0f
#define PID_R_A 4.3f
#define PID_R_B 11.0f

#define MIN_RPM 30.0f
#define FAILSAFE_MS 500U // no command -> stop
#define CONTROL_MS 50U // control loop period

// robot fluent control
static pid_ctrl_t s_pid_l = {
    .kp = 3.0f, .ki = 4.5f, .ff = 0.0f, .out_min = 150.0f, .out_max = 900.0f, .integral = 0.0f
};
static pid_ctrl_t s_pid_r = {
    .kp = 4.0f, .ki = 5.5f, .ff = 0.0f, .out_min = 150.0f, .out_max = 900.0f, .integral = 0.0f
};
static float s_target_l = 0.0f; // setpoint [rpm], minus = backwards
static float s_target_r = 0.0f;
static uint32_t s_last_cmd_ms = 0U; // time of the last good command
static cmd_parser_t s_parser;

// One log line: TAG,time,setpoint,measured,duty
static void log_pid(const char *tag, uint32_t t, float sp, float meas, float duty)
{
    uart_puts(tag);
    uart_puts(",");
    uart_put_u32(t);
    uart_puts(",");
    if (sp < 0.0f) {
        uart_puts("-"); // backwards
        sp = -sp;
    }
    uart_put_u32((uint32_t)sp);
    uart_puts(",");
    uart_put_u32((uint32_t)meas);
    uart_puts(",");
    uart_put_u32((uint32_t)duty);
    uart_puts("\r\n");
}

// RPM setpoint
static void set_targets(float left, float right)
{
    if ((left * s_target_l) <= 0.0f) {
        pid_reset(&s_pid_l);
    }
    if ((right * s_target_r) <= 0.0f) {
        pid_reset(&s_pid_r);
    }
    s_target_l = left;
    s_target_r = right;
}

// Read all received chars and act on complete commands
static void read_commands(uint32_t now)
{
    char c;
    cmd_t cmd;

    while (uart_getc(&c)) {
        if (cmd_feed(&s_parser, c, &cmd)) {
            if (cmd.type == CMD_SPEED) {
                set_targets((float)cmd.l_rpm, (float)cmd.r_rpm);
                s_last_cmd_ms = now;
            } else if (cmd.type == CMD_STOP) {
                set_targets(0.0f, 0.0f);
                s_last_cmd_ms = now;
            } else {
                uart_puts("ERR\r\n");
            }
        }
    }
}

// No command for too long -> stop
static void failsafe_check(uint32_t now)
{
    if ((now - s_last_cmd_ms) > FAILSAFE_MS) {
        if ((s_target_l != 0.0f) || (s_target_r != 0.0f)) {
            uart_puts("FAILSAFE: no command, stop\r\n");
        }
        set_targets(0.0f, 0.0f);
    }
}

// One control step for one wheel. Returns the PWM duty (for the log).
static float drive_wheel(pid_ctrl_t *pid, motor_id_t motor, enc_id_t enc, float ff_a, float ff_b,
                         float target, float dt)
{
    // too slow to drive (or stop): motor off, regulator from zero
    if ((target > -MIN_RPM) && (target < MIN_RPM)) {
        motor_set(motor, MOTOR_STOP, 0U);
        pid_reset(pid);
        return 0.0f;
    }

    // direction from the sign, the regulator works on a positive speed
    motor_dir_t dir = MOTOR_FWD;
    float speed = target;
    if (target < 0.0f) {
        dir = MOTOR_REV;
        speed = -target;
    }

    pid->ff = ff_b + (ff_a * speed);
    float measured = (float)encoder_get_rpm(enc); // encoder: speed without direction
    float duty = pid_update(pid, speed, measured, dt);
    motor_set(motor, dir, (uint16_t)duty);
    return duty;
}

void robot_init(void)
{
    motor_init();
    encoder_init();
    cmd_init(&s_parser);
    s_last_cmd_ms = millis();
    uart_puts("ready: v <rpm> | v <left> <right> | s\r\n");
}

bool robot_update(uint32_t now)
{
    static uint32_t last = 0U; // time of the previous control step

    read_commands(now);
    failsafe_check(now);

    if ((now - last) < CONTROL_MS) {
        return false; // not yet time for the next control step
    }

    const float dt = (float)(now - last) / 1000.0f;
    last = now;

    const float duty_l =
        drive_wheel(&s_pid_l, MOTOR_LEFT, ENC_LEFT, PID_L_A, PID_L_B, s_target_l, dt);
    const float duty_r =
        drive_wheel(&s_pid_r, MOTOR_RIGHT, ENC_RIGHT, PID_R_A, PID_R_B, s_target_r, dt);

    // log only while driving
    if ((s_target_l != 0.0f) || (s_target_r != 0.0f)) {
        log_pid("PIDL", now, s_target_l, (float)encoder_get_rpm(ENC_LEFT), duty_l);
        log_pid("PIDR", now, s_target_r, (float)encoder_get_rpm(ENC_RIGHT), duty_r);
    }
    return true;
}