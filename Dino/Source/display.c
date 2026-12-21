#include "game.h"
#include "GLCD/GLCD.h"
#include "GLCD/AsciiLib.h"

#define PAPER  RGB565CONVERT(255, 249, 235)
#define INK    RGB565CONVERT(32, 30, 28)
#define ORANGE RGB565CONVERT(217, 119, 87)
#define GOLD   RGB565CONVERT(255, 200, 28)
#define CLOUD  RGB565CONVERT(172, 164, 146)
#define FLOOR  176

static void box(int x, int y, int w, int h, uint16_t color) {
    int i;
    int end = x + w;
    if (x < 0)
        x = 0;
    if (end > WIDTH)
        end = WIDTH;
    if (x >= end)
        return;
    for (i = 0; i < h; i++)
        LCD_DrawLine(x, y + i, end - 1, y + i, color);
}

static void frame(int x, int y, int w, int h) {
    box(x, y, w, 2, INK);
    box(x, y + h - 2, w, 2, INK);
    box(x, y, 2, h, INK);
    box(x + w - 2, y, 2, h, INK);
}

static void label(int x, int y, const char *text) {
    GUI_Text(x, y, (uint8_t *)text, INK, PAPER);
}

static void number(int center, int y, unsigned value, int seconds) {
    char text[12] = {0};
    int i = 11;
    if (seconds)
        text[--i] = 's';
    do {
        text[--i] = '0' + value % 10;
        value /= 10;
    } while (value);
    label(center - 4 * (11 - i), y, &text[i]);
}

static void title(void) {
    const char *name = "CLAUDE RUN";
    uint8_t glyph[16];
    int i, x, y;
    for (i = 0; name[i]; i++) {
        GetASCIICode(glyph, name[i]);
        for (y = 0; y < 16; y++)
            for (x = 0; x < 8; x++)
                if (glyph[y] & (128 >> x))
                    box(80 + 16 * i + 2 * x, 60 + 2 * y, 2, 2, i < 6 ? INK : ORANGE);
    }
    label(108, 94, "INT0 TO START");
}

static void mascot(const Game *g, int erase) {
    int x = RUNNER_X, y = FLOOR - RUNNER_H - g->y;
    int step = (g->distance / 12) & 1;
    int blink = g->state != READY && !g->jumps && g->time % 250 < 12;
    uint16_t body = erase ? PAPER : ORANGE;
    uint16_t eye = erase ? PAPER : INK;
    int i;

    box(x + 4, y, 32, 22, body);
    box(x, y + 11, 40, 5, body);
    for (i = 0; i < 2; i++) {
        int lift = g->jumps || (g->distance && step == i);
        int foot = x + 4 + 24 * i;
        box(foot, y + 22, 3, 6 - 3 * lift, body);
        box(foot + 5, y + 22, 3, 6 - 3 * lift, body);
        box(x + 9 + 19 * i, y + (g->jumps ? 2 : 5), 3, blink ? 1 : 6, eye);
    }
}

static void logo(const Obstacle *o, uint16_t color) {
    static const char small[][17] = {
        "....#....#......", "....##...#......", ".....#...#..##..", ".#...##.##.##...",
        "..##..#.#.##....", "...##.#####.....", ".....#####...###", "##############.."
    };
    static const char large[][23] = {
        ".....##...............", ".....##.....##........", "......##....##....#...",
        "......##....##...##...", "..#....##...#...##....", "..##...##..##..##.....",
        "...###..##.##.###.....", "....###.##.#####......", "......#########.....##",
        "##.....#######.#######", "##################....", "....###############...",
        ".......###############", ".....###########....##", "....###.#########.....",
        "..###..##.#..##.##....", "..##..###.#..##..###..", "......##..#...##..##..",
        ".....##...#...###.....", ".....##...#....##.....", ".....#...##.....#.....",
        ".........##..........."
    };
    int x, y;
    for (y = 0; y < o->height / 2; y++) {
        const char *row = o->type == LOW_LOGO ? small[y] : large[y];
        for (x = 0; row[x]; x++)
            if (row[x] == '#')
                box(o->x + 2 * x, FLOOR - o->height + 2 * y, 2, 2, color);
    }
}

