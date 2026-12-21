#include "LPC17xx.h"
#include "button.h"

volatile uint8_t down[3];

static void pressed(int i) {
    NVIC_DisableIRQ((IRQn_Type)(EINT0_IRQn + i));
    LPC_PINCON->PINSEL4 &= ~(1u << (20 + 2 * i));
    LPC_SC->EXTINT = 1u << i;
    down[i] = 1;
}

void EINT0_IRQHandler(void) { pressed(0); }
void EINT1_IRQHandler(void) { pressed(1); }
void EINT2_IRQHandler(void) { pressed(2); }
