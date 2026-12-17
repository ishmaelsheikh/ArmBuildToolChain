/*============================================================================
 *  clock_s32k344.c  -  S32K344 clock tree: FXOSC -> PLL -> 160 MHz CORE_CLK
 *
 *  Register map and PLL settings follow the Apache NuttX S32K344EVB port
 *  (arch/arm/src/s32k3xx, boards/arm/s32k3xx/s32k344evb), which runs this
 *  board at 160 MHz from its 16 MHz crystal:
 *
 *      FXOSC 16 MHz / RDIV 4 = 4 MHz  x MFI 240 = VCO 960 MHz
 *      VCO / ODIV2 2 = 480 MHz  -> PHI0 / 3 = 160 MHz, PHI1 / 3 = 160 MHz
 *
 *  MUX_0 dividers (from PLL_PHI0 = 160 MHz):
 *      DC_0 CORE_CLK       /1  160 MHz
 *      DC_1 AIPS_PLAT_CLK  /2   80 MHz
 *      DC_2 AIPS_SLOW_CLK  /4   40 MHz
 *      DC_3 HSE_CLK        /2   80 MHz   (datasheet: HSE_CLK 80 MHz @ 160)
 *      DC_4 DCM_CLK        /4   40 MHz
 *      DC_5 LBIST_CLK      /4   40 MHz
 *      DC_6 QSPI_MEM_CLK   /1  160 MHz
 *
 *  Flash wait states: the S32K3xx datasheet requires RWSC = 4 for
 *  133..167 MHz. This code does NOT change them; like NuttX it relies on
 *  the reset value. If your part/boot setup needs it, program RWSC from
 *  RAM before Clock_InitPll160MHz() switches MUX_0.
 *===========================================================================*/
#include "clock_s32k344.h"

#ifndef FXOSC_VALUE
#define FXOSC_VALUE   16000000U      /* S32K3X4EVB crystal */
#endif
#ifndef FIRC_VALUE
#define FIRC_VALUE    48000000U
#endif

#define REG32(addr)   (*(volatile uint32_t *)(addr))

/* ---- MC_ME (partition clock gating) -------------------------------------- */
#define MC_ME_BASE              0x402DC000UL
#define MC_ME_CTL_KEY           REG32(MC_ME_BASE + 0x000UL)
#define MC_ME_PRTN1_PCONF       REG32(MC_ME_BASE + 0x300UL)
#define MC_ME_PRTN1_PUPD        REG32(MC_ME_BASE + 0x304UL)
#define MC_ME_PRTN1_COFB1_STAT  REG32(MC_ME_BASE + 0x314UL)
#define MC_ME_PRTN1_COFB1_CLKEN REG32(MC_ME_BASE + 0x334UL)
#define MC_ME_PCONF_PCE         (1UL << 0)
#define MC_ME_PUPD_PCUD         (1UL << 0)
#define MC_ME_COFB1_FXOSC       (1UL << 21)
#define MC_ME_COFB1_PLL         (1UL << 24)
#define MC_ME_KEY               0x5AF0UL
#define MC_ME_KEY_INV           0xA50FUL

/* ---- FXOSC --------------------------------------------------------------- */
#define FXOSC_BASE              0x402D4000UL
#define FXOSC_CTRL              REG32(FXOSC_BASE + 0x00UL)
#define FXOSC_STAT              REG32(FXOSC_BASE + 0x04UL)
#define FXOSC_CTRL_OSCON        (1UL << 0)
#define FXOSC_CTRL_GM_SEL(n)    (((uint32_t)(n) & 0x0FUL) << 4)
#define FXOSC_CTRL_EOCV(n)      (((uint32_t)(n) & 0xFFUL) << 16)
#define FXOSC_CTRL_COMP_EN      (1UL << 24)
#define FXOSC_CTRL_OSC_BYP      (1UL << 31)
#define FXOSC_STAT_OSC_STAT     (1UL << 31)

