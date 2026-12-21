#include "LPC17xx.h"
#include "RIT.h"
#include "board.h"
#include "adc.h"

#define SAMPLES 128
static volatile Input samples[SAMPLES];
static volatile uint32_t ticks;
static uint32_t done;

static uint8_t read_joystick(void) {
    static uint8_t previous, held;
    uint8_t pins = (~LPC_GPIO1->FIOPIN >> 25) & 31;

    if (pins != previous) {
        previous = pins;
        return NONE;
    }
    if (!pins)
        held = 0;
    if (!pins || held)
        return NONE;

    held = 1;
    switch (pins) {             /* board rotated clockwise */
        case  1: return CENTER;
        case  2: return LEFT;   /* P1.26 */
        case  4: return UP;     /* P1.27 */
        case  8: return DOWN;   /* P1.28 */
        case 16: return RIGHT;  /* P1.29 */
        default: held = 0; return NONE;
    }
}

void RIT_IRQHandler(void) {
    volatile Input *in = &samples[ticks % SAMPLES];

    LPC_RIT->RICTRL |= 1;
    in->keys = read_buttons();
    in->joy = read_joystick();
    in->adc = adc_value;
    ticks++;
    ADC_start_conversion();
}

int next_input(Input *in) {
    uint32_t pending;
    __disable_irq();
    pending = ticks - done;
    if (pending) {
        *in = samples[done % SAMPLES];
        if (pending > SAMPLES)
            in->keys = in->joy = 0;
        done++;
    }
    __enable_irq();
    return pending != 0;
}
