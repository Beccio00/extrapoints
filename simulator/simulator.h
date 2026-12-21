#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <SDL.h>
#include "game.h"

#define VIEW_W 1024
#define VIEW_H 624
#define LCD_X 24
#define LCD_Y 72
#define SCALE 2
#define SLIDER_X 708
#define SLIDER_W 272
#define SLIDER_Y 447

typedef struct {
    int frozen, slow, muted, no_audio;
    unsigned adc;
    char result[40];
} Panel;

extern Panel panel;
extern SDL_Renderer *renderer;
SDL_Keycode button_at(int x, int y);
void draw_panel(SDL_Texture *screen);
int open_audio(void);
void close_audio(void);
void tone(enum sound sound);

#endif