/* ---- PLL ----------------------------------------------------------------- */
#define PLL_BASE                0x402E0000UL
#define PLL_CR                  REG32(PLL_BASE + 0x00UL)
#define PLL_SR                  REG32(PLL_BASE + 0x04UL)
#define PLL_DV                  REG32(PLL_BASE + 0x08UL)
#define PLL_FM                  REG32(PLL_BASE + 0x0CUL)
#define PLL_FD                  REG32(PLL_BASE + 0x10UL)
#define PLL_ODIV0               REG32(PLL_BASE + 0x80UL)
#define PLL_ODIV1               REG32(PLL_BASE + 0x84UL)
#define PLL_CR_PLLPD            (1UL << 31)
#define PLL_SR_LOCK             (1UL << 2)
#define PLL_DV_MFI(n)           (((uint32_t)(n) & 0xFFUL) << 0)
#define PLL_DV_RDIV(n)          (((uint32_t)(n) & 0x07UL) << 12)
#define PLL_DV_ODIV2(n)         (((uint32_t)(n) & 0x3FUL) << 25)
#define PLL_DV_MFI_GET(v)       ((v) & 0xFFUL)
#define PLL_DV_RDIV_GET(v)      (((v) >> 12) & 0x07UL)
#define PLL_DV_ODIV2_GET(v)     (((v) >> 25) & 0x3FUL)
#define PLL_FM_SSCGBYP          (1UL << 30)
#define PLL_FD_SDMEN            (1UL << 30)
#define PLL_FD_SDM2             (1UL << 29)
#define PLL_ODIV_DE             (1UL << 31)
#define PLL_ODIV_DIV(n)         ((((uint32_t)(n) - 1UL) & 0x0FUL) << 16)
#define PLL_ODIV_DIV_GET(v)     ((((v) >> 16) & 0x0FUL) + 1UL)

/* ---- MC_CGM MUX_0 (core / bus clocks) ------------------------------------ */
#define MC_CGM_BASE             0x402D8000UL
#define CGM_MUX0_CSC            REG32(MC_CGM_BASE + 0x300UL)
#define CGM_MUX0_CSS            REG32(MC_CGM_BASE + 0x304UL)
#define CGM_MUX0_DC(n)          REG32(MC_CGM_BASE + 0x308UL + 4UL * (n))
#define CGM_MUX0_DIV_TRIG_CTRL  REG32(MC_CGM_BASE + 0x334UL)
#define CGM_MUX0_DIV_TRIG       REG32(MC_CGM_BASE + 0x338UL)
#define CGM_MUX0_DIV_UPD_STAT   REG32(MC_CGM_BASE + 0x33CUL)
#define CGM_CSC_CLK_SW          (1UL << 2)
#define CGM_CSC_SELCTL(n)       (((uint32_t)(n) & 0x0FUL) << 24)
#define CGM_CSS_SWIP            (1UL << 16)
#define CGM_CSS_SELSTAT_GET(v)  (((v) >> 24) & 0x0FUL)
#define CGM_DC_DE               (1UL << 31)
#define CGM_DC_DIV(n)           ((((uint32_t)(n) - 1UL) & 0x0FUL) << 16)
#define CGM_DC_DIV_GET(v)       ((((v) >> 16) & 0x0FUL) + 1UL)
#define CGM_DIV_TRIG_CTRL_TCTL  (1UL << 0)    /* common trigger update */
#define CGM_DIV_UPD_STAT_BUSY   (1UL << 0)

#define CGM_SRC_FIRC            0x0UL
#define CGM_SRC_FXOSC           0x2UL
#define CGM_SRC_PLL_PHI0        0x8UL

/* Poll budget: ~100k iterations is several ms even at 160 MHz */
#define CLOCK_TIMEOUT           100000UL

static int wait_set(volatile uint32_t *reg, uint32_t mask)
{
    for (uint32_t i = 0U; i < CLOCK_TIMEOUT; i++)
    {
        if ((*reg & mask) == mask) { return 1; }
    }
    return 0;
}

static int wait_clear(volatile uint32_t *reg, uint32_t mask)
{
    for (uint32_t i = 0U; i < CLOCK_TIMEOUT; i++)
    {
        if ((*reg & mask) == 0U) { return 1; }
    }
    return 0;
}

