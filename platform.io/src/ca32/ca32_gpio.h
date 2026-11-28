/* Rad Pro CA32 GPIO. License: MIT */

#ifndef CA32_GPIO_H
#define CA32_GPIO_H

#include <stdbool.h>

#define CA32_CORE_CLOCK_HZ 16000000U

enum
{
    CA32_GPIO_A,
    CA32_GPIO_B,
    CA32_GPIO_C,
};

void ca32GpioOutput(unsigned port, unsigned pin, bool initialHigh);
typedef enum
{
    CA32_GPIO_PULL_DOWN = 1U << 6,
    CA32_GPIO_PULL_UP = 1U << 7,
} CA32GpioPull;

void ca32GpioInput(unsigned port, unsigned pin, CA32GpioPull pull);
void ca32GpioAlternate(unsigned port, unsigned pin, unsigned function);
void ca32GpioAnalog(unsigned port, unsigned pin, unsigned function);
void ca32GpioWrite(unsigned port, unsigned pin, bool high);
bool ca32GpioRead(unsigned port, unsigned pin);

#endif
