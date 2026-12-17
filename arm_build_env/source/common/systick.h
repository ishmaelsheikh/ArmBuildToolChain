#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

void     SysTick_Init1ms(uint32_t core_clock_hz);
uint32_t SysTick_GetTicks(void);
void     SysTick_DelayMs(uint32_t ms);

#endif /* SYSTICK_H */
