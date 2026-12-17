/*============================================================================
 *  startup_stm32f407.c  -  C-only startup for STM32F407 (Cortex-M4F)
 *  - vector table (placed in .isr_vector by the linker script)
 *  - Reset_Handler: SystemInit, copy .data, zero .bss, C++/ctor init, main()
 *===========================================================================*/
#include <stdint.h>
#include "system.h"

/* Symbols from the linker script */
extern uint32_t _estack;
extern uint32_t _sidata, _sdata, _edata;
extern uint32_t _sbss, _ebss;

extern int  main(void);
extern void __libc_init_array(void);

void Reset_Handler(void);
void Default_Handler(void);

/* Weak aliases: define a function with the same name to override */
#define WEAK_ALIAS __attribute__((weak, alias("Default_Handler")))

void NMI_Handler(void)        WEAK_ALIAS;
void HardFault_Handler(void)  WEAK_ALIAS;
void MemManage_Handler(void)  WEAK_ALIAS;
void BusFault_Handler(void)   WEAK_ALIAS;
void UsageFault_Handler(void) WEAK_ALIAS;
void SVC_Handler(void)        WEAK_ALIAS;
void DebugMon_Handler(void)   WEAK_ALIAS;
void PendSV_Handler(void)     WEAK_ALIAS;
void SysTick_Handler(void)    WEAK_ALIAS;

/* A few device IRQs - extend from the reference manual vector table */
void WWDG_IRQHandler(void)    WEAK_ALIAS;
void PVD_IRQHandler(void)     WEAK_ALIAS;
void EXTI0_IRQHandler(void)   WEAK_ALIAS;
void USART2_IRQHandler(void)  WEAK_ALIAS;

typedef void (*vector_t)(void);

#define STM32F4_IRQ_COUNT  82U

__attribute__((section(".isr_vector"), used))
const vector_t g_vector_table[16U + STM32F4_IRQ_COUNT] =
{
    (vector_t)(uintptr_t)&_estack, /*  0: initial stack pointer */
    Reset_Handler,                 /*  1 */
    NMI_Handler,                   /*  2 */
    HardFault_Handler,             /*  3 */
    MemManage_Handler,             /*  4 */
    BusFault_Handler,              /*  5 */
    UsageFault_Handler,            /*  6 */
    0, 0, 0, 0,                    /*  7-10 reserved */
    SVC_Handler,                   /* 11 */
    DebugMon_Handler,              /* 12 */
    0,                             /* 13 reserved */
    PendSV_Handler,                /* 14 */
    SysTick_Handler,               /* 15 */

    /* External interrupts (IRQ n -> index 16 + n) */
    [16 + 0]  = WWDG_IRQHandler,
    [16 + 1]  = PVD_IRQHandler,
    [16 + 6]  = EXTI0_IRQHandler,
    [16 + 38] = USART2_IRQHandler,
    /* unlisted entries are 0 */
};

void Reset_Handler(void)
{
    uint32_t *src;
    uint32_t *dst;

    /* FPU must be on before any compiler-generated float instruction */
    SystemInit();

    /* Copy initialised data from Flash to RAM */
    src = &_sidata;
    for (dst = &_sdata; dst < &_edata; )
    {
        *dst++ = *src++;
    }

    /* Zero-fill .bss */
    for (dst = &_sbss; dst < &_ebss; )
    {
        *dst++ = 0U;
    }

    /* Run static constructors / init_array */
    __libc_init_array();

    (void)main();

    for (;;) { /* main must not return */ }
}

void Default_Handler(void)
{
    for (;;) { /* unexpected interrupt - attach debugger here */ }
}
