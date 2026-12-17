/*============================================================================
 *  board_s32k344.c  -  S32K3X4EVB-T172: user RGB LED via SIUL2
 *      PTA29 = red, PTA30 = green, PTA31 = blue   (active high)
 *  Pick the pin with LED_PIN in make/input.mk (SIUL2 pin number:
 *  PTA n = n, PTB n = 32 + n, PTC n = 64 + n, ...).
 *===========================================================================*/
#include <stdint.h>
#include "board.h"

#ifndef LED_PIN
#define LED_PIN  30U                         /* PTA30 - green */
#endif

#define SIUL2_BASE       0x40290000UL

/* Multiplexed Signal Configuration Register, one 32-bit word per pin */
#define SIUL2_MSCR(n)    (*(volatile uint32_t *)(SIUL2_BASE + 0x0240UL + 4UL * (n)))
#define MSCR_OBE         (1UL << 21)         /* output buffer enable  */
#define MSCR_IBE         (1UL << 19)         /* input buffer enable   */
#define MSCR_SSS_GPIO    (0UL)               /* source signal 0 = GPIO */

/* GPIO Pad Data Out, one byte per pin. Inside each 32-bit word the byte
 * order is reversed (GPDO3 at +0 ... GPDO0 at +3), hence the "^ 3".        */
#define SIUL2_GPDO(n)    (*(volatile uint8_t *)(SIUL2_BASE + 0x1300UL + ((n) ^ 3UL)))

void Board_Init(void)
{
    /* GPIO function, output driver on, input on (so the pad can be read back) */
    SIUL2_MSCR(LED_PIN) = MSCR_OBE | MSCR_IBE | MSCR_SSS_GPIO;
    SIUL2_GPDO(LED_PIN) = 0U;                /* LED off */
}

void Board_LedToggle(void)
{
    SIUL2_GPDO(LED_PIN) ^= 1U;
}
