/*============================================================================
 *  systick.c  -  1 ms time base using the Cortex-M SysTick timer
 *  (core peripheral: identical on every Cortex-M3/M4/M7 device)
 *===========================================================================*/
#include "systick.h"

#define SYST_CSR   (*(volatile uint32_t *)0xE000E010UL)  /* control/status */
#define SYST_RVR   (*(volatile uint32_t *)0xE000E014UL)  /* reload value   */
#define SYST_CVR   (*(volatile uint32_t *)0xE000E018UL)  /* current value  */

#define SYST_CSR_ENABLE     (1UL << 0)
#define SYST_CSR_TICKINT    (1UL << 1)
#define SYST_CSR_CLKSOURCE  (1UL << 2)   /* 1 = processor clock */

static volatile uint32_t s_ticks;

/* Overrides the weak alias in the startup file */
void SysTick_Handler(void);
void SysTick_Handler(void)
{
    s_ticks++;
}

void SysTick_Init1ms(uint32_t core_clock_hz)
{
    SYST_RVR = (core_clock_hz / 1000U) - 1U;
    SYST_CVR = 0U;
    SYST_CSR = SYST_CSR_CLKSOURCE | SYST_CSR_TICKINT | SYST_CSR_ENABLE;
}

uint32_t SysTick_GetTicks(void)
{
    return s_ticks;
}

void SysTick_DelayMs(uint32_t ms)
{
    const uint32_t start = s_ticks;
    while ((s_ticks - start) < ms)   /* wrap-safe unsigned subtraction */
    {
        __asm volatile ("wfi");
    }
}
