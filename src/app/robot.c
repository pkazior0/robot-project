#include "robot.h"
#include "cmd.h"
#include "encoder.h"
#include "motor.h"
#include "pid.h"
#include "systick.h"
#include "uart.h"
#include "battery.h"
#include "ultrasonic.h"
#include "i2c.h"
#include "mpu6050.h"
#include "heading.h"
#include "steer.h"
#include "pins.h"
#include "link.h"

// y = Ax+B for feedforward in pid
#define PID_L_A 3.0f
#define PID_L_B 70.0f
#define PID_R_A 4.3f
#define PID_R_B 11.0f

#define MIN_RPM 30.0f
#define FAILSAFE_MS 500U // no command -> stop
#define CONTROL_MS 50U // control loop period

// Stalled wheel: high PWM, but the encoder sees no movement
#define STALL_DUTY 500.0f // permille
#define STALL_MS 500U // how long it must last

// Battery: 2 cells, 3.5 V per cell minimum
#define BAT_LOW_MV 7000U // below this for BAT_LOW_MS -> FAULT
#define BAT_OK_MV 7100U // "r" is accepted only above this (hysteresis)
#define BAT_LOW_MS 2000U // short drops (motors starting) are ignored

// Obstacle in front (HC-SR04)
#define OBSTACLE_CM 15U // minimum distance

// Gyro heading
#define GYRO_CAL_SAMPLES 500U // 500 samples, 2 ms apart = 1 s
#define GYRO_PERIOD_MS 10U // heading update every 10 ms

// --------------- STATE MACHINE
typedef enum {
    ROBOT_IDLE = 0, // waiting for a command
    ROBOT_DRIVE, // driving
    ROBOT_FAULT, // motors off until "r"
} robot_state_t;

static robot_state_t s_state = ROBOT_IDLE;

// robot fluent control
static pid_ctrl_t s_pid_l = {
    .kp = 3.0f, .ki = 4.5f, .ff = 0.0f, .out_min = 150.0f, .out_max = 900.0f, .integral = 0.0f
};
static pid_ctrl_t s_pid_r = {
    .kp = 4.0f, .ki = 5.5f, .ff = 0.0f, .out_min = 150.0f, .out_max = 900.0f, .integral = 0.0f
};
static float s_target_l = 0.0f; // setpoint [rpm], minus = backwards
static float s_target_r = 0.0f;
static uint32_t s_stall_ms_l = 0U; // how long wheel is stalled
static uint32_t s_stall_ms_r = 0U;
static uint32_t s_last_cmd_ms = 0U; // time of the last good command
static cmd_parser_t s_parser;
static cmd_parser_t s_link_parser; // commands from ESP32

// heading variables
static heading_t s_heading; // robot angle from the gyro
static bool s_gyro_ok = false; // MPU6050 found at start
static uint32_t s_gyro_last_ms = 0U; // time of the previous gyro sample

// steering variables
static bool s_straight = false; // both wheels the same speed: hold the heading
static float s_hold_deg = 0.0f; // heading to hold while driving straight

// TURN by an angle: "t 90" (left), "t -90" (right)
#define TURN_TIMEOUT_MS 3000U // the turn takes longer -> stop

static bool s_turning = false; // a turn is running
static float s_turn_target_deg = 0.0f; // heading to reach
static bool s_turn_left = true; // direction of the turn
static uint32_t s_turn_start_ms = 0U; // for the timeout

// battery check variables
static uint32_t s_bat_mv = 0U; // last battery voltage
static uint32_t s_bat_low_ms = 0U; // how long the battery has been too low

// Telemetry to the ESP32
#define TELEMETRY_MS 200U // one line every 200 ms
static const char *s_last_reason = "start"; // why the state changed last time

// Name of a state for the log
static const char *state_name(robot_state_t state)
{
    switch (state) {
    case ROBOT_IDLE:
        return "IDLE";
    case ROBOT_DRIVE:
        return "DRIVE";
    case ROBOT_FAULT:
        return "FAULT";
    default:
        return "?";
    }
}

// Stop all
static void stop_all(void)
{
    motor_set(MOTOR_LEFT, MOTOR_STOP, 0U);
    motor_set(MOTOR_RIGHT, MOTOR_STOP, 0U);
    s_target_l = 0.0f;
    s_target_r = 0.0f;
    pid_reset(&s_pid_l);
    pid_reset(&s_pid_r);
    s_stall_ms_l = 0U;
    s_stall_ms_r = 0U;
    s_straight = false;
}

