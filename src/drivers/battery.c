#include "battery.h"
#include "systick.h"

#define ADC_CHANNEL 9U // PA4 = ADC12_IN9 (means ADC 1 and 2)
#define ADC_MAX 4095U // 12-bit ADC: 0..4095
#define VDDA_MV 3350U // ADC reference measured = 3.35 V
#define DIVIDER 3U // 20k + 10k: VBAT = 3 * PA4
#define SAMPLES 16U // sample rate

void battery_init(void)
{
    // ADC clock on
    RCC->AHB2ENR |= RCC_AHB2ENR_ADCEN;
    while ((RCC->AHB2ENR & RCC_AHB2ENR_ADCEN) == 0U) { }

    // ADC clock mode: HCLK / 2 = 40 MHz (CKMODE = 10)
    ADC123_COMMON->CCR |= ADC_CCR_CKMODE_1;

    // Connect Port x analog to the ADC input (PA4)
    GPIOA->ASCR |= GPIO_ASCR_ASC4;

    // Wake up the ADC
    ADC1->CR &= ~ADC_CR_DEEPPWD;
    ADC1->CR |= ADC_CR_ADVREGEN;
    delay_ms(1U); // regulator start-up time

    // Calibration (ADC must be off)
    ADC1->CR &= ~ADC_CR_ADEN;
    ADC1->CR |= ADC_CR_ADCAL;
    while ((ADC1->CR & ADC_CR_ADCAL) != 0U) { }

    // Turn the ADC on and wait until it is ready
    ADC1->ISR = ADC_ISR_ADRDY; // clear the flag
    ADC1->CR |= ADC_CR_ADEN;
    while ((ADC1->ISR & ADC_ISR_ADRDY) == 0U) { }

    // One conversion, channel 9
    ADC1->SQR1 = (ADC_CHANNEL << ADC_SQR1_SQ1_Pos);

    // Long sampling time for channel 9 (111 = 640.5 ADC clocks)
    ADC1->SMPR1 |= ADC_SMPR1_SMP9;
}

// One conversion: start, wait, read the result (0..4095)
static uint32_t adc_read_raw(void)
{
    ADC1->CR |= ADC_CR_ADSTART;
    while ((ADC1->ISR & ADC_ISR_EOC) == 0U) { } // wait end of conversion
    return ADC1->DR; // reading DR clears EOC
}

// Give battery voltage in mV
uint32_t battery_read_mv(void)
{
    // average of 16 readings
    uint32_t sum = 0U;
    for (uint32_t i = 0U; i < SAMPLES; i++) {
        sum += adc_read_raw();
    }
    uint32_t raw = sum / SAMPLES;

    // 4095 = 3.3V, raw = pin_mv, system of equations
    // voltage divider gives 1/3 of battery voltage, so we multiply by 3
    uint32_t pin_mv = (raw * VDDA_MV) / ADC_MAX;
    return pin_mv * DIVIDER;
}