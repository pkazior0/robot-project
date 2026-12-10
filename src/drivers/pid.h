#ifndef PID_H
#define PID_H

typedef struct {
    float kp;        // proportional gain [permille per rpm]
    float ff;        // feedforward: base duty [permille]
    float out_min;   // output limits [permille]
    float out_max;
} pid_ctrl_t;

float pid_update(const pid_ctrl_t *pid, float setpoint, float measured);

#endif /* PID_H */