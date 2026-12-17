#ifndef BOARD_H
#define BOARD_H

/*  Board support interface - implemented once per device in
 *  source/device/<device>/board_<device>.c, so the application in
 *  source/app stays device-independent.                                  */

void Board_Init(void);        /* clocks + LED pin as output, LED off */
void Board_LedToggle(void);

#endif /* BOARD_H */
