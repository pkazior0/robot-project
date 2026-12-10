#include "motor.h"
#include "pins.h"

// ARR period
// CCR1/2 duty cycle
// CCMR1 capture/compare mode register
// 370 duty = min = 3,5V
// 900 duty = max = 5,9V

// TIM2 channel 1 and 2

void motor_init(void)
{
    // TIM2 clock on
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN;
    while ((RCC->APB1ENR1 & RCC_APB1ENR1_TIM2EN) == 0U) { }

    // Counter counts 0..3999 -> 4000 ticks per period
    // 80 MHz / 4000 = 20 kHz
    TIM2->PSC = MOTOR_PWM_PSC;
    TIM2->ARR = MOTOR_PWM_ARR;
    TIM2->CCR1 = 0U;

    // Channel 1 = PWM mode 1 = high if TIM2_CNT<TIM2_CCR1
    TIM2->CCMR1 |= TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1; // 0110

    // Capture/compare output 1 enable
    TIM2->CCER |= TIM_CCER_CC1E;

    // main output enable (break and dead-time register)
    TIM2->BDTR |= TIM_BDTR_MOE;

    // Start counting
    TIM2->CR1 |= TIM_CR1_CEN;

    // CH2 = PWM mode 1
    TIM2->CCMR1 |= TIM_CCMR1_OC2M_2 | TIM_CCMR1_OC2M_1;

    // CH2 starts with 0%
    TIM2->CCR2 = 0U;

    // CH2 = Capture/compare output 2 enable
    TIM2->CCER |= TIM_CCER_CC2E;
}

static void motor_set_duty(motor_id_t id, uint16_t duty_permille)
{
    // Limit: never more than 90 %
    if (duty_permille > MOTOR_DUTY_MAX) {
        duty_permille = MOTOR_DUTY_MAX;
    }

    // Permille -> CCR. 1000 permille = ARR + 1 = 4000 ticks
    uint32_t ccr = ((MOTOR_PWM_ARR + 1U) * duty_permille) / 1000U;

    // 3. Write to the right channel
    if (id == MOTOR_LEFT) {
        TIM2->CCR1 = ccr;
    } else {
        TIM2->CCR2 = ccr;
    }
}

static void motor_set_dir(motor_id_t id, motor_dir_t dir)
{
    if (id == MOTOR_LEFT) {
        // left motor: IN1 = PB0, IN2 = PB1
        if (dir == MOTOR_FWD) {
            GPIOB->BSRR = GPIO_BSRR_BS0 | GPIO_BSRR_BR1; // PB0 = 1, PB1 = 0
        } else if (dir == MOTOR_REV) {
            GPIOB->BSRR = GPIO_BSRR_BR0 | GPIO_BSRR_BS1; // PB0 = 0, PB1 = 1
        } else {
            GPIOB->BSRR = GPIO_BSRR_BR0 | GPIO_BSRR_BR1; // PB0 = 0, PB1 = 0
        }
    } else {
        // right motor: IN3 = PB4, IN4 = PB5
        if (dir == MOTOR_FWD) {
            GPIOB->BSRR = GPIO_BSRR_BS4 | GPIO_BSRR_BR5; // PB4 = 1, PB5 = 0
        } else if (dir == MOTOR_REV) {
            GPIOB->BSRR = GPIO_BSRR_BR4 | GPIO_BSRR_BS5; // PB4 = 0, PB5 = 1
        } else {
            GPIOB->BSRR = GPIO_BSRR_BR4 | GPIO_BSRR_BR5; // PB4 = 0, PB5 = 0
        }
    }
}

void motor_set(motor_id_t id, motor_dir_t dir, uint16_t duty_permille)
{
    // PWM off: bridge never switches direction under voltage
    motor_set_duty(id, 0U);

    // New direction
    motor_set_dir(id, dir);

    // New PWM (STOP keeps 0 -> coast)
    if (dir != MOTOR_STOP) {
        motor_set_duty(id, duty_permille);
    }
}