#include <stdio.h>
#include <string.h>
#include "simulator.h"
#include "GLCD/AsciiLib.h"
#include "lcd.h"

enum color {
    BACK = 0x17191e, CARD = 0x23262d, EDGE = 0x383c45, LIGHT = 0xfff9eb,
    MUTED = 0xb5b7be, PEACH = 0xf39270, MINT = 0x92d6b7, GOLD = 0xffcc48
};

typedef struct {
    SDL_Rect rect;
    SDL_Keycode key;
    const char *name;
} Button;

static const Button buttons[] = {
    {{736, 18, 136, 36}, SDLK_m, "M  AUDIO ON"},
    {{884, 18, 116, 36}, SDLK_r, "R  RESET"},
    {{24, 568, 156, 40}, SDLK_RETURN, "INVIO  Avvia"},
    {{192, 568, 184, 40}, SDLK_SPACE, "SPAZIO  Salta"},
    {{388, 568, 132, 40}, SDLK_p, "P  Pausa"},
    {{532, 568, 132, 40}, SDLK_l, "L  Lento"},
    {{688, 568, 148, 40}, SDLK_f, "F  Ferma"},
    {{848, 568, 152, 40}, SDLK_n, "N  +10 ms"},
    {{708, 500, 48, 36}, SDLK_LEFT, "<"},
    {{764, 500, 48, 36}, SDLK_UP, "^"},
    {{820, 500, 48, 36}, SDLK_c, "C"},
    {{876, 500, 48, 36}, SDLK_DOWN, "v"},
    {{932, 500, 48, 36}, SDLK_RIGHT, ">"}
};

SDL_Keycode button_at(int x, int y) {
    SDL_Point p = {x, y};
    for (size_t i = 0; i < SDL_arraysize(buttons); i++)
        if (SDL_PointInRect(&p, &buttons[i].rect))
            return buttons[i].key;
    return SDLK_UNKNOWN;
}

static void color(int c) {
    SDL_SetRenderDrawColor(renderer, c >> 16, c >> 8, c, 255);
}

static void box(int x, int y, int w, int h, int c) {
    SDL_Rect rect = {x, y, w, h};
    color(c);
    SDL_RenderFillRect(renderer, &rect);
}

static void text(int x, int y, int scale, int c, const char *s) {
    uint8_t glyph[16];
    color(c);
    while (*s) {
        SDL_Rect pixels[128];
        int n = 0;
        GetASCIICode(glyph, *s++);
        for (int i = 0; i < 16; i++)
            for (int j = 0; j < 8; j++)
                if (glyph[i] & (128 >> j))
                    pixels[n++] = (SDL_Rect){x + j * scale, y + i * scale, scale, scale};
        if (n)
            SDL_RenderFillRects(renderer, pixels, n);
        x += 8 * scale;
    }
}

static void right(int end, int y, int c, const char *s) {
    text(end - 8 * (int)strlen(s), y, 1, c, s);
}

static void metric(int y, const char *name, unsigned value) {
    char number[16];
    snprintf(number, sizeof(number), "%u", value);
    text(708, y, 1, MUTED, name);
    right(980, y, LIGHT, number);
}

