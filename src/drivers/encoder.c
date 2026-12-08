#include "encoder.h"
#include "systick.h"

// Shared with the interrupt -> volatile
static volatile uint16_t s_start_capture = 0U; // timer value at the start of 3 pulses
static volatile uint32_t s_pulse_count = 0U; // pulses since the start
static volatile uint32_t s_period3 = 0U; // time of last 3 pulses (ticks)
static volatile uint32_t s_last_edge_ms = 0U; // when the last pulse came (ms)

void encoder_init(void)
{
    // TIM3 clock on
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM3EN;
    while ((RCC->APB1ENR1 & RCC_APB1ENR1_TIM3EN) == 0U) { }

    // One tick = 10 us: 80 MHz / (799 + 1) = 100 kHz
    // Counter 0..65535
    TIM3->PSC = 799U;
    TIM3->ARR = 65535U;

    // CC3 channel is configured as input, IC3 is mapped on TI3
    TIM3->CCMR2 |= TIM_CCMR2_CC3S_0;
    // Filter: ignore very short spikes on the pin
    TIM3->CCMR2 |= TIM_CCMR2_IC3F;

    // Turn capture on rising edge
    TIM3->CCER |= TIM_CCER_CC3E;

    // Interrupt on every captured pulse
    TIM3->DIER |= TIM_DIER_CC3IE;
    NVIC_EnableIRQ(TIM3_IRQn);

    // Start counting
    TIM3->CR1 |= TIM_CR1_CEN;
}

// Runs automatically on every rising edge on PC8
void TIM3_IRQHandler(void)
{
    if ((TIM3->SR & TIM_SR_CC3IF) != 0U) {
        uint16_t now =
            (uint16_t)TIM3->CCR3; // variable casting on uint16_t gives correct value if (100-65000)
        s_last_edge_ms = millis();

        // every 3rd pulse: measure time since the start, then start again
        s_pulse_count++;
        if (s_pulse_count >= 3U) {
            s_period3 = (uint16_t)(now - s_start_capture);
            s_start_capture = now;
            s_pulse_count = 0U;
        }
    }
}

uint32_t encoder_get_period(void)
{
    uint32_t period3 = s_period3;

    // average time of one pulse in ms: period3 is 3 pulses in 10 us ticks
    // 3 pulses / 100 ticks per ms = 300
    uint32_t pulse_ms = period3 / 300U;

    // 3 missing pulses = wheel stopped
    uint32_t timeout_ms = 3U * pulse_ms;

    // limits: 20 ms, 500 ms
    if (timeout_ms < 20U) {
        timeout_ms = 20U;
    }
    if (timeout_ms > 500U) {
        timeout_ms = 500U;
    }

    if ((millis() - s_last_edge_ms) > timeout_ms) {
        return 0U;
    }
    return period3;
}

uint32_t encoder_get_rpm(void)
{
    uint32_t period3 = encoder_get_period();
    if (period3 == 0U) {
        return 0U;
    }
    // 3 pulses = 3/20 of a revolution: rpm = 3 * 300000 / period3
    return 900000U / period3;
}