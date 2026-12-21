#include "LPC17xx.h"
#include "timer.h"
#include "board.h"

static const uint16_t sine[45] = {
    410, 467, 523, 576, 627, 673, 714, 749, 778,
    799, 813, 819, 817, 807, 789, 764, 732, 694,
    650, 602, 550, 495, 438, 381, 324, 270, 217,
    169, 125, 87, 55, 30, 12, 2, 0, 6,
    20, 41, 70, 105, 146, 193, 243, 297, 353
};

static volatile unsigned sample, cycles;

void sound_init(void) {
    LPC_PINCON->PINSEL1 = (LPC_PINCON->PINSEL1 & ~(3u << 20)) | (2u << 20);
    LPC_GPIO0->FIODIR |= 1u << 26;
    LPC_DAC->DACR = sine[0] << 6;
    NVIC_SetPriority(TIMER0_IRQn, 1);
    init_timer(0, 1263);      /* 440 Hz, 45 samples at 25 MHz */
}

void play_sound(enum sound sound) {
    static const unsigned hz[] = {0, 392, 523, 659, 784, 880, 196, 131};
    static const unsigned ms[] = {0, 120, 80, 90, 75, 135, 120, 350};

    if (!sound)
        return;
    NVIC_DisableIRQ(TIMER0_IRQn);
    LPC_TIM0->TCR = 2;
    LPC_TIM0->IR = 1;
    NVIC_ClearPendingIRQ(TIMER0_IRQn);
    sample = 0;
    cycles = hz[sound] * ms[sound] / 1000;
    LPC_TIM0->MR0 = 25000000u / (45 * hz[sound]);
    NVIC_EnableIRQ(TIMER0_IRQn);
    enable_timer(0);
}

void TIMER0_IRQHandler(void) {
    LPC_TIM0->IR = 1;
    LPC_DAC->DACR = sine[sample] << 6;
    if (++sample == 45) {
        sample = 0;
        if (--cycles == 0) {
            LPC_TIM0->TCR = 0;
            LPC_DAC->DACR = sine[0] << 6;
        }
    }
}
