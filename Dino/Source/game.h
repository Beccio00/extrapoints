#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#define WIDTH      320
#define HEIGHT     240
#define BUTTON_Y   192
#define RUNNER_X     32
#define RUNNER_LEFT  (RUNNER_X + 8)
#define RUNNER_RIGHT (RUNNER_X + 32)
#define RUNNER_H     28
#define WARNING_H    30
#define N_OBST     2
#define SECOND     100     /* 10 ms per tick */

enum state { READY, PLAYING, PAUSED };
enum obstacle_type { LOW_LOGO, HIGH_LOGO, WARNING };
enum direction { NONE, UP, DOWN, LEFT, RIGHT, CENTER };
enum touch { NO_TOUCH, ADD_TIME, STATS, CLOSE };
enum sound { QUIET, START, JUMP, DOUBLE_JUMP, POINT, BONUS, ERROR_TONE, LOSE };

#define INT0_PRESS 1
#define KEY1_PRESS 2
#define KEY2_PRESS 4

typedef struct {
    uint8_t keys, joy, touch;
    uint16_t adc;
} Input;

typedef struct {
    enum obstacle_type type;
    int x, width, height, passed;
} Obstacle;

typedef struct {
    enum state state;
    int stats, multiplier, jumps, y, jump_start, jump_tick;
    unsigned score, time, distance;
    int fraction, next_obstacle;
    Obstacle obstacle[N_OBST];
    int next_bonus, bonus_time, direction;
} Game;

extern Game game;
extern unsigned best, added;

void reset_game(void);
void SVC_Handler(void);
enum sound game_tick(Input in);
void draw_screen(void);

#endif
