/*============================================================================
 *  system_stm32f407.c  -  early core setup (runs before .data/.bss init)
 *  Do NOT use initialised globals here: .data is not copied yet.
 *===========================================================================*/
#include "system.h"

#ifndef HSI_VALUE
#define HSI_VALUE 16000000U
#endif

#define SCB_CPACR   (*(volatile uint32_t *)0xE000ED88UL)
#define SCB_VTOR    (*(volatile uint32_t *)0xE000ED08UL)
#define FLASH_BASE_ADDR  0x08000000UL

/* Lives in .bss: valid only after SystemCoreClockUpdate() is called from main */
uint32_t SystemCoreClock;

void SystemInit(void)
{
#if defined(__ARM_FP)
    /* Full access to CP10 and CP11 (single-precision FPU) */
    SCB_CPACR |= (0xFUL << 20);
    __asm volatile ("dsb\n\tisb" ::: "memory");
#endif

    /* Vector table at start of Flash */
    SCB_VTOR = FLASH_BASE_ADDR;
}

void SystemCoreClockUpdate(void)
{
    /* No PLL configured: core runs from the 16 MHz HSI after reset */
    SystemCoreClock = HSI_VALUE;
}
