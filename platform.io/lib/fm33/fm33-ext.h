/*
 * FM33LC0xx extensions
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 *
 * Register bit definitions follow the FM33LC0xx product manual V3.2.
 * Only what Rad Pro uses is defined here.
 */

#ifndef _FM33_EXT_H_
#define _FM33_EXT_H_

#include <stdbool.h>
#include <stdint.h>

#include "fm33.h"

// Factory data

// 96-bit unique ID
#define UID_BASE 0x1FFFFA10U

// ADC code of the 1.2 V reference at VDDA = 3 V (lower half), and its
// complement (upper half)
#define ADC_VREF_CAL (*(const volatile uint32_t *)0x1FFFFB08U)
#define ADC_VREF_CAL_VOLTAGE 3.0F

// RCC

#define RCC_RSTFR_NRSTN (1U << 11)
#define RCC_RSTFR_PORN (1U << 9)
#define RCC_RSTFR_SOFTN (1U << 5)
#define RCC_RSTFR_IWDTN (1U << 4)

#define RCC_SYSCLKCR_LSCATS (1U << 27)
#define RCC_SYSCLKCR_SLP_ENEXTI (1U << 25)
#define RCC_SYSCLKCR_APBPRES2_Msk (0b111U << 19)
#define RCC_SYSCLKCR_APBPRES1_Msk (0b111U << 16)
#define RCC_SYSCLKCR_AHBPRES_Msk (0b111U << 8)
#define RCC_SYSCLKCR_SYSCLKSEL_Msk (0b111U << 0)
#define RCC_SYSCLKCR_SYSCLKSEL_PLL (0b010U << 0)

#define RCC_PLLCR_DB_Pos 16
#define RCC_PLLCR_DB_Msk (0x7fU << RCC_PLLCR_DB_Pos)
#define RCC_PLLCR_LOCKED (1U << 7)
#define RCC_PLLCR_REFPRSC_Msk (0b111U << 4)
#define RCC_PLLCR_REFPRSC_DIV8 (0b011U << 4)
#define RCC_PLLCR_OSEL (1U << 3)
#define RCC_PLLCR_INSEL (1U << 1)
#define RCC_PLLCR_EN (1U << 0)

#define RCC_XTLFCR_EN_Msk (0xfU << 8)
#define RCC_XTLFCR_EN_ENABLE (0x5U << 8)
#define RCC_XTLFCR_IPW_Msk (0b111U << 0)

#define RCC_LSCLKSEL_XTLF 0xaaU

#define RCC_PCLKCR1_PAD (1U << 7)
#define RCC_PCLKCR1_ANAC (1U << 6)
#define RCC_PCLKCR1_IWDT (1U << 5)
#define RCC_PCLKCR1_PMU (1U << 3)
#define RCC_PCLKCR1_RTC (1U << 2)

#define RCC_PCLKCR2_ADC (1U << 8)
#define RCC_PCLKCR2_FLASH (1U << 5)

#define RCC_PCLKCR3_UART5 (1U << 13)
#define RCC_PCLKCR3_SPI1 (1U << 0)

#define RCC_PCLKCR4_ATIM (1U << 4)
#define RCC_PCLKCR4_GPTIM0 (1U << 2)
#define RCC_PCLKCR4_BSTIM (1U << 0)

#define RCC_OPCCR1_EXTICKE (1U << 31)
#define RCC_OPCCR1_ATCKE (1U << 15)
#define RCC_OPCCR1_ATCKS_Msk (0b11U << 6)

#define RCC_OPCCR2_ADCPRSC_Msk (0b111U << 24)
#define RCC_OPCCR2_FLASHCKE (1U << 22)
#define RCC_OPCCR2_ADCCKE (1U << 20)
#define RCC_OPCCR2_ADCCKS_Msk (0b11U << 16)
#define RCC_OPCCR2_ADCCKS_RCHF (0b01U << 16)
#define RCC_OPCCR2_BTCKE (1U << 4)
#define RCC_OPCCR2_BTCKS_Msk (0b11U << 0)

// FDET

#define FDET_ISR_LFDETO (1U << 8)

// PMU

#define PMU_CR_WKFSEL_Msk (0b11U << 10)
#define PMU_CR_SLPDP (1U << 9)
#define PMU_CR_PMOD_Msk (0b11U << 0)
#define PMU_CR_PMOD_SLEEP (0b10U << 0)

