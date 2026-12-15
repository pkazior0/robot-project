#include "ultrasonic.h"

#define TRIG_US 10U // trigger pulse 10us
#define PERIOD_MS 60U // time between measurements (HC-SR04: at least 60 ms)
#define MAX_AGE_MS 200U // older -> ULTRA_NO_DATA
#define US_PER_CM 58U // 343m/s sound: 1 cm there and back = 58 us

// Written in the interrupt, read in ultrasonic_update -> volatile
static volatile uint16_t s_rise = 0U; // timer value at the rising edge of ECHO
static volatile uint32_t s_echo_us = 0U; // length of the last ECHO pulse
static volatile uint32_t s_new = 0U; // 1 = new ECHO pulse

static uint32_t s_distance_cm = ULTRA_NO_DATA;
static uint32_t s_last_echo_ms = 0U; // when the last good measurement came

void ultrasonic_init(void)
{
    // TIM1 clock on
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    while ((RCC->APB2ENR & RCC_APB2ENR_TIM1EN) == 0U) { }

    // Tick = 1 us: 80 MHz / (79 + 1) = 1 MHz. Counter 0..65535 (65 ms).
    TIM1->PSC = (SystemCoreClock / 1000000U) - 1U;
    TIM1->ARR = 65535U; // more than the longest echo time ca. 38 ms on no obstacle

    // Channel 1 = input from pin (PA8)
    TIM1->CCMR1 |= TIM_CCMR1_CC1S_0;

    // Capture on BOTH edges (CC1P = 1 and CC1NP = 1), capture on
    TIM1->CCER |= TIM_CCER_CC1P | TIM_CCER_CC1NP | TIM_CCER_CC1E;

    // Load PSC now, clear the flags set by it
    TIM1->EGR = TIM_EGR_UG;
    TIM1->SR = 0U;

    // Interrupt on capture. TIM1 has a separate interrupt for capture/compare.
    TIM1->DIER |= TIM_DIER_CC1IE;
    NVIC_EnableIRQ(TIM1_CC_IRQn);

    // Start counting
    TIM1->CR1 |= TIM_CR1_CEN;
}

// Runs on every edge of ECHO (rising and falling)
void TIM1_CC_IRQHandler(void)
{
    if ((TIM1->SR & TIM_SR_CC1IF) != 0U) { // status register and CC1 interrupt
        uint16_t now = (uint16_t)TIM1->CCR1; // reading CCR1 clears CC1IF

        if ((GPIOA->IDR & GPIO_IDR_ID8) != 0U) {
            s_rise = now; // pin is high now: this was the rising edge (echo starts)
        } else {
            s_echo_us = (uint16_t)(now - s_rise); // falling edge: echo ended
            s_new = 1U;
        }
    }
}

// 10 us high pulse on TRIG
static void trigger_pulse(void)
{
    GPIOB->BSRR |= GPIO_BSRR_BS10; // TRIG high
    uint16_t start = (uint16_t)TIM1->CNT;
    while ((uint16_t)(TIM1->CNT - start) < TRIG_US) { }
    GPIOB->BSRR |= GPIO_BSRR_BR10; // TRIG low
}

void ultrasonic_update(uint32_t now)
{
    static uint32_t last_trig = 0U;

    // new echo -> convert it to cm
    if (s_new != 0U) {
        s_new = 0U;
        s_distance_cm = s_echo_us / US_PER_CM;
        s_last_echo_ms = now;
    }

    // no good echo for too long: sensor not answering
    if ((now - s_last_echo_ms) > MAX_AGE_MS) {
        s_distance_cm = ULTRA_NO_DATA;
    }

    // time for the next measurement
    if ((now - last_trig) >= PERIOD_MS) {
        last_trig = now;
        trigger_pulse();
    }
}

uint32_t ultrasonic_get_cm(void)
{
    return s_distance_cm;
}