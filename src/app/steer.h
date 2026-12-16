#ifndef STEER_H
#define STEER_H

#include <stdbool.h>

// straight move
#define STEER_KP 1.0f // rpm of correction per 1 deg of error (tuned on robot)
#define STEER_MAX_RPM 20.0f // the correction is never bigger

// Turning in place by an angle
#define TURN_KP 1.2f // rpm per 1 deg of the remaining angle (tuned on robot)
#define TURN_MAX_RPM 60.0f // fast at the start, but below 250 deg/s of the gyro
#define TURN_MIN_RPM 40.0f // slower than this the wheels stop
#define TURN_TOL_DEG 2.0f // closer than this = done

// straight move
float steer_correction(float hold_deg, float now_deg);

// Turning in place by an angle
float turn_speed(float target_deg, float now_deg);
bool turn_done(float target_deg, float now_deg, bool left);

#endif /* STEER_H */