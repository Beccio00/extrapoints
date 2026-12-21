#include "game.h"

Game game;
unsigned best, added;

static uint16_t seed = 0xACE1;
static const int lowObstacIe = 16;

static unsigned random_value(void) {
    seed = (seed >> 1) ^ ((seed & 1) ? 0xB400 : 0);
    return seed;
}

void reset_game(void) {
    game = (Game){0};
    game.state = READY;
    game.multiplier = 1;
    game.time = 10 * SECOND;
}

void SVC_Handler(void) {
    if (game.score > best)
        best = game.score;
    reset_game();
}

static enum sound jump(void) {
    game.jumps++;
    game.jump_start = game.y;
    game.jump_tick = 0;
    return game.jumps == 1 ? JUMP : DOUBLE_JUMP;
}

static void move_runner(void) {
    int t;

    if (!game.jumps)
        return;
    t = ++game.jump_tick;
    game.y = game.jump_start + t * (80 - t) / 40;  /* peak 40 px at 400 ms */
    if (game.y <= 0) {
        game.y = 0;
        game.jumps = 0;
    }
}

static void spawn(void) {
    int i;
    for (i = 0; i < N_OBST; i++) {
        Obstacle *o = &game.obstacle[i];
        if (!o->height) {
            o->type = random_value() % 3;
            o->x = WIDTH;
            o->width = o->type == HIGH_LOGO ? 44 : 32;
            o->height = o->type == LOW_LOGO ? lowObstacIe : 44;
            o->passed = 0;
            game.next_obstacle = 270 + random_value() % 80;
            break;
        }
    }
}

static enum sound move_obstacles(int dx) {
    static const int flight[] = {44, 46, 48, 46};
    int i;
    enum sound sound = QUIET;

    if (game.next_obstacle > 0)
        game.next_obstacle -= dx;
    if (game.next_obstacle <= 0 && !game.direction)
        spawn();

    for (i = 0; i < N_OBST; i++) {
        Obstacle *o = &game.obstacle[i];
        int bottom = 0;
        if (!o->height)
            continue;
        o->x -= dx;
        if (o->type == WARNING) {
            o->height = flight[(game.distance / 20) % 4];
            bottom = o->height - WARNING_H;
        }
        if (o->x < RUNNER_RIGHT && o->x + o->width > RUNNER_LEFT &&
            game.y < o->height && game.y + RUNNER_H > bottom)
            return LOSE;
        if (!o->passed && o->x + o->width <= RUNNER_LEFT) {
            game.score += 10 * game.multiplier;
            o->passed = 1;
            sound = POINT;
        }
        if (o->x + o->width <= 0)
            o->height = 0;
    }
    return sound;
}

static enum sound update_bonus(int joy) {
    enum sound sound = QUIET;

    if (!game.direction) {
        if (--game.next_bonus == 0) {
            game.direction = UP + random_value() % 5;
            game.bonus_time = 5 * SECOND;
        }
        return QUIET;
    }
    if (joy == game.direction) {
        if (game.multiplier < 3)
            game.multiplier++;
        sound = BONUS;
    }
    else if (joy) {
        game.multiplier = 1;
        sound = ERROR_TONE;
    }
    else if (--game.bonus_time > 0)
        return QUIET;

    game.direction = NONE;
    game.bonus_time = 0;
    game.next_bonus = 400 + random_value() % 401;
    return sound;
}

enum sound game_tick(Input in) {
    int dx;
    enum sound sound = QUIET, event;

    if (game.stats) {
        if (in.touch)
            game.stats = 0;
        return QUIET;
    }
    if (game.state == PAUSED) {
        if (in.keys & KEY1_PRESS)
            game.state = PLAYING;
        return QUIET;
    }
    if (game.state == PLAYING && (in.keys & KEY1_PRESS)) {
        game.state = PAUSED;
        return QUIET;
    }
    if (in.touch == STATS) {
        game.stats = 1;
        return QUIET;
    }
    if (in.touch == ADD_TIME) {
        game.time += 10 * SECOND;
        added += 10;
        sound = BONUS;
    }
    if (game.state == READY) {
        random_value();
        if (in.keys & INT0_PRESS) {
            game.state = PLAYING;
            game.next_bonus = 400 + random_value() % 201;
            return START;
        }
        return sound;
    }
    if (--game.time == 0)
        return LOSE;
    if ((in.keys & KEY2_PRESS) && game.jumps < 2)
        sound = jump();
    move_runner();

    game.fraction += 100 + (in.adc * 80u) / 4095;  /* 100..180 px/s */
    dx = game.fraction / SECOND;
    game.fraction %= SECOND;
    game.distance += dx;

    event = update_bonus(in.joy);
    if (event != QUIET)
        sound = event;
    event = move_obstacles(dx);
    return event == QUIET ? sound : event;
}
