#include "encoder.h"
#include "systick.h"

// LEFT encoder (PC8, TIM3_CH3)
static volatile uint16_t s_last_capture_l = 0U; // timer value at previous pulse
static volatile uint32_t s_period_l = 0U; // time between last two pulses (ticks)
static volatile uint32_t s_last_edge_ms_l = 0U; // when the last pulse came (ms)

// RIGHT encoder (PC9, TIM3_CH4)
static volatile uint16_t s_last_capture_r = 0U;
static volatile uint32_t s_period_r = 0U;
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

    // pretend the last pulse is first after a stop
    s_last_edge_ms_l = millis() - 500U;
    s_last_edge_ms_r = millis() - 500U;
}

// One interrupt for both channels: check which one has fired
void TIM3_IRQHandler(void)
{
    // LEFT: rising edge on PC8
    if ((TIM3->SR & TIM_SR_CC3IF) != 0U) {
        uint16_t now = (uint16_t)TIM3->CCR3; // reading CCR3 clears CC3IF
        uint32_t now_ms = millis();

        // first pulse after start or after a stop: no valid previous pulse,
        // only remember this one as the reference
        if ((now_ms - s_last_edge_ms_l) <= 500U) {
            s_period_l = (uint16_t)(now - s_last_capture_l);
        }
        s_last_capture_l = now;
        s_last_edge_ms_l = now_ms;
    }

    // RIGHT: rising edge on PC9
    if ((TIM3->SR & TIM_SR_CC4IF) != 0U) {
        uint16_t now = (uint16_t)TIM3->CCR4; // reading CCR4 clears CC4IF
        uint32_t now_ms = millis();

        if ((now_ms - s_last_edge_ms_r) <= 500U) {
            s_period_r = (uint16_t)(now - s_last_capture_r);
        }
        s_last_capture_r = now;
        s_last_edge_ms_r = now_ms;
    }
}

uint32_t encoder_get_period(enc_id_t id)
{
    uint32_t period;
    uint32_t last_edge_ms;

    // pick values of the selected encoder
    if (id == ENC_LEFT) {
        period = s_period_l;
        last_edge_ms = s_last_edge_ms_l;
    } else {
        period = s_period_r;
        last_edge_ms = s_last_edge_ms_r;
    }

    // 3 missing pulses = wheel stopped (limits 20..500 ms)
    // period is in 10 us ticks / 100 = ms
    uint32_t pulse_ms = period / 100U;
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
    return period;
}

uint32_t encoder_get_rpm(enc_id_t id)
{
    uint32_t period = encoder_get_period(id);
    if (period == 0U) {
        return 0U;
    }
    // 1 pulse = 1/20 of a revolution, 1 tick = 10 us:
    // rpm = 60 / (20 * period * 0.00001) = 300000 / period
    return 300000U / period;
}