/*
 * Rad Pro
 * FM33 ADC
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(FM33)

#include "../fm33/device.h"
#include "../peripherals/adc.h"

#define PWR_BAT_SAMPLE_NUM 16
#define VREF_SAMPLE_NUM 16

// Typical calibration value (1.2 V at VDDA = 3 V)
#define ADC_VREF_CAL_DEFAULT 1638

static uint32_t convertADC(uint32_t channel, uint32_t sampleNum)
{
    // Single conversion of one channel per start
    ADC->CR = 0;
    ADC->CHER = channel;
    ADC->CR = ADC_CR_ADEN;

    uint32_t value = 0;
    for (uint32_t i = 0; i < sampleNum; i++)
    {
        ADC->ISR = ADC_ISR_EOC;
        set_bits(ADC->CR, ADC_CR_START);
        wait_until_bits_set(ADC->ISR, ADC_ISR_EOC);
        value += ADC->DR;
    }

    ADC->CR = 0;

    return value;
}

void initADC(void)
{
    // ADC clock: RCHF / 1 = 8 MHz
    set_bits(RCC->PCLKCR2, RCC_PCLKCR2_ADC);
    modify_bits(RCC->OPCCR2,
                RCC_OPCCR2_ADCPRSC_Msk | RCC_OPCCR2_ADCCKS_Msk | RCC_OPCCR2_ADCCKE,
                RCC_OPCCR2_ADCCKS_RCHF | RCC_OPCCR2_ADCCKE);

    gpio_setup_analog(PWR_BAT_PORT, PWR_BAT_PIN);

    // Slow channels (ADC_IN9, VREF): 256 cycles = 32 us
    modify_bits(ADC->SMTR, ADC_SMTR_SMTS2_Msk, ADC_SMTR_SMTS2_256);

    // The 1.2 V reference needs its buffer for the ADC, and 2 ms to settle:
    // it stays on while awake
    set_bits(VREF->CR, VREF_CR_VREF_EN);
    set_bits(VREF->BUFCR, VREF_BUFCR_VREFBUFFER_EN);
}

float readBatteryVoltage(void)
{
    uint32_t vref = convertADC(ADC_CHER_REFCH, VREF_SAMPLE_NUM);
    uint32_t battery = convertADC(ADC_CHER_ECH(PWR_BAT_CHANNEL), PWR_BAT_SAMPLE_NUM);

    // Lower half: calibration value, upper half: its complement
    uint32_t calibration = ADC_VREF_CAL;
    uint32_t vrefCal = calibration & 0xffff;
    if ((vrefCal ^ (calibration >> 16)) != 0xffff)
        vrefCal = ADC_VREF_CAL_DEFAULT;

    if (!vref)
        return 0.0F;

    float value = (ADC_VREF_CAL_VOLTAGE / ADC_VALUE_MAX * PWR_BAT_SCALE_FACTOR * VREF_SAMPLE_NUM / PWR_BAT_SAMPLE_NUM);
    value *= (float)vrefCal;
    value *= (float)battery;
    value /= (float)vref;

    return value;
}

#endif
