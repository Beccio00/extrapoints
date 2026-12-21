#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

static void start(void) {
    reset_game();
    assert(game.state == READY && !game.score && game.multiplier == 1 && game.time == 1000);
    assert(game_tick((Input){.keys = INT0_PRESS}) == START);
    assert(game.state == PLAYING);
}

static enum sound run(int n, Input in) {
    enum sound s = QUIET;
    for (int i = 0; i < n; i++) {
        s = game_tick(in);
        if (s == LOSE)
            break;
    }
    return s;
}

static void test_pause(void) {
    start();
    game.direction = UP;
    game.bonus_time = 500;
    game_tick((Input){.keys = KEY2_PRESS});
    game_tick((Input){.keys = KEY1_PRESS});
    Game copy = game;
    assert(game.state == PAUSED);
    run(900, (Input){KEY2_PRESS | INT0_PRESS, DOWN, ADD_TIME, 4095});
    assert(memcmp(&game, &copy, sizeof(game)) == 0 && !added);
    game_tick((Input){.keys = KEY1_PRESS});
    game_tick((Input){.touch = STATS});
    copy = game;
    run(200, (Input){.joy = UP});
    assert(game.stats && memcmp(&game, &copy, sizeof(game)) == 0);
    game_tick((Input){.touch = CLOSE});
    assert(!game.stats && game.state == PLAYING);
    game_tick((Input){.touch = ADD_TIME});
    assert(added == 10 && game.time == copy.time + 999);
}

static void test_bonus(void) {
    start();
    game.next_obstacle = 100;
    for (int i = 0; i < 3; i++) {
        game.next_bonus = 1;
        game_tick((Input){0});
        assert(game.direction >= UP && game.direction <= CENTER);
        assert(game_tick((Input){.joy = game.direction}) == BONUS);
    }
    assert(game.multiplier == 3);
    game.next_bonus = 1;
    game_tick((Input){0});
    run(499, (Input){0});
    assert(game.bonus_time == 1 && !game.obstacle[0].height);
    game_tick((Input){0});
    assert(!game.direction && game.multiplier == 3);
    game.next_bonus = 1;
    game_tick((Input){0});
    int dir = game.direction;
    assert(game_tick((Input){.joy = dir == LEFT ? RIGHT : LEFT}) == ERROR_TONE);
    assert(game.multiplier == 1);
}

static void test_svc(void) {
    start();
    game.score = 70;
    game.time = 1;
    assert(game_tick((Input){0}) == LOSE);
    SVC_Handler();
    assert(best == 70 && added == 10 && game.time == 1000 && game.state == READY);
    start();
    assert(run(350, (Input){0}) == LOSE);
    SVC_Handler();
    assert(best == 70 && !game.score && !game.direction && !game.obstacle[0].height);
}

static void test_jump(enum obstacle_type type, int jumps, int adc) {
    start();
    game.next_obstacle = 500;
    game.multiplier = 3;
    int speed = 100 + (adc * 80) / 4095;
    int high = type != LOW_LOGO;
    int lead = high ? 42 : 12;
    game.obstacle[0] = (Obstacle){type, RUNNER_RIGHT + lead * speed / SECOND,
                                 type == HIGH_LOGO ? 44 : 32, high ? 44 : 16, 0};
    for (int t = 0; t < 145; t++) {
        int press = (jumps > 0 && t == 0) || (jumps > 1 && t == 36) || (jumps > 2 && t == 54);
        enum sound s = game_tick((Input){.keys = press ? KEY2_PRESS : 0, .adc = adc});
        if (s == LOSE) {
            assert(jumps <= high && !game.score);
            return;
        }
        if (t == 54 && jumps == 3)
            assert(game.jumps == 2 && game.jump_tick == 19);
    }
    assert(jumps > high && game.score == 30 && game.y == 0 && !game.jumps);
}

static void test_speed(void) {
    start();
    game.next_obstacle = 500;
    run(100, (Input){0});
    assert(game.distance == 100);
    run(100, (Input){.adc = 4095});
    assert(game.distance == 280);
}

static void test_run(int adc) {
    int seen[3] = {0}, bonuses = 0;
    int speed = 100 + adc * 80 / 4095;
    start();
    for (int t = 0; t < 12000; t++) {
        Input in = {.adc = adc};
        if (game.time <= 200)
            in.touch = ADD_TIME;
        if (game.direction) {
            bonuses++;
            in.joy = game.direction;
        }
        for (int i = 0; i < N_OBST; i++) {
            Obstacle *o = &game.obstacle[i];
            if (!o->height || o->passed)
                continue;
            int high = o->type != LOW_LOGO;
            int lead = high ? 42 : 12;
            if (o->x > RUNNER_RIGHT + lead * speed / SECOND)
                continue;
            assert(o->width == (o->type == HIGH_LOGO ? 44 : 32));
            if (o->type == WARNING)
                assert(o->height >= 44 && o->height <= 48 && o->height - WARNING_H < RUNNER_H);
            else
                assert(o->height == (high ? 44 : 16));
            if (!game.jumps) {
                in.keys = KEY2_PRESS;
                seen[o->type]++;
            }
            if (high && game.jumps == 1 && game.jump_tick == 36)
                in.keys = KEY2_PRESS;
        }
        assert(game_tick(in) != LOSE);
    }
    assert(seen[LOW_LOGO] && seen[HIGH_LOGO] && seen[WARNING]);
    assert(bonuses && game.multiplier == 3 && game.score > 0);
}

int main(void) {
    test_pause();
    test_bonus();
    test_svc();
    test_speed();
    test_run(0);
    test_run(2048);
    test_run(4095);
    for (int adc = 0; adc <= 4095; adc++)
        for (int type = LOW_LOGO; type <= WARNING; type++)
            for (int jumps = 0; jumps <= 3; jumps++)
                test_jump(type, jumps, adc);
    puts("OK: pause, stats, bonus, SVC reset, speed and 49152 jump cases");
}