static void watch(void) {
    static const char *states[] = {"READY", "PLAYING", "PAUSED"};
    static const char *types[] = {"Logo basso", "Logo alto", "Avviso"};
    const char *status = game.stats ? "STATS" : states[game.state];
    int mark = panel.frozen || game.state == PAUSED ? GOLD : MINT;
    box(688, 72, 312, 304, CARD);
    box(708, 94, 8, 8, mark);
    text(728, 90, 1, mark, status);
    right(980, 90, MUTED, panel.frozen ? "STOP" : panel.slow ? "0.25x" : "1.00x");
    box(708, 120, 272, 1, EDGE);
    metric(134, "game.time", game.time);
    metric(160, "game.y", game.y);
    metric(186, "game.jumps", game.jumps);
    metric(212, "game.jump_tick", game.jump_tick);
    metric(238, "game.distance", game.distance);
    metric(264, "game.bonus_time", game.bonus_time);
    box(708, 296, 272, 1, EDGE);

    const Obstacle *next = NULL;
    for (int i = 0; i < N_OBST; i++) {
        const Obstacle *o = &game.obstacle[i];
        if (o->height && !o->passed && (!next || o->x < next->x))
            next = o;
    }
    if (game.state == READY) {
        text(708, 310, 1, PEACH, panel.result[0] ? panel.result : "Premi INVIO per iniziare");
        text(708, 338, 1, MUTED, "10 ms per tick  /  100 tick al s");
    }
    else if (next) {
        char position[40];
        snprintf(position, sizeof(position), "x %d   cima %d px", next->x, next->height);
        text(708, 310, 1, PEACH, types[next->type]);
        right(980, 310, LIGHT, position);
        text(708, 338, 1, MUTED, next->type == LOW_LOGO ? "Salto singolo" : "Doppio salto");
    }
    else {
        text(708, 310, 1, PEACH, game.direction ? "Bonus joystick" : "Pista libera");
        metric(338, "game.next_obstacle", game.next_obstacle > 0 ? game.next_obstacle : 0);
    }
}

static void controls(void) {
    char buf[40];
    box(688, 392, 312, 160, CARD);
    snprintf(buf, sizeof(buf), "ADC %4u", panel.adc);
    text(708, 408, 1, MUTED, buf);
    snprintf(buf, sizeof(buf), "%u px/s", 100 + panel.adc * 80 / 4095);
    right(980, 408, LIGHT, buf);
    int fill = panel.adc * SLIDER_W / 4095;
    box(SLIDER_X, SLIDER_Y - 2, SLIDER_W, 4, EDGE);
    box(SLIDER_X, SLIDER_Y - 2, fill, 4, PEACH);
    box(SLIDER_X + fill - 5, SLIDER_Y - 9, 10, 18, PEACH);
    text(708, 472, 1, MUTED, "JOYSTICK");
    right(980, 472, MUTED, "Frecce / C al centro");

    for (size_t i = 0; i < SDL_arraysize(buttons); i++) {
        SDL_Rect r = buttons[i].rect;
        SDL_Keycode key = buttons[i].key;
        const char *name = buttons[i].name;
        int bg = EDGE;
        if (key == SDLK_m && panel.no_audio)
            name = "NO AUDIO";
        else if (key == SDLK_m && panel.muted)
            name = "M  AUDIO OFF";
        if (key == SDLK_RETURN && game.state == READY && !game.stats)
            bg = PEACH;
        if (key == SDLK_SPACE && game.state == PLAYING && !game.stats)
            bg = PEACH;
        if (key == SDLK_p && game.state == PAUSED) {
            name = "P  Riprendi";
            bg = PEACH;
        }
        if (key == SDLK_l && panel.slow) {
            name = "L  Normale";
            bg = MINT;
        }
        if (key == SDLK_f && panel.frozen) {
            name = "F  Continua";
            bg = GOLD;
        }
        box(r.x, r.y, r.w, r.h, bg);
        text(r.x + (r.w - 8 * (int)strlen(name)) / 2, r.y + r.h / 2 - 8,
             1, bg == EDGE ? LIGHT : BACK, name);
    }
}

void draw_panel(SDL_Texture *screen) {
    SDL_Rect area = {LCD_X, LCD_Y, WIDTH * SCALE, HEIGHT * SCALE};
    color(BACK);
    SDL_RenderClear(renderer);
    box(28, 20, 32, 22, PEACH);
    box(24, 31, 40, 5, PEACH);
    for (int i = 0; i < 2; i++) {
        box(33 + 19 * i, 25, 3, 6, BACK);
        box(28 + 24 * i, 42, 3, 6, PEACH);
        box(33 + 24 * i, 42, 3, 6, PEACH);
    }
    text(82, 18, 2, LIGHT, "CLAUDE RUN");
    text(266, 28, 1, MUTED, "LANDTIGER  /  LPC1768");
    SDL_UpdateTexture(screen, NULL, lcd, sizeof(lcd[0]));
    SDL_RenderCopy(renderer, screen, NULL, &area);
    watch();
    controls();
    SDL_RenderPresent(renderer);
}
