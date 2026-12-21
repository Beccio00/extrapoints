#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "lcd.h"

#ifdef PREVIEWS
#include <png.h>

static void save(const char *path) {
    static uint8_t pixels[2 * HEIGHT][2 * WIDTH][3];
    for (int y = 0; y < HEIGHT * 2; y++)
        for (int x = 0; x < WIDTH * 2; x++) {
            uint16_t c = lcd[y / 2][x / 2];
            pixels[y][x][0] = (c >> 11) * 255 / 31;
            pixels[y][x][1] = ((c >> 5) & 63) * 255 / 63;
            pixels[y][x][2] = (c & 31) * 255 / 31;
        }
    png_image img = {.version = PNG_IMAGE_VERSION, .width = WIDTH * 2,
                     .height = HEIGHT * 2, .format = PNG_FORMAT_RGB};
    assert(png_image_write_to_file(&img, path, 0, pixels, 0, NULL));
}
#else
#define save(path) ((void)0)
#endif

/* A full redraw after closing Stats must reproduce the incremental frame. */
static void check_frame(void) {
    static uint16_t copy[HEIGHT][WIDTH];
    draw_screen();
    memcpy(copy, lcd, sizeof(lcd));
    game.stats = 1;
    draw_screen();
    game.stats = 0;
    draw_screen();
    assert(memcmp(copy, lcd, sizeof(lcd)) == 0);
}

int main(void) {
    reset_game();
    check_frame();
    save("../anteprime/ready.png");
    game_tick((Input){.keys = INT0_PRESS});
    game.next_obstacle = 1000;
    game.obstacle[0] = (Obstacle){LOW_LOGO, 180, 32, 16, 0};
    game.distance = 100;
    game.time = 843;
    check_frame();
    save("../anteprime/low.png");
    int eye_x = RUNNER_X + 9, head = 176 - RUNNER_H;
    uint16_t ink = lcd[head + 5][eye_x];
    assert(lcd[head + 9][eye_x] == ink);
    game.distance += 12;
    game.time = 756;
    check_frame();
    assert(lcd[head + 5][eye_x] == ink && lcd[head + 9][eye_x] != ink);
    assert(lcd[175][RUNNER_X + 4] != lcd[175][RUNNER_X + 28]);
    game.time = 843;
    game.obstacle[0] = (Obstacle){HIGH_LOGO, 135, 44, 44, 0};
    game.distance = 145;
    game_tick((Input){.keys = KEY2_PRESS});
    for (int i = 1; i < 28; i++)
        game_tick((Input){0});
    check_frame();
    assert(lcd[head - game.y + 2][eye_x] == ink);
    save("../anteprime/high.png");
    game.obstacle[0] = (Obstacle){WARNING, 152, 32, 46, 0};
    game.score = 50;
    game.multiplier = 2;
    game.direction = LEFT;
    game.bonus_time = 275;
    for (int i = 0; i < 30; i++)
        game_tick((Input){.keys = i == 8 ? KEY2_PRESS : 0});
    check_frame();
    save("../anteprime/play.png");
    game_tick((Input){.keys = KEY1_PRESS});
    check_frame();
    save("../anteprime/pause.png");
    game_tick((Input){.keys = KEY1_PRESS});
    game_tick((Input){.touch = ADD_TIME});
    game.time = 1;
    assert(game_tick((Input){0}) == LOSE);
    SVC_Handler();
    check_frame();
    game_tick((Input){.touch = STATS});
    draw_screen();
    save("../anteprime/stats.png");
    game_tick((Input){.touch = CLOSE});
    check_frame();

    game_tick((Input){.keys = INT0_PRESS});
    for (int type = LOW_LOGO; type <= WARNING; type++) {
        int w = type == HIGH_LOGO ? 44 : 32;
        for (int x = WIDTH; x >= -w; x -= 4) {
            game.obstacle[0] = (Obstacle){type, x, w, type == LOW_LOGO ? 16 : 44, 0};
            game.distance += 4;
            game.time -= 4;
            check_frame();
        }
    }
    puts("OK: screen transitions, clipping and incremental drawing");
}
