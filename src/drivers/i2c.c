#include "i2c.h"
#include "systick.h"

#define I2C_TIMEOUT_MS 10U

// 100 kHz with a 16 MHz I2C clock (HSI16), from embedcalc.com I2C timing calculator:
// PRESC = 1 (125 ns), SCLDEL = 9 (1.25 us), SDADEL = 4 (0.5 us),
// SCLH = 31 (4.0 us), SCLL = 47 (6.0 us)
#define I2C_TIMING_100KHZ 0x10941F2F

// START -> address + (R/W) -> data -> STOP
// CR2 is managing all I2C transmision details

void i2c_init(void)
{
    // I2C1 clock on (APB1)
    RCC->APB1ENR1 |= RCC_APB1ENR1_I2C1EN;
    while ((RCC->APB1ENR1 & RCC_APB1ENR1_I2C1EN) == 0U) { }

    // I2C1 clock source = HSI16 (I2C1SEL = 10): 16 MHz
    RCC->CCIPR &= ~RCC_CCIPR_I2C1SEL;
    RCC->CCIPR |= RCC_CCIPR_I2C1SEL_1;

    // Peripheral off while it is configured
    I2C1->CR1 &= ~I2C_CR1_PE;

    // Bus speed
    I2C1->TIMINGR = I2C_TIMING_100KHZ;

    // Peripheral on
    I2C1->CR1 |= I2C_CR1_PE;
}

// Something went wrong: stop the transfer, clear the flags, restart the peripheral
static void i2c_recover(void)
{
    I2C1->CR2 |= I2C_CR2_STOP;
    I2C1->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF;

    // turning PE off and on resets the I2C state machine
    I2C1->CR1 &= ~I2C_CR1_PE;
    while ((I2C1->CR1 & I2C_CR1_PE) != 0U) { }
    I2C1->CR1 |= I2C_CR1_PE;
}

// Wait until a flag in ISR is set. false = NACK (device did not answer) or timeout.
static bool wait_flag(uint32_t flag)
{
    uint32_t start = millis();

    while ((I2C1->ISR & flag) == 0U) {
        if ((I2C1->ISR & I2C_ISR_NACKF) != 0U) {
            return false; // the device said "no" (or is not there)
        }
        if ((millis() - start) > I2C_TIMEOUT_MS) {
            return false; // nothing happened for too long
        }
    }
    return true;
}

// single byte write
bool i2c_write_reg(uint8_t addr, uint8_t reg, uint8_t value)
{
    // START, address + write, 2 bytes (register, value), then STOP automatically
    // all is managed by CR2 register
    I2C1->CR2 = ((uint32_t)addr << 1) // 0 on 1st bit is write
        | (2U << I2C_CR2_NBYTES_Pos) | I2C_CR2_AUTOEND | I2C_CR2_START;

    // byte 1: register number
    if (!wait_flag(I2C_ISR_TXIS)) {
        i2c_recover();
        return false;
    }
    I2C1->TXDR = reg;

    // byte 2: value
    if (!wait_flag(I2C_ISR_TXIS)) {
        i2c_recover();
        return false;
    }
    I2C1->TXDR = value;

    // wait for the STOP, then clear its flag
    if (!wait_flag(I2C_ISR_STOPF)) {
        i2c_recover();
        return false;
    }
    I2C1->ICR = I2C_ICR_STOPCF;
    return true;
}

// Burst read sequence (multi byte read)
bool i2c_read_regs(uint8_t addr, uint8_t reg, uint8_t *buf, uint32_t len)
{
    // START, address + write, 1 byte (register), no stop yet
    I2C1->CR2 = ((uint32_t)addr << 1) | (1U << I2C_CR2_NBYTES_Pos) | I2C_CR2_START;

    if (!wait_flag(I2C_ISR_TXIS)) {
        i2c_recover();
        return false;
    }
    I2C1->TXDR = reg;

    // TC = "transfer complete": the byte was sent
    if (!wait_flag(I2C_ISR_TC)) {
        i2c_recover();
        return false;
    }

    // repeated START, address + read, len bytes, then STOP automatically
    I2C1->CR2 = ((uint32_t)addr << 1) | I2C_CR2_RD_WRN | (len << I2C_CR2_NBYTES_Pos)
        | I2C_CR2_AUTOEND | I2C_CR2_START;

    for (uint32_t i = 0U; i < len; i++) {
        if (!wait_flag(I2C_ISR_RXNE)) {
            i2c_recover();
            return false;
        }
        buf[i] = (uint8_t)I2C1->RXDR;
    }

    if (!wait_flag(I2C_ISR_STOPF)) {
        i2c_recover();
        return false;
    }
    I2C1->ICR = I2C_ICR_STOPCF;
    return true;
}