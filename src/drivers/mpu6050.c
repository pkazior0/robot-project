#include "mpu6050.h"
#include "i2c.h"

#define MPU_ADDR 0x68U // 7-bit long

// Register numbers (MPU-6000/6050 Register Map)
#define REG_PWR_MGMT_1 0x6BU // power: bit 6 = SLEEP
#define REG_GYRO_CONFIG 0x1BU // gyro parameters
#define REG_GYRO_ZOUT_H 0x47U // gyro Z out, high byte, gyro out is 2 bytes
#define REG_WHO_AM_I 0x75U // always 0x68 for MPU6050

bool mpu6050_init(void)
{
    uint8_t id = 0U;

    // Is the chip there? WHO_AM_I must be 0x68.
    if (!i2c_read_regs(MPU_ADDR, REG_WHO_AM_I, &id, 1U) || (id != 0x68U)) {
        return false;
    }

    // Wake up: Write 0 on PWR MGMT
    if (!i2c_write_reg(MPU_ADDR, REG_PWR_MGMT_1, 0x00U)) {
        return false;
    }

    // Gyro range +-250 deg/s = FS_SEL = 00
    return i2c_write_reg(MPU_ADDR, REG_GYRO_CONFIG, 0x00U);
}

bool mpu6050_read_gyro_z(int16_t *gz)
{
    uint8_t buf[2];

    if (!i2c_read_regs(MPU_ADDR, REG_GYRO_ZOUT_H, buf, 2U)) {
        return false;
    }

    // The sensor sends one 16-bit number as 2 bytes: high byte, then low byte.
    // Put them together: high * 256 + low  ->  0 .. 65535
    int32_t value = ((int32_t)buf[0] * 256) + buf[1];

    // The number can be negative (turning the other way)
    // Values above 32767 mean negative
    if (value > 32767) {
        value = value - 65536;
    }

    *gz = (int16_t)value;
    return true;
}