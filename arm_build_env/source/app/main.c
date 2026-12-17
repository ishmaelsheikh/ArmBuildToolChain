/*============================================================================
 *  main.c  -  sample application: blink the board LED with a 1 ms SysTick
 *             time base. Device-independent: hardware access goes through
 *             board.h / system.h, implemented in source/device/<DEVICE>/.
 *===========================================================================*/
#include <stdint.h>
#include "system.h"
#include "systick.h"
#include "board.h"
#include "app_config.h"

int main(void)
{
    SystemCoreClockUpdate();
    SysTick_Init1ms(SystemCoreClock);

    Board_Init();

    for (;;)
    {
        Board_LedToggle();
        SysTick_DelayMs(LED_BLINK_MS);
    }
}
