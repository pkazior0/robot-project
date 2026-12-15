#ifndef I2C_H
#define I2C_H

#include "stm32l476xx.h"
#include <stdbool.h>
#include <stdint.h>

// I2C master, 100 kHz, blocking with timeout
// SCL = PB8, SDA = PB9
// addr = 7-bit device address, e.g. 0x68 for MPU6050

void i2c_init(void);
bool i2c_write_reg(uint8_t addr, uint8_t reg, uint8_t value);
bool i2c_read_regs(uint8_t addr, uint8_t reg, uint8_t *buf, uint32_t len);

#endif /* I2C_H */