clock_status_t Clock_InitPll160MHz(void)
{
    /* 1. Gate on FXOSC and PLL module clocks (MC_ME partition 1) */
    MC_ME_PRTN1_COFB1_CLKEN |= (MC_ME_COFB1_FXOSC | MC_ME_COFB1_PLL);
    MC_ME_PRTN1_PCONF = MC_ME_PCONF_PCE;
    MC_ME_PRTN1_PUPD  = MC_ME_PUPD_PCUD;
    MC_ME_CTL_KEY = MC_ME_KEY;
    MC_ME_CTL_KEY = MC_ME_KEY_INV;
    if (!wait_set(&MC_ME_PRTN1_COFB1_STAT, MC_ME_COFB1_FXOSC | MC_ME_COFB1_PLL))
    {
        return CLOCK_ERR_MC_ME;
    }

    /* 2. Start the 16 MHz crystal oscillator (values as NuttX EVB port) */
    uint32_t ctrl = FXOSC_CTRL;
    ctrl &= ~(FXOSC_CTRL_OSC_BYP | FXOSC_CTRL_GM_SEL(0xFU) | FXOSC_CTRL_EOCV(0xFFU));
    ctrl |= FXOSC_CTRL_COMP_EN | FXOSC_CTRL_EOCV(157U) | FXOSC_CTRL_GM_SEL(0xCU)
          | FXOSC_CTRL_OSCON;
    FXOSC_CTRL = ctrl;
    if (!wait_set(&FXOSC_STAT, FXOSC_STAT_OSC_STAT))
    {
        return CLOCK_ERR_FXOSC;
    }

    /* 3. Program the PLL while powered down: 16/4*240 = 960 MHz VCO */
    PLL_CR = PLL_CR_PLLPD;
    PLL_DV = PLL_DV_RDIV(4U) | PLL_DV_MFI(240U) | PLL_DV_ODIV2(2U);
    PLL_FD &= ~(PLL_FD_SDMEN | PLL_FD_SDM2);        /* integer mode       */
    PLL_FM  = PLL_FM_SSCGBYP;                       /* no spread spectrum */
    PLL_ODIV0 = PLL_ODIV_DE | PLL_ODIV_DIV(3U);     /* PHI0 = 160 MHz     */
    PLL_ODIV1 = PLL_ODIV_DE | PLL_ODIV_DIV(3U);     /* PHI1 = 160 MHz     */

    /* 4. Power up and wait for lock */
    PLL_CR = 0U;
    if (!wait_set(&PLL_SR, PLL_SR_LOCK))
    {
        PLL_CR = PLL_CR_PLLPD;
        return CLOCK_ERR_PLL_LOCK;
    }

    /* 5. Bus dividers first, while still on FIRC (only gets slower) */
    CGM_MUX0_DIV_TRIG_CTRL = CGM_DIV_TRIG_CTRL_TCTL;
    CGM_MUX0_DC(0) = CGM_DC_DE | CGM_DC_DIV(1U);    /* CORE_CLK      160 */
    CGM_MUX0_DC(1) = CGM_DC_DE | CGM_DC_DIV(2U);    /* AIPS_PLAT_CLK  80 */
    CGM_MUX0_DC(2) = CGM_DC_DE | CGM_DC_DIV(4U);    /* AIPS_SLOW_CLK  40 */
    CGM_MUX0_DC(3) = CGM_DC_DE | CGM_DC_DIV(2U);    /* HSE_CLK        80 */
    CGM_MUX0_DC(4) = CGM_DC_DE | CGM_DC_DIV(4U);    /* DCM_CLK        40 */
    CGM_MUX0_DC(5) = CGM_DC_DE | CGM_DC_DIV(4U);    /* LBIST_CLK      40 */
    CGM_MUX0_DC(6) = CGM_DC_DE | CGM_DC_DIV(1U);    /* QSPI_MEM_CLK  160 */
    CGM_MUX0_DIV_TRIG = 1U;                          /* apply all at once */
    if (!wait_clear(&CGM_MUX0_DIV_UPD_STAT, CGM_DIV_UPD_STAT_BUSY))
    {
        return CLOCK_ERR_DIV_UPDATE;
    }

    /* 6. Switch MUX_0 source FIRC -> PLL_PHI0 */
    if (!wait_clear(&CGM_MUX0_CSS, CGM_CSS_SWIP))
    {
        return CLOCK_ERR_SWITCH;
    }
    CGM_MUX0_CSC = CGM_CSC_SELCTL(CGM_SRC_PLL_PHI0) | CGM_CSC_CLK_SW;
    if (!wait_clear(&CGM_MUX0_CSS, CGM_CSS_SWIP) ||
        (CGM_CSS_SELSTAT_GET(CGM_MUX0_CSS) != CGM_SRC_PLL_PHI0))
    {
        return CLOCK_ERR_SWITCH;
    }

    return CLOCK_OK;
}

uint32_t Clock_GetCoreClockHz(void)
{
    const uint32_t src = CGM_CSS_SELSTAT_GET(CGM_MUX0_CSS);
    uint32_t hz;

    switch (src)
    {
        case CGM_SRC_FXOSC:
            hz = FXOSC_VALUE;
            break;

        case CGM_SRC_PLL_PHI0:
        {
            const uint32_t dv    = PLL_DV;
            const uint32_t rdiv  = PLL_DV_RDIV_GET(dv)  ? PLL_DV_RDIV_GET(dv)  : 1U;
            const uint32_t odiv2 = PLL_DV_ODIV2_GET(dv) ? PLL_DV_ODIV2_GET(dv) : 1U;
            const uint32_t vco   = (FXOSC_VALUE / rdiv) * PLL_DV_MFI_GET(dv);
            hz = vco / odiv2 / PLL_ODIV_DIV_GET(PLL_ODIV0);
            break;
        }

        case CGM_SRC_FIRC:
        default:
            hz = FIRC_VALUE;
            break;
    }

    return hz / CGM_DC_DIV_GET(CGM_MUX0_DC(0));
}
