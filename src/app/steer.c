#include "steer.h"

// Driving straight with the gyro: P regulator
// idea is to save current angle when new move command appears
// every 50 ms checks real movement with saved angle, correction = KP * error
// dont affect PI regulator for RPM. only changes setpoint

float steer_correction(float hold_deg, float now_deg)
{
    // how far the robot has turned away from the heading it should hold
    float error = hold_deg - now_deg;

    // P regulator
    float correction = STEER_KP * error;

    // limit, so one wheel never stops or races
    if (correction > STEER_MAX_RPM) {
        correction = STEER_MAX_RPM;
    }
    if (correction < -STEER_MAX_RPM) {
        correction = -STEER_MAX_RPM;
    }
    return correction;
}