#define PMU_WKFR_Msk 0xffU

// Flash

#define FLASH_RDCR_WAIT_Msk (0b11U << 0)
#define FLASH_RDCR_WAIT_2 (0b10U << 0)

#define FLASH_PFCR_PRFTEN (1U << 0)

#define FLASH_EPCR_ERTYPE_Msk (0b11U << 8)
#define FLASH_EPCR_PREQ (1U << 1)
#define FLASH_EPCR_EREQ (1U << 0)

#define FLASH_ISR_AUTHERR (1U << 10)
#define FLASH_ISR_KEYERR (1U << 9)
#define FLASH_ISR_CKERR (1U << 8)
#define FLASH_ISR_PRD (1U << 1)
#define FLASH_ISR_ERD (1U << 0)
#define FLASH_ISR_ERRORS (FLASH_ISR_AUTHERR | FLASH_ISR_KEYERR | FLASH_ISR_CKERR)

#define FLASH_KEY_PROGRAM1 0xA5A5A5A5U
#define FLASH_KEY_PROGRAM2 0xF1F1F1F1U
#define FLASH_KEY_ERASE1 0x96969696U
#define FLASH_KEY_ERASE2 0xEAEAEAEAU
#define FLASH_ERASE_DATA 0x1234ABCDU

// IWDT

#define IWDT_SERV_KEY 0x12345A5AU

#define IWDT_CR_OVP_Msk (0b111U << 0)
#define IWDT_CR_OVP_1S (0b011U << 0)
#define IWDT_CR_OVP_4S (0b101U << 0)

// RTC

#define RTC_WER_KEY 0xACACACACU

#define RTC_IER_SEC_IE (1U << 3)
#define RTC_ISR_SEC_IF (1U << 3)

// GPIO

#define GPIO_FCR_INPUT 0b00U
#define GPIO_FCR_OUTPUT 0b01U
#define GPIO_FCR_DIGITAL 0b10U
#define GPIO_FCR_ANALOG 0b11U

// Port A EXTI line n selects one of PA(4n)...PA(4n + 3)
#define GPIO_EXTISEL_ASEL_Pos(line) (2 * (line))
#define GPIO_EXTISEL_ASEL_Msk(line) (0b11U << GPIO_EXTISEL_ASEL_Pos(line))
#define GPIO_EXTIEDS_Pos(line) (2 * (line))
#define GPIO_EXTIEDS_Msk(line) (0b11U << GPIO_EXTIEDS_Pos(line))
#define GPIO_EXTIEDS_RISING 0b00U
#define GPIO_EXTIEDS_DISABLED 0b11U

#define GPIO_PINWKEN_WKISEL (1U << 31)
#define GPIO_PINWKEN_SEL_Pos 8
#define GPIO_PINWKEN_EN_Pos 0

// COMP

#define COMP_CR_CMPO (1U << 8)
#define COMP_CR_VPSEL (1U << 3)
#define COMP_CR_VNSEL_VREF_DIV2 (0b11U << 1)
#define COMP_CR_CMPEN (1U << 0)

#define COMP_ICR_CMP2DF (1U << 9)
#define COMP_ICR_CMP2SEL_Msk (0b11U << 4)
#define COMP_ICR_CMP2SEL_RISING (0b01U << 4)
#define COMP_ICR_CMP2IE (1U << 1)

#define COMP_ISR_CMP2IF (1U << 1)

// OPA (OPA1 holds the comparators' reference buffer)

#define OPA_CR_BUFENB (1U << 31)

// VREF

#define VREF_CR_VREF_EN (1U << 0)
#define VREF_BUFCR_VREFBUFFER_EN (1U << 0)

// ADC

#define ADC_ISR_EOC (1U << 0)

#define ADC_CR_START (1U << 1)
#define ADC_CR_ADEN (1U << 0)

#define ADC_SMTR_SMTS2_Msk (0xfU << 4)
#define ADC_SMTR_SMTS2_256 (0b1011U << 4)

#define ADC_CHER_REFCH (1U << 17)
#define ADC_CHER_ECH(n) (1U << (n))

#define ADC_VALUE_MAX 4095

// Timers (ATIM, GPTIM, BSTIM32)

