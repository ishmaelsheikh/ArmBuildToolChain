#ifndef SYSTEM_H
#define SYSTEM_H

/*  Implemented once per device in source/device/<device>/system_<device>.c */

#include <stdint.h>

extern uint32_t SystemCoreClock;

void SystemInit(void);              /* called from Reset_Handler            */
void SystemCoreClockUpdate(void);   /* sets SystemCoreClock (call in main)  */

#endif /* SYSTEM_H */
