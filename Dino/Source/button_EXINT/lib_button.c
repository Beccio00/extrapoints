#include "LPC17xx.h"
#include "button.h"
#include "board.h"

void BUTTON_init(void) {
    int i;

    LPC_GPIO2->FIODIR &= ~(7u << 10);
    LPC_PINCON->PINSEL4 = (LPC_PINCON->PINSEL4 & ~(63u << 20)) | (21u << 20);
    LPC_SC->EXTMODE |= 7;
    LPC_SC->EXTPOLAR &= ~7u;
    LPC_SC->EXTINT = 7;

    for (i = 0; i < 3; i++) {
        IRQn_Type irq = (IRQn_Type)(EINT0_IRQn + i);
        NVIC_SetPriority(irq, 2);
        NVIC_EnableIRQ(irq);
    }
}

uint8_t read_buttons(void) {
    static uint8_t released[3];
    uint8_t keys = 0;
    int i;

    for (i = 0; i < 3; i++) {
        IRQn_Type irq = (IRQn_Type)(EINT0_IRQn + i);
        if (!down[i])
            continue;

        if (!(LPC_GPIO2->FIOPIN & (1u << (10 + i)))) {
            released[i] = 0;
            if (down[i] < 3 && ++down[i] == 3)
                keys |= 1u << i;
        }
        else if (++released[i] == 2) {
            released[i] = 0;
            down[i] = 0;
            LPC_PINCON->PINSEL4 |= 1u << (20 + 2 * i);
            LPC_SC->EXTINT = 1u << i;
            NVIC_ClearPendingIRQ(irq);
            NVIC_EnableIRQ(irq);
        }
    }
    return keys;
}
