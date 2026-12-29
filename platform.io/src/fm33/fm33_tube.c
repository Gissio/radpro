/*
 * Rad Pro
 * FM33 Geiger-Müller tube hardware
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 *
 * HV: the converter runs in bursts, as with the stock firmware, and after
 * each pulse. Pulses: COMP2 rising-edge interrupt, timestamped by BSTIM32 at
 * 1 MHz (16-bit wrap, as on STM32).
 */

#if defined(FM33)

#include "../fm33/device.h"
#include "../measurements/intervals.h"
#include "../peripherals/tube.h"
#include "../system/events.h"

static struct
{
    volatile bool enabled;

    uint32_t hvPhase;
    volatile uint32_t hvPulseTicks;

    volatile bool skipInterval;
    uint16_t previousTimerCount;
} tubeHardware;

void initTubeHardware(void)
{
    // HV converter shut down
    gpio_clear(TUBE_HV_PORT, TUBE_HV_PIN);
    gpio_setup_output(TUBE_HV_PORT, TUBE_HV_PIN);

    // Pulse timer: APB clock / 64 = 1 MHz, 16-bit wrap
    set_bits(RCC->PCLKCR4, RCC_PCLKCR4_BSTIM);
    modify_bits(RCC->OPCCR2, RCC_OPCCR2_BTCKS_Msk | RCC_OPCCR2_BTCKE, RCC_OPCCR2_BTCKE);
    TUBE_DET_TIMER->PSC = APB_FREQUENCY / PULSE_MEASUREMENT_FREQUENCY - 1;
    TUBE_DET_TIMER->ARR = 0xffff;
    TUBE_DET_TIMER->EGR = TIM_EGR_UG;
    TUBE_DET_TIMER->ISR = TIM_ISR_UIF;
    TUBE_DET_TIMER->CR1 = TIM_CR1_CEN;

    // Comparator: PA8 (positive input 1) against VREF / 2 = 0.6 V, which
    // needs the reference buffer in OPA1
    gpio_setup_analog(TUBE_DET_PORT, TUBE_DET_PIN);
    clear_bits(OPA1->CR, OPA_CR_BUFENB);
    TUBE_DET_COMP->CR = COMP_CR_VNSEL_VREF_DIV2 | COMP_CR_CMPEN;

    // Rising-edge interrupt, with the digital filter
    COMP->ISR = COMP_ISR_CMP2IF;
    modify_bits(COMP->ICR,
                COMP_ICR_CMP2DF | COMP_ICR_CMP2SEL_Msk | COMP_ICR_CMP2IE,
                COMP_ICR_CMP2DF | COMP_ICR_CMP2SEL_RISING | COMP_ICR_CMP2IE);

    NVIC_SetPriority(COMPx_IRQn, 0);
    NVIC_EnableIRQ(COMPx_IRQn);
}

void setTubeHVEnabled(bool value)
{
    tubeHardware.enabled = value;

    // The interval up to the next pulse is not valid
    tubeHardware.skipInterval = true;

    if (!value)
        gpio_clear(TUBE_HV_PORT, TUBE_HV_PIN);
}

void updateTubeHV(void)
{
}

void onTubeHVTick(void)
{
    if (!tubeHardware.enabled)
        return;

    tubeHardware.hvPhase++;
    if (tubeHardware.hvPhase >= TUBE_HV_PERIOD_TICKS)
        tubeHardware.hvPhase = 0;

    bool value = (tubeHardware.hvPhase < TUBE_HV_BURST_TICKS);
    if (tubeHardware.hvPulseTicks)
    {
        tubeHardware.hvPulseTicks--;
        value = true;
    }

    gpio_modify(TUBE_HV_PORT, TUBE_HV_PIN, value);
}

void skipTubePulseInterval(void)
{
    tubeHardware.skipInterval = true;
}

void COMPx_IRQHandler(void)
{
    COMP->ISR = COMP_ISR_CMP2IF;

    // Read and clear the overflow flag before sampling the counter, so a
    // wrap in between is caught by the next pulse
    uint32_t timerStatus = TUBE_DET_TIMER->ISR;
    TUBE_DET_TIMER->ISR = TIM_ISR_UIF;
    uint16_t timerCount = TUBE_DET_TIMER->CNT;

    tubePulseCount++;

    tubeRandomBits = (tubeRandomBits << TUBE_BITS_PER_PULSE) | (timerCount & TUBE_BITS_PER_PULSE_MASK);

    // Without a 16-bit timer wrap since the previous pulse, the interval is
    // valid. Flash operations delay this interrupt and its timestamp, so
    // they invalidate the interval as well.
    bool isValid = !(timerStatus & TIM_ISR_UIF) && !tubeHardware.skipInterval;
    uint16_t pulseInterval = timerCount - tubeHardware.previousTimerCount;
    if (isValid && (pulseInterval < tubeDeadTime))
        tubeDeadTime = pulseInterval;

    tubeHardware.skipInterval = false;
    tubeHardware.previousTimerCount = timerCount;

#if defined(APP_INTERVALS)
    onPulseInterval(pulseInterval, isValid);
#endif

    // Replenish the HV after each pulse
    if (tubeHardware.enabled)
    {
        tubeHardware.hvPulseTicks = TUBE_HV_PULSE_TICKS;
        gpio_set(TUBE_HV_PORT, TUBE_HV_PIN);
    }
}

bool readTubeDet(void)
{
    return get_bits(TUBE_DET_COMP->CR, COMP_CR_CMPO);
}

#endif
