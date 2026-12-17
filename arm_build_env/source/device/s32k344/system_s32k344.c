/*============================================================================
 *  system_s32k344.c  -  early core / device setup for S32K344
 *  Runs from Startup_C() before .data is copied: do not rely on
 *  initialised globals here.
 *===========================================================================*/
#include "system.h"
#include "clock_s32k344.h"

#define REG32(addr)   (*(volatile uint32_t *)(addr))

/* Cortex-M7 System Control Block */
#define SCB_VTOR      REG32(0xE000ED08UL)
#define SCB_CPACR     REG32(0xE000ED88UL)

/* Software Watchdog SWT_0 (may be enabled out of reset) */
#define SWT_0_BASE    0x40270000UL
#define SWT_CR        REG32(SWT_0_BASE + 0x00UL)
#define SWT_SR        REG32(SWT_0_BASE + 0x10UL)
#define SWT_CR_WEN    (1UL << 0)
#define SWT_UNLOCK_1  0xC520UL
#define SWT_UNLOCK_2  0xD928UL

extern const uint32_t g_vector_table_start;

/* .bss: valid after SystemCoreClockUpdate() is called from main */
uint32_t SystemCoreClock;

static void Swt0_Disable(void)
{
    SWT_SR = SWT_UNLOCK_1;            /* unlock sequence (soft lock) */
    SWT_SR = SWT_UNLOCK_2;
    SWT_CR &= ~SWT_CR_WEN;
}

void SystemInit(void)
{
#ifndef KEEP_SWT0_ENABLED
    Swt0_Disable();
#endif

#if defined(__ARM_FP)
    /* Full access to CP10/CP11 (FPv5 single precision) */
    SCB_CPACR |= (0xFUL << 20);
    __asm volatile ("dsb\n\tisb" ::: "memory");
#endif

    /* SBAF already uses the IVT address; make it explicit for debuggers
     * that start at Reset_Handler without running the boot ROM. */
    SCB_VTOR = (uint32_t)&g_vector_table_start;

#if defined(S32K3_CLOCK_PLL_160MHZ)
    /* FXOSC -> PLL -> 160 MHz. On failure the core stays on FIRC 48 MHz;
     * SystemCoreClockUpdate() reads the real frequency back either way. */
    (void)Clock_InitPll160MHz();
#endif
}

void SystemCoreClockUpdate(void)
{
    /* Read back from MC_CGM/PLL: 160 MHz with PLL, 48 MHz on FIRC */
    SystemCoreClock = Clock_GetCoreClockHz();
}