#define TIM_CR1_ARPE (1U << 7)
#define TIM_CR1_CEN (1U << 0)

#define TIM_EGR_UG (1U << 0)

#define TIM_ISR_UIF (1U << 0)

#define TIM_CCMR1_OC1M_PWM1 (0b110U << 4)
#define TIM_CCMR1_OC1PE (1U << 3)

#define TIM_CCER_CC1NE (1U << 2)
#define TIM_CCER_CC1E (1U << 0)

#define TIM_BDTR_MOE (1U << 15)

// SPI

#define SPI_CR1_MM (1U << 8)
#define SPI_CR1_BAUD_DIV2 (0b000U << 3)

#define SPI_CR2_TXO (1U << 3)
#define SPI_CR2_SPIEN (1U << 0)

#define SPI_ISR_BUSY (1U << 8)
#define SPI_ISR_TXBE (1U << 1)

// UART

#define UART_CSR_PDSEL_8BIT (0b01U << 6)
#define UART_CSR_RXEN (1U << 1)
#define UART_CSR_TXEN (1U << 0)

#define UART_IER_RXBF_IE (1U << 8)
#define UART_IER_TXBE_IE (1U << 1)

#define UART_ISR_OERR (1U << 16)
#define UART_ISR_RXBF (1U << 8)
#define UART_ISR_TXBE (1U << 1)
#define UART_ISR_TXSE (1U << 0)

// GPIO helpers

__STATIC_INLINE void gpio_set(GPIO_Type *port, uint32_t pin)
{
    port->DSET = (1U << pin);
}

__STATIC_INLINE void gpio_clear(GPIO_Type *port, uint32_t pin)
{
    port->DRST = (1U << pin);
}

__STATIC_INLINE void gpio_modify(GPIO_Type *port, uint32_t pin, bool value)
{
    if (value)
        gpio_set(port, pin);
    else
        gpio_clear(port, pin);
}

// DIN only follows a pin with INEN set
__STATIC_INLINE bool gpio_get(GPIO_Type *port, uint32_t pin)
{
    return (port->DIN >> pin) & 1;
}

__STATIC_INLINE void gpio_set_function(GPIO_Type *port, uint32_t pin, uint32_t function)
{
    modify_bits(port->FCR, 0b11U << (2 * pin), function << (2 * pin));
}

__STATIC_INLINE void gpio_setup_input(GPIO_Type *port, uint32_t pin, bool pullup)
{
    modify_bits(port->PUEN, 1U << pin, (uint32_t)pullup << pin);
    set_bits(port->INEN, 1U << pin);
    gpio_set_function(port, pin, GPIO_FCR_INPUT);
}

__STATIC_INLINE void gpio_setup_output(GPIO_Type *port, uint32_t pin)
{
    clear_bits(port->ODEN, 1U << pin);
    gpio_set_function(port, pin, GPIO_FCR_OUTPUT);
}

// dfs selects the second digital function of pins that have two
__STATIC_INLINE void gpio_setup_digital(GPIO_Type *port, uint32_t pin, bool dfs)
{
    modify_bits(port->DFS, 1U << pin, (uint32_t)dfs << pin);
    clear_bits(port->ODEN, 1U << pin);
    gpio_set_function(port, pin, GPIO_FCR_DIGITAL);
}

__STATIC_INLINE void gpio_setup_analog(GPIO_Type *port, uint32_t pin)
{
    clear_bits(port->PUEN, 1U << pin);
    clear_bits(port->INEN, 1U << pin);
    gpio_set_function(port, pin, GPIO_FCR_ANALOG);
}

// IWDT helpers

// The first service starts the IWDT, which cannot be stopped afterwards
__STATIC_INLINE void iwdt_reload(void)
{
    IWDT->SERV = IWDT_SERV_KEY;
}

// SPI helpers

__STATIC_INLINE void spi_send(SPI_Type *spi, uint32_t value)
{
    wait_until_bits_set(spi->ISR, SPI_ISR_TXBE);

    spi->TXBUF = value;
}

__STATIC_INLINE void spi_wait_while_busy(SPI_Type *spi)
{
    wait_until_bits_set(spi->ISR, SPI_ISR_TXBE);
    wait_until_bits_clear(spi->ISR, SPI_ISR_BUSY);
}

#endif
