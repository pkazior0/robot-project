#include "heading.h"

void heading_init(heading_t *h)
{
    h->bias = 0.0f;
    h->angle_deg = 0.0f;
    h->cal_sum = 0.0f;
    h->cal_count = 0U;
}

void heading_cal_add(heading_t *h, int16_t raw)
{
    h->cal_sum += (float)raw;
    h->cal_count++;
}

void heading_cal_finish(heading_t *h)
{
    // bias = average of all samples taken while standing still
    if (h->cal_count > 0U) {
        h->bias = h->cal_sum / (float)h->cal_count;
    }
    h->angle_deg = 0.0f;
}

// removing bias, convert and adding speed * time
void heading_update(heading_t *h, int16_t raw, float dt)
{
    // remove the bias: what is left is the real rotation
    float rate_raw = (float)raw - h->bias;

    // raw units -> degrees per second
    float rate_dps = rate_raw / HEADING_LSB_PER_DPS;

    // angle = sum of (speed * time), like distance = speed * time
    h->angle_deg += rate_dps * dt;
}

float heading_get_deg(const heading_t *h)
{
    return h->angle_deg;
}

void heading_reset(heading_t *h)
{
    h->angle_deg = 0.0f;
}