#ifndef PID_H
#define PID_H

typedef struct {
    float kp;        // proportional gain [permille per rpm]
    float ki;        // integral part [permille per (rpm * s)]
    float ff;        // feedforward: base duty [permille]
    float out_min;   // output limits [permille]
    float out_max;
    float integral; // state
} pid_ctrl_t;

float pid_update(pid_ctrl_t *pid, float setpoint, float measured, float dt);
void pid_reset(pid_ctrl_t *pid);

#endif /* PID_H */