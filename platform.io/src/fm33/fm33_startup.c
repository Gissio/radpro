/*
 * Rad Pro
 * FM33 startup code
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if defined(FM33)

#include <stdbool.h>
#include <stdint.h>

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;

int main(void);

void Reset_Handler(void);

void Default_Handler(void)
{
    while (true)
        ;
}

#define WEAK_HANDLER __attribute__((weak, alias("Default_Handler")))

void NMI_Handler(void) WEAK_HANDLER;
void HardFault_Handler(void) WEAK_HANDLER;
void SVC_Handler(void) WEAK_HANDLER;
void PendSV_Handler(void) WEAK_HANDLER;
void SysTick_Handler(void) WEAK_HANDLER;
void WWDT_IRQHandler(void) WEAK_HANDLER;
void SVD_IRQHandler(void) WEAK_HANDLER;
void RTC_IRQHandler(void) WEAK_HANDLER;
void FLASH_IRQHandler(void) WEAK_HANDLER;
void LFDET_IRQHandler(void) WEAK_HANDLER;
void ADC_IRQHandler(void) WEAK_HANDLER;
void IWDT_IRQHandler(void) WEAK_HANDLER;
void SPI1_IRQHandler(void) WEAK_HANDLER;
void SPI2_IRQHandler(void) WEAK_HANDLER;
void LCD_IRQHandler(void) WEAK_HANDLER;
void UART0_IRQHandler(void) WEAK_HANDLER;
void UART1_IRQHandler(void) WEAK_HANDLER;
void UART4_IRQHandler(void) WEAK_HANDLER;
void UART5_IRQHandler(void) WEAK_HANDLER;
void HFDET_IRQHandler(void) WEAK_HANDLER;
void U7816_IRQHandler(void) WEAK_HANDLER;
void LPUART1_IRQHandler(void) WEAK_HANDLER;
void I2C_IRQHandler(void) WEAK_HANDLER;
void USB_IRQHandler(void) WEAK_HANDLER;
void AES_IRQHandler(void) WEAK_HANDLER;
void LPTIM_IRQHandler(void) WEAK_HANDLER;
void DMA_IRQHandler(void) WEAK_HANDLER;
void WKUP_IRQHandler(void) WEAK_HANDLER;
void OPAx_IRQHandler(void) WEAK_HANDLER;
void BSTIM_IRQHandler(void) WEAK_HANDLER;
void COMPx_IRQHandler(void) WEAK_HANDLER;
void GPTIM0_IRQHandler(void) WEAK_HANDLER;
void GPTIM1_IRQHandler(void) WEAK_HANDLER;
void ATIM_IRQHandler(void) WEAK_HANDLER;
void VREF_IRQHandler(void) WEAK_HANDLER;
void GPIO_IRQHandler(void) WEAK_HANDLER;
void LPUART0_IRQHandler(void) WEAK_HANDLER;

// Vector table (IRQ numbers as in fm33lc0xx.h)
__attribute__((section(".isr_vector"), used)) void (*const vectors[])(void) = {
    (void (*)(void))&_estack,
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    SVC_Handler,
    0,
    0,
    PendSV_Handler,
    SysTick_Handler,
    WWDT_IRQHandler,    // 0
    SVD_IRQHandler,     // 1
    RTC_IRQHandler,     // 2
    FLASH_IRQHandler,   // 3
    LFDET_IRQHandler,   // 4
    ADC_IRQHandler,     // 5
    IWDT_IRQHandler,    // 6
    SPI1_IRQHandler,    // 7
    SPI2_IRQHandler,    // 8
    LCD_IRQHandler,     // 9
    UART0_IRQHandler,   // 10
    UART1_IRQHandler,   // 11
    UART4_IRQHandler,   // 12
    UART5_IRQHandler,   // 13
    HFDET_IRQHandler,   // 14
    U7816_IRQHandler,   // 15
    LPUART1_IRQHandler, // 16
    I2C_IRQHandler,     // 17
    USB_IRQHandler,     // 18
    AES_IRQHandler,     // 19
    LPTIM_IRQHandler,   // 20
    DMA_IRQHandler,     // 21
    WKUP_IRQHandler,    // 22
    OPAx_IRQHandler,    // 23
    BSTIM_IRQHandler,   // 24
    COMPx_IRQHandler,   // 25
    GPTIM0_IRQHandler,  // 26
    GPTIM1_IRQHandler,  // 27
    ATIM_IRQHandler,    // 28
    VREF_IRQHandler,    // 29
    GPIO_IRQHandler,    // 30
    LPUART0_IRQHandler, // 31
};

void Reset_Handler(void)
{
    // Copy .data from flash, clear .bss
    uint32_t *src = &_sidata;
    for (uint32_t *dst = &_sdata; dst < &_edata;)
        *dst++ = *src++;

    for (uint32_t *dst = &_sbss; dst < &_ebss;)
        *dst++ = 0;

    main();

    while (true)
        ;
}

#endif
