#include "encoder.h"
#include "systick.h"

// Shared with the interrupt -> volatile
static volatile uint16_t s_start_capture_l = 0U;
static volatile uint32_t s_pulse_count_l = 0U;
static volatile uint32_t s_period3_l = 0U;
static volatile uint32_t s_last_edge_ms_l = 0U;

// RIGHT encoder (PC9, TIM3_CH4)
static volatile uint16_t s_start_capture_r = 0U;
static volatile uint32_t s_pulse_count_r = 0U;
static volatile uint32_t s_period3_r = 0U;
static volatile uint32_t s_last_edge_ms_r = 0U;

void encoder_init(void)
{
    // TIM3 clock on
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM3EN;
    while ((RCC->APB1ENR1 & RCC_APB1ENR1_TIM3EN) == 0U) { }

    // One tick = 10 us: 80 MHz / (799 + 1) = 100 kHz
    // Counter 0..65535
    // common for both channels
    TIM3->PSC = 799U;
    TIM3->ARR = 65535U;

    // CC3/4 channel is configured as input, IC3/4 is mapped on TI3/4
    TIM3->CCMR2 |= TIM_CCMR2_CC3S_0 | TIM_CCMR2_CC4S_0;
    // Filter: ignore very short spikes on the pin
    TIM3->CCMR2 |= TIM_CCMR2_IC3F | TIM_CCMR2_IC4F;

    // Turn capture on rising edge
    TIM3->CCER |= TIM_CCER_CC3E | TIM_CCER_CC4E;

    // Interrupt on every captured pulse
    TIM3->DIER |= TIM_DIER_CC3IE | TIM_DIER_CC4IE;
    NVIC_EnableIRQ(TIM3_IRQn);

    // Start counting
    TIM3->CR1 |= TIM_CR1_CEN;
}

// One interrupt for both channels: check which one has fired
void TIM3_IRQHandler(void)
{
    // LEFT: rising edge on PC8
    if ((TIM3->SR & TIM_SR_CC3IF) != 0U) {
        uint16_t now = (uint16_t)TIM3->CCR3; // reading CCR3 clears CC3IF
        s_last_edge_ms_l = millis();

        s_pulse_count_l++;
        if (s_pulse_count_l >= 3U) {
            s_period3_l = (uint16_t)(now - s_start_capture_l);
            s_start_capture_l = now;
            s_pulse_count_l = 0U;
        }
    }

    // RIGHT: rising edge on PC9
    if ((TIM3->SR & TIM_SR_CC4IF) != 0U) {
        uint16_t now = (uint16_t)TIM3->CCR4; // reading CCR4 clears CC4IF
        s_last_edge_ms_r = millis();

        s_pulse_count_r++;
        if (s_pulse_count_r >= 3U) {
            s_period3_r = (uint16_t)(now - s_start_capture_r);
            s_start_capture_r = now;
            s_pulse_count_r = 0U;
        }
    }
}

// cppcheck-suppress staticFunction
uint32_t encoder_get_period(enc_id_t id)
{
    uint32_t period3;
    uint32_t last_edge_ms;

    // pick values of the selected encoder
    if (id == ENC_LEFT) {
        period3 = s_period3_l;
        last_edge_ms = s_last_edge_ms_l;
    } else {
        period3 = s_period3_r;
        last_edge_ms = s_last_edge_ms_r;
    }

    // 3 missing pulses = wheel stopped (limits 20..500 ms)
    uint32_t pulse_ms = period3 / 300U;
    uint32_t timeout_ms = 3U * pulse_ms;
    if (timeout_ms < 20U) {
        timeout_ms = 20U;
    }
    if (timeout_ms > 500U) {
        timeout_ms = 500U;
    }

    if ((millis() - last_edge_ms) > timeout_ms) {
        return 0U;
    }
    return period3;
}

uint32_t encoder_get_rpm(enc_id_t id)
{
    uint32_t period3 = encoder_get_period(id);
    if (period3 == 0U) {
        return 0U;
    }
    // 3 pulses = 3/20 of a revolution: rpm = 900000 / period3
    return 900000U / period3;
}