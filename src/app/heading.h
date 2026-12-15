#ifndef HEADING_H
#define HEADING_H

#include <stdint.h>

// Robot heading from the gyro Z
// + angle = turned left, - angle = turned right

#define HEADING_LSB_PER_DPS 131.0f // MPU6050, range +-250 deg/s: 131 units = 1 deg/s

// heading struct
typedef struct {
    float bias; // gyro value when the robot stands still (raw units)
    float angle_deg; // heading since the last reset [deg]
    float cal_sum; // calibration: sum of samples
    uint32_t cal_count; // calibration: number of samples
} heading_t;

void heading_init(heading_t *h);
void heading_cal_add(heading_t *h, int16_t raw);
void heading_cal_finish(heading_t *h);
void heading_update(heading_t *h, int16_t raw, float dt);
float heading_get_deg(const heading_t *h);
void heading_reset(heading_t *h);

#endif /* HEADING_H */