/*============================================================================
 *  startup_s32k344.c  -  C startup for NXP S32K344 (Cortex-M7, core CM7_0)
 *
 *  Boot sequence on S32K3:
 *   1. The boot ROM (SBAF) searches for the Image Vector Table (IVT) at
 *      0x00400000 and checks its marker 0x5AA55AA5.
 *   2. IVT gives the boot configuration (which cores start) and the address
 *      of the CM7_0 vector table.
 *   3. SBAF loads SP/PC from that vector table and jumps to Reset_Handler.
 *   4. Reset_Handler initialises ECC on DTCM and SRAM with 64-bit writes
 *      BEFORE any stack use, then runs the normal C start-up in Startup_C().
 *===========================================================================*/
#include <stdint.h>
#include "system.h"

/* ---- Symbols from linker/s32k3xx_flash.ld ------------------------------- */
extern uint32_t _estack;
extern uint32_t _sidata, _sdata, _edata;
extern uint32_t _sbss, _ebss;
extern const uint32_t g_vector_table_start;  /* address-of only */

extern int  main(void);
extern void __libc_init_array(void);

void Reset_Handler(void);
void Default_Handler(void);
void Startup_C(void);

/*============================================================================
 *  Image Vector Table  (section .boot_header -> 0x00400000)
 *===========================================================================*/
#define IVT_MARKER            0x5AA55AA5UL
#define IVT_BOOT_CM7_0_ENABLE (1UL << 0)

typedef struct
{
    uint32_t marker;            /* 0x00  0x5AA55AA5                          */
    uint32_t boot_config;       /* 0x04  bit0: start CM7_0                   */
    uint32_t reserved0;         /* 0x08                                      */
    uint32_t cm7_0_start;       /* 0x0C  CM7_0 vector table address          */
    uint32_t reserved1;         /* 0x10                                      */
    uint32_t cm7_1_start;       /* 0x14  CM7_1 (unused on S32K344)           */
    uint32_t reserved2;         /* 0x18                                      */
    uint32_t cm7_2_start;       /* 0x1C  CM7_2 (unused on S32K344)           */
    uint32_t reserved3;         /* 0x20                                      */
    uint32_t xrdc_config;       /* 0x24  XRDC config pointer (0 = none)      */
    uint32_t lc_config;         /* 0x28  life-cycle config pointer (0 = none)*/
    uint32_t reserved4[53];     /* 0x2C..0xFF  keep zero                     */
} ivt_t;

__attribute__((section(".boot_header"), used))
const ivt_t g_ivt =
{
    .marker      = IVT_MARKER,
    .boot_config = IVT_BOOT_CM7_0_ENABLE,
    .cm7_0_start = (uint32_t)&g_vector_table_start,
};

/*============================================================================
 *  Exception / interrupt vector table  (section .isr_vector)
 *===========================================================================*/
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

/* Add device IRQ handlers here (numbers from the S32K3 reference manual,
 * "Interrupt assignments"):   [16 + IRQn] = MyIrq_Handler,                */

typedef void (*vector_t)(void);

#define S32K344_IRQ_COUNT  240U   /* 16 + 240 = 256 entries = 1 KiB */

__attribute__((section(".isr_vector"), used))
const vector_t g_vector_table[16U + S32K344_IRQ_COUNT] =
{
    (vector_t)(uintptr_t)&_estack, /*  0: initial stack pointer (DTCM top) */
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
    /* device IRQs: 0 = unused */
};

/*============================================================================
 *  Reset_Handler  -  naked: no C prologue, so nothing touches the stack
 *  until RAM ECC is initialised.
 *===========================================================================*/
__attribute__((naked, noreturn))
void Reset_Handler(void)
{
    __asm volatile (
        "cpsid  i                       \n"
        "movs   r2, #0                  \n"
        "movs   r3, #0                  \n"

        /* --- DTCM: 64-bit writes initialise the ECC check bits --------- */
        "ldr    r0, =__DTCM_START       \n"
        "ldr    r1, =__DTCM_END         \n"
        "1:                             \n"
        "cmp    r0, r1                  \n"
        "bhs    2f                      \n"
        "strd   r2, r3, [r0], #8        \n"
        "b      1b                      \n"
        "2:                             \n"

        /* --- System SRAM ----------------------------------------------- */
        "ldr    r0, =__SRAM_START       \n"
        "ldr    r1, =__SRAM_END         \n"
        "3:                             \n"
        "cmp    r0, r1                  \n"
        "bhs    4f                      \n"
        "strd   r2, r3, [r0], #8        \n"
        "b      3b                      \n"
        "4:                             \n"

        "ldr    sp, =_estack            \n"
        "dsb                            \n"
        "isb                            \n"
        "bl     Startup_C               \n"
        "b      .                       \n"
        ".ltorg                         \n"
    );
}

/*============================================================================
 *  Startup_C  -  normal C runtime start (RAM is ECC-clean from here on)
 *===========================================================================*/
void Startup_C(void)
{
    uint32_t *src;
    uint32_t *dst;

    /* Watchdog off, FPU on, VTOR -> our table */
    SystemInit();

    /* Copy initialised data from Flash to DTCM */
    src = &_sidata;
    for (dst = &_sdata; dst < &_edata; )
    {
        *dst++ = *src++;
    }

    /* .bss is already zero after the ECC init, cleared again for clarity */
    for (dst = &_sbss; dst < &_ebss; )
    {
        *dst++ = 0U;
    }

    __libc_init_array();

    __asm volatile ("cpsie i" ::: "memory");

    (void)main();

    for (;;) { /* main must not return */ }
}

void Default_Handler(void)
{
    for (;;) { /* unexpected interrupt - attach debugger here */ }
}
