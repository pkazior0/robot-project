#ifndef MPU6050_H
#define MPU6050_H

#include <stdbool.h>
#include <stdint.h>

bool mpu6050_init(void);
bool mpu6050_read_gyro_z(int16_t *gz);

#endif /* MPU6050_H */