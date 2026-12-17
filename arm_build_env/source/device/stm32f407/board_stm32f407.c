/*============================================================================
 *  board_stm32f407.c  -  STM32F407 Discovery: green LED LD4 on PD12
 *===========================================================================*/
#include <stdint.h>
#include "board.h"

#define REG32(addr)          (*(volatile uint32_t *)(addr))

#define RCC_BASE             0x40023800UL
#define RCC_AHB1ENR          REG32(RCC_BASE + 0x30UL)
#define RCC_AHB1ENR_GPIODEN  (1UL << 3)

#define GPIOD_BASE           0x40020C00UL
#define GPIO_MODER(port)     REG32((port) + 0x00UL)
#define GPIO_ODR(port)       REG32((port) + 0x14UL)
#define GPIO_BSRR(port)      REG32((port) + 0x18UL)

#ifndef LED_PIN
#define LED_PIN              12U
#endif

void Board_Init(void)
{
    RCC_AHB1ENR |= RCC_AHB1ENR_GPIODEN;
    (void)RCC_AHB1ENR;                         /* delay after clock enable */

    uint32_t moder = GPIO_MODER(GPIOD_BASE);
    moder &= ~(3UL << (LED_PIN * 2U));
    moder |=  (1UL << (LED_PIN * 2U));         /* 01 = general output */
    GPIO_MODER(GPIOD_BASE) = moder;

    GPIO_BSRR(GPIOD_BASE) = 1UL << (LED_PIN + 16U);   /* LED off */
}

void Board_LedToggle(void)
{
    GPIO_ODR(GPIOD_BASE) ^= (1UL << LED_PIN);
}
