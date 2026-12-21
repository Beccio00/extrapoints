#include <stdio.h>
#include <assert.h>
#include "LPC17xx.h"
#include "board.h"
#include "button.h"
#include "RIT.h"
#include "timer.h"
Reg g1, g2, pin, sc, rit, dac, tim;
volatile uint16_t adc_value;
void ADC_start_conversion(void) {}
uint32_t init_timer(uint8_t n, uint32_t interval) {
    assert(n == 0);
    tim.MR0 = interval;
    return 1;
}
void enable_timer(uint8_t n) {
    assert(n == 0);
    tim.TCR = 1;
}
static Input tick(void) {
    Input in;
    RIT_IRQHandler();
    assert(next_input(&in));
    return in;
}
int main(void) {
    void (*fn[])(void) = {EINT0_IRQHandler, EINT1_IRQHandler, EINT2_IRQHandler};
    int joy[] = {CENTER, LEFT, UP, DOWN, RIGHT};
    g1.FIOPIN = g2.FIOPIN = ~0u;
    BUTTON_init();
    for (int k = 0; k < 3; k++) {
        unsigned mask = 1u << (10 + k);
        g2.FIOPIN &= ~mask;
        fn[k]();
        assert(!tick().keys && tick().keys == (1u << k));
        for (int i = 0; i < 80; i++)
            assert(!tick().keys);
        g2.FIOPIN |= mask;
        assert(!tick().keys && !tick().keys && down[k] == 0);
    }
    for (int i = 0; i < 5; i++) {
        g1.FIOPIN = ~(1u << (25 + i));
        assert(tick().joy == NONE && tick().joy == joy[i]);
        for (int j = 0; j < 90; j++)
            assert(!tick().joy);
        g1.FIOPIN = ~0u;
        assert(!tick().joy && !tick().joy);
    }
    for (int i = 0; i < 150; i++) {
        adc_value = i;
        RIT_IRQHandler();
    }
    for (int i = 0; i < 150; i++) {
        Input in;
        assert(next_input(&in));
        if (i >= 22)
            assert(in.adc == i);
    }
    sound_init();
    for (int f = START; f <= LOSE; f++) {
        play_sound(f);
        int n = 0;
        while (tim.TCR == 1 && n < 10000) {
            TIMER0_IRQHandler();
            n++;
        }
        assert(n > 0 && n % 45 == 0 && tim.TCR == 0 && dac.DACR == (410 << 6));
    }
    puts("OK: 3 buttons, 5 joystick inputs, long presses, queue and 7 sounds");
}
