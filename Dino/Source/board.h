#ifndef BOARD_H
#define BOARD_H

#include "game.h"

extern volatile uint16_t adc_value;

uint8_t read_buttons(void);
int next_input(Input *in);
void sound_init(void);
void play_sound(enum sound sound);

#endif
