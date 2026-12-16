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

// turning robot
float turn_speed(float target_deg, float now_deg)
{
    // how long it is from setpoint
    float error = target_deg - now_deg;

    // P regulator: far = fast, close = slow
    float speed = TURN_KP * error;

    // max limit for gyro
    if (speed > TURN_MAX_RPM) {
        speed = TURN_MAX_RPM;
    }
    if (speed < -TURN_MAX_RPM) {
        speed = -TURN_MAX_RPM;
    }

    // min limit to not stop motors before setpoint
    if ((speed > 0.0f) && (speed < TURN_MIN_RPM)) {
        speed = TURN_MIN_RPM;
    }
    if ((speed < 0.0f) && (speed > -TURN_MIN_RPM)) {
        speed = -TURN_MIN_RPM;
    }
    return speed;
}

bool turn_done(float target_deg, float now_deg, bool left)
{
    float error = target_deg - now_deg; // how long it is from setpoint

    if (left) {
        return error < TURN_TOL_DEG;
    }
    return error > -TURN_TOL_DEG;
}