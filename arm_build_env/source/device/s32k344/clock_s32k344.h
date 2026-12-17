#ifndef CLOCK_S32K344_H
#define CLOCK_S32K344_H

#include <stdint.h>

typedef enum
{
    CLOCK_OK = 0,
    CLOCK_ERR_MC_ME,        /* FXOSC/PLL partition clock did not enable */
    CLOCK_ERR_FXOSC,        /* crystal oscillator did not stabilise     */
    CLOCK_ERR_PLL_LOCK,     /* PLL did not lock                         */
    CLOCK_ERR_DIV_UPDATE,   /* MC_CGM divider update did not complete   */
    CLOCK_ERR_SWITCH        /* MUX_0 did not switch to PLL_PHI0         */
} clock_status_t;

/* FXOSC (16 MHz crystal) -> PLL -> PHI0 = 160 MHz -> CORE_CLK.
 * On any error the core stays on FIRC (48 MHz). Uses no RAM variables,
 * so it may run from SystemInit() before .data/.bss are set up.            */
clock_status_t Clock_InitPll160MHz(void);

/* Current CORE_CLK in Hz, computed from the MC_CGM / PLL registers. */
uint32_t Clock_GetCoreClockHz(void);

#endif /* CLOCK_S32K344_H */