// MAIN STATE MACHINE FUNCTION
static void change_state(robot_state_t new_state, const char *reason)
{
    uart_puts("STATE: ");
    uart_puts(state_name(s_state));
    uart_puts(" -> ");
    uart_puts(state_name(new_state));
    uart_puts(" (");
    uart_puts(reason);
    uart_puts(")\r\n");

    s_state = new_state;
    s_last_reason = reason; // for the telemetry

    if ((new_state == ROBOT_IDLE) || (new_state == ROBOT_FAULT)) {
        stop_all(); // entering IDLE or FAULT: motors always off
    }
}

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

// If the speed is too small to drive
static bool is_zero(float rpm)
{
    return (rpm > -MIN_RPM) && (rpm < MIN_RPM);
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

// True if the wheels move forward
static bool is_forward(float left, float right)
{
    return (left + right) > 0.0f;
}

// True if there is something closer than OBSTACLE_CM
static bool obstacle_ahead(void)
{
    uint32_t cm = ultrasonic_get_cm();
    return (cm == ULTRA_NO_DATA) || (cm < OBSTACLE_CM);
}

static void turn_start(float angle_deg)
{
    if (!s_gyro_ok) {
        uart_puts("TURN: no gyro\r\n");
        return;
    }
    s_turn_target_deg = heading_get_deg(&s_heading) + angle_deg;
    s_turn_left = (angle_deg > 0.0f);
    s_turn_start_ms = millis();
    s_straight = false;
    if (s_state != ROBOT_DRIVE) {
        change_state(ROBOT_DRIVE, "turn");
    }
    s_turning = true;
}

// Every control step: set the wheel speeds, stop at the target
static void turn_step(uint32_t now)
{
    if (!s_turning) {
        return;
    }
    if (s_state != ROBOT_DRIVE) {
        s_turning = false; // stopped by fault or command s
        return;
    }

    const float heading = heading_get_deg(&s_heading);

    if (turn_done(s_turn_target_deg, heading, s_turn_left)) {
        s_turning = false;
        change_state(ROBOT_IDLE, "turn done");
        int32_t err = (int32_t)(heading - s_turn_target_deg);
        uart_puts("TURN: error ");
        if (err < 0) {
            uart_puts("-");
            err = -err;
        }
        uart_put_u32((uint32_t)err);
        uart_puts(" deg\r\n");
        return;
    }
    if ((now - s_turn_start_ms) > TURN_TIMEOUT_MS) {
        s_turning = false;
        change_state(ROBOT_IDLE, "turn timeout");
        return;
    }

    s_last_cmd_ms = now; // one "t" command
    const float speed = turn_speed(s_turn_target_deg, heading);
    set_targets(-speed, speed); // left wheel back, right wheel forward = turn left
}

// What to do with one complete command, depending on the state
static void handle_command(const cmd_t *cmd, uint32_t now)
{
    if (cmd->type == CMD_INVALID) {
        uart_puts("ERR\r\n");
        return;
    }

    // In FAULT only "r" is accepted
    if (s_state == ROBOT_FAULT) {
        if ((cmd->type == CMD_RESET) && (s_bat_mv < BAT_OK_MV)) {
            uart_puts("FAULT: battery still low\r\n");
        } else if (cmd->type == CMD_RESET) {
            change_state(ROBOT_IDLE, "fault cleared");
        } else {
            uart_puts("FAULT: send r first\r\n");
        }
        return;
    }

    s_last_cmd_ms = now; // a good command: the fail-safe timer starts again
    s_turning = false; // a new command cancels the turn

    if (cmd->type == CMD_SPEED) {
        // forward into an obstacle: refuse (backwards and turning are still allowed)
        if (is_forward((float)cmd->l_rpm, (float)cmd->r_rpm) && obstacle_ahead()) {
            uart_puts("OBSTACLE: forward blocked\r\n");
            if (s_state == ROBOT_DRIVE) {
                change_state(ROBOT_IDLE, "obstacle");
            }
            return;
        }

        set_targets((float)cmd->l_rpm, (float)cmd->r_rpm);
        bool moving = !is_zero(s_target_l) || !is_zero(s_target_r);

        // straight driving starts now: remember the heading to hold
        bool straight = moving && (cmd->l_rpm == cmd->r_rpm);
        if (straight && !s_straight) { // save angle only on start of straight move
            s_hold_deg = heading_get_deg(&s_heading);
        }
        s_straight = straight;

        if ((s_state == ROBOT_IDLE) && moving) {
            change_state(ROBOT_DRIVE, "command v");
        } else if ((s_state == ROBOT_DRIVE) && !moving) {
            change_state(ROBOT_IDLE, "speed 0");
        }
    } else if (cmd->type == CMD_TURN) {
        turn_start((float)cmd->angle);
    } else if (cmd->type == CMD_STOP) {
        if (s_state == ROBOT_DRIVE) {
            change_state(ROBOT_IDLE, "command s");
        }
    }
}

// Read all received chars from USB and ESP32, handle complete commands.
// Each source has its own parser, so their chars never colide
static void read_commands(uint32_t now)
{
    char c;
    cmd_t cmd;

    while (uart_getc(&c)) {
        if (cmd_feed(&s_parser, c, &cmd)) {
            handle_command(&cmd, now);
        }
    }
    while (link_getc(&c)) {
        if (cmd_feed(&s_link_parser, c, &cmd)) {
            handle_command(&cmd, now);
        }
    }
}

// Returns PWM duty
static float drive_wheel(pid_ctrl_t *pid, motor_id_t motor, float ff_a, float ff_b, float target,
                         float measured, float dt)
{
    // too slow to drive: this wheel off, its regulator from zero
    if (is_zero(target)) {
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
    float duty = pid_update(pid, speed, measured, dt);
    motor_set(motor, dir, (uint16_t)duty);
    return duty;
}

static bool stall_check(uint32_t *stall_ms, float duty, float measured, uint32_t dt_ms)
{
    if ((duty >= STALL_DUTY) && (measured == 0.0f)) {
        *stall_ms += dt_ms; // high PWM and no movement: count
    } else {
        *stall_ms = 0U; // the wheel moves: start counting from zero
    }
    return *stall_ms >= STALL_MS;
}

// DRIVE state: speed PI for both wheels, stall check, log
static void drive_step(uint32_t now, uint32_t dt_ms)
{
    // obstacle appeared while driving forward: stop at once
    if (is_forward(s_target_l, s_target_r) && obstacle_ahead()) {
        change_state(ROBOT_IDLE, "obstacle");
        return;
    }

    const float dt = (float)dt_ms / 1000.0f;
    const float meas_l = (float)encoder_get_rpm(ENC_LEFT);
    const float meas_r = (float)encoder_get_rpm(ENC_RIGHT);

    // driving straight: correct the wheel speeds with the gyro
    float target_l = s_target_l;
    float target_r = s_target_r;
    if (s_straight && s_gyro_ok) {
        const float corr = steer_correction(s_hold_deg, heading_get_deg(&s_heading));
        target_l = s_target_l - corr;
        target_r = s_target_r + corr;
    }

    const float duty_l = drive_wheel(&s_pid_l, MOTOR_LEFT, PID_L_A, PID_L_B, target_l, meas_l, dt);
    const float duty_r = drive_wheel(&s_pid_r, MOTOR_RIGHT, PID_R_A, PID_R_B, target_r, meas_r, dt);

    log_pid("PIDL", now, target_l, meas_l, duty_l);
    log_pid("PIDR", now, target_r, meas_r, duty_r);

    if (stall_check(&s_stall_ms_l, duty_l, meas_l, dt_ms)) {
        change_state(ROBOT_FAULT, "left wheel stalled");
    } else if (stall_check(&s_stall_ms_r, duty_r, meas_r, dt_ms)) {
        change_state(ROBOT_FAULT, "right wheel stalled");
    }
}

// Measure the battery. Too low for BAT_LOW_MS -> FAULT.
static void battery_check(uint32_t dt_ms)
{
    s_bat_mv = battery_read_mv();

    if (s_bat_mv < BAT_LOW_MV) {
        s_bat_low_ms += dt_ms; // too low: count how long
    } else {
        s_bat_low_ms = 0U; // OK again: start from zero
    }

    if ((s_bat_low_ms >= BAT_LOW_MS) && (s_state != ROBOT_FAULT)) {
        change_state(ROBOT_FAULT, "battery low");
    }
}

// Measure the gyro bias. The robot MUST stand still for 1 s
static void gyro_calibrate(void)
{
    uart_puts("gyro calibration, do not move the robot...\r\n");

    for (uint32_t i = 0U; i < GYRO_CAL_SAMPLES; i++) {
        int16_t gz = 0;
        if (mpu6050_read_gyro_z(&gz)) {
            heading_cal_add(&s_heading, gz);
        }
        delay_ms(2U);
    }
    heading_cal_finish(&s_heading);
    s_gyro_last_ms = millis(); // the angle is counted from now on

    uart_puts("gyro bias: ");
    int32_t bias = (int32_t)s_heading.bias;
    if (bias < 0) {
        uart_puts("-");
        bias = -bias;
    }
    uart_put_u32((uint32_t)bias);
    uart_puts("\r\n");
}

// Read the gyro and add the rotation to the heading, every 10 ms
static void gyro_update(uint32_t now)
{
    if (!s_gyro_ok || ((now - s_gyro_last_ms) < GYRO_PERIOD_MS)) {
        return;
    }
    const float dt = (float)(now - s_gyro_last_ms) / 1000.0f;
    s_gyro_last_ms = now;

    int16_t gz = 0;
    if (mpu6050_read_gyro_z(&gz)) {
        heading_update(&s_heading, gz, dt);
    }
}

void robot_init(void)
{
    motor_init();
    encoder_init();
    cmd_init(&s_parser);
    cmd_init_checksum(&s_link_parser); // lines from the ESP32 must have a checksum
    link_init();
    stop_all();
    s_state = ROBOT_IDLE;
    s_last_cmd_ms = millis();
    uart_puts("ready: v <rpm> | v <left> <right> | s | r\r\n");
    battery_init();
    ultrasonic_init();
    i2c_init();
    heading_init(&s_heading);
    s_gyro_ok = mpu6050_init();
    if (s_gyro_ok) {
        gyro_calibrate();
    } else {
        uart_puts("MPU6050 NOT FOUND\r\n");
    }
}

// Send the robot state to the ESP32 every 200 ms
// T,<battmV>,<state>,<obstacle cm>,<heading deg>,<rpm left>,<rpm right>,<last reason>
// e.g. "T,7650,DRIVE,42,93,100,98,command v"
static void send_telemetry(uint32_t now)
{
    static uint32_t last = 0U;

    if ((now - last) < TELEMETRY_MS) {
        return;
    }
    last = now;

    link_line_start();
    link_puts("T,");
    link_put_u32(s_bat_mv);
    link_putc(',');
    link_puts(state_name(s_state));
    link_putc(',');
    link_put_u32(ultrasonic_get_cm());
    link_putc(',');
    link_put_i32((int32_t)heading_get_deg(&s_heading));
    link_putc(',');
    link_put_u32(encoder_get_rpm(ENC_LEFT));
    link_putc(',');
    link_put_u32(encoder_get_rpm(ENC_RIGHT));
    link_putc(',');
    link_puts(s_last_reason);
    link_line_end(); // "*XX\n"
}

bool robot_update(uint32_t now)
{
    static uint32_t last = 0U; // time of the previous control step

    read_commands(now);
    ultrasonic_update(now);
    gyro_update(now);
    send_telemetry(now); // it lasts ca. 3 ms here !!!

    if ((now - last) < CONTROL_MS) {
        return false; // not yet time for the next control step
    }
    const uint32_t dt_ms = now - last;
    last = now;

    battery_check(dt_ms);
    turn_step(now);

    switch (s_state) {
    case ROBOT_IDLE:
        // nothing to do: motors were switched off when entering IDLE
        break;

    case ROBOT_DRIVE:
        if ((now - s_last_cmd_ms) > FAILSAFE_MS) {
            change_state(ROBOT_IDLE, "fail-safe: no command for 500 ms");
        } else {
            drive_step(now, dt_ms);
        }
        break;

    case ROBOT_FAULT:
        // nothing to do: motors are off, waiting for "r"
        break;

    default:
        // unknown state (memory error?): the safest thing is FAULT
        change_state(ROBOT_FAULT, "unknown state");
        break;
    }

    return true;
}