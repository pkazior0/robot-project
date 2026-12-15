#ifndef STEER_H
#define STEER_H

#define STEER_KP 2.0f // rpm of correction per 1 deg of error (need tuning)
#define STEER_MAX_RPM 20.0f // the correction is never bigger

float steer_correction(float hold_deg, float now_deg);

#endif /* STEER_H */