static void warning(const Obstacle *o, int erase) {
    int x = o->x + o->width / 2, y = FLOOR - o->height;
    uint16_t edge = erase ? PAPER : INK;
    int i;
    for (i = 0; i < WARNING_H / 2; i++) {
        int w = i + 2;
        box(x - w, y + 2 * i, 2 * w, 2, edge);
        if (!erase && i >= 2 && i < WARNING_H / 2 - 1)
            box(x - w + 2, y + 2 * i, 2 * w - 4, 2, GOLD);
    }
    box(x - 2, y + 10, 4, 10, edge);
    box(x - 2, y + 22, 4, 4, edge);
}

static void scenery(const Game *g, int erase) {
    uint16_t sky = erase ? PAPER : CLOUD;
    uint16_t ground = erase ? PAPER : INK;
    int offset = g->distance % WIDTH;
    int x, i;
    for (x = 92 - offset; x < WIDTH; x += 160) {
        int y = (x + offset) % WIDTH == 92 ? 127 : 114;
        box(x, y, 38, 2, sky);
        box(x + 4, y - 4, 30, 4, sky);
        box(x + 10, y - 8, 14, 4, sky);
    }
    for (x = -(int)(g->distance % 64); x < WIDTH; x += 64) {
        box(x, FLOOR + 6, 8, 2, ground);
        box(x + 19, FLOOR + 9, 3, 2, ground);
        box(x + 46, FLOOR + 5, 5, 2, ground);
    }
    for (i = 0; i < N_OBST; i++) {
        const Obstacle *o = &g->obstacle[i];
        if (!o->height)
            continue;
        if (o->type == WARNING)
            warning(o, erase);
        else
            logo(o, erase ? PAPER : ORANGE);
    }
    mascot(g, erase);
}

static void stats(void) {
    label(112, 34, "RUNNER STATS");
    box(40, 60, 240, 2, ORANGE);
    label(44, 86, "BEST SCORE");
    number(236, 86, best, 0);
    label(44, 122, "TIME ADDED (s)");
    number(236, 122, added, 0);
    label(76, 194, "TAP ANYWHERE TO CLOSE");
}

static void controls(void) {
    int x;
    label(20, 3, "SCORE");
    label(104, 3, "MULT");
    label(184, 3, "TIME");
    label(264, 3, "BEST");
    box(8, 38, 304, 1, INK);
    for (x = 0; x < WIDTH; x += 32)
        box(x, FLOOR, 30, 2, INK);
    frame(8, 196, 148, 38);
    frame(164, 196, 148, 38);
    label(30, 207, "ADD TIME +10s");
    label(218, 207, "STATS");
}

static void message(void) {
    static const char *names[] = {"", "UP", "DOWN", "LEFT", "RIGHT", "CENTER"};
    box(44, 44, 232, 16, PAPER);
    if (game.state == PAUSED)
        label(72, 44, "PAUSED  /  KEY1 RESUME");
    else if (game.direction) {
        label(80, 44, "JOYSTICK");
        label(156, 44, names[game.direction]);
        number(228, 44, (game.bonus_time + 99) / SECOND, 1);
    }
    else if (game.state == PLAYING)
        label(72, 44, "KEY1 PAUSE   KEY2 JUMP");
}

void draw_screen(void) {
    static Game last;
    static int first = 1;
    int redraw = first || game.stats != last.stats;
    int state_changed = game.state != last.state;

    if (redraw) {
        LCD_Clear(PAPER);
        if (game.stats)
            stats();
        else
            controls();
    }
    if (!game.stats) {
        if (redraw || game.score != last.score) {
            box(0, 19, 80, 16, PAPER);
            number(40, 19, game.score, 0);
        }
        if (redraw || game.multiplier != last.multiplier) {
            label(112, 19, "x");
            number(124, 19, game.multiplier, 0);
        }
        if (redraw || (game.time + 99) / SECOND != (last.time + 99) / SECOND) {
            box(160, 19, 80, 16, PAPER);
            number(200, 19, (game.time + 99) / SECOND, 1);
        }
        if (redraw || state_changed) {
            box(240, 19, 80, 16, PAPER);
            number(280, 19, best, 0);
        }
        if (redraw || state_changed || game.direction != last.direction ||
            (game.bonus_time + 99) / SECOND != (last.bonus_time + 99) / SECOND)
            message();
        if (redraw || state_changed || game.distance != last.distance) {
            if (!redraw)
                scenery(&last, 1);
            if (state_changed && last.state == READY)
                box(80, 60, 160, 50, PAPER);
            if (game.state == READY)
                title();
            scenery(&game, 0);
        }
    }
    last = game;
    first = 0;
}
