#include "pid.h"

// u(t) = Kp·e(t) + Ki·∫e(t)dt + Kd·de/dt
// proportional = offset + (Kp * (setpoint - measured))
// integral in MCU = sum(e · dt)

float pid_update(pid_ctrl_t *pid, float setpoint, float measured, float dt)
{
    // Error: how far we are from the target
    float error = setpoint - measured;

    // Intergral part of the regulator
    float new_integral = pid->integral + (error * dt);

    // Output: base duty + proportional and integral correction
    float out = pid->ff + (pid->kp * error) + (pid->ki * new_integral);

    // Clamp to limits
    if (out > pid->out_max) {
        out = pid->out_max; // saturated: keep the old integral
    } else if (out < pid->out_min) {
        out = pid->out_min; // saturated: keep the old integral
    } else {
        pid->integral = new_integral; // within limits: integrate
    }

    return out;
}

void pid_reset(pid_ctrl_t *pid)
{
    pid->integral = 0.0f;
}