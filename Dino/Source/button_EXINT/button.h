#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>

extern volatile uint8_t down[3];
void BUTTON_init(void);
void EINT0_IRQHandler(void);
void EINT1_IRQHandler(void);
void EINT2_IRQHandler(void);

#endif
