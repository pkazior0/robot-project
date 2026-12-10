#include "pid.h"

float pid_update(const pid_ctrl_t *pid, float setpoint, float measured)
{
    // Error: how far we are from the target
    float error = setpoint - measured;

    // Output: base duty + proportional correction
    float out = pid->ff + (pid->kp * error);

    // Clamp to limits
    if (out > pid->out_max) {
        out = pid->out_max;
    } else if (out < pid->out_min) {
        out = pid->out_min;
    }

    return out;
}