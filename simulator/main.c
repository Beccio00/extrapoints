#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "simulator.h"
#include "lcd.h"

Panel panel = {.adc = 2048};
SDL_Renderer *renderer;
static SDL_Texture *screen;
static Input pending;
static int running = 1, dragging, changed;
static unsigned elapsed;

static void tick(void) {
    pending.adc = panel.adc;
    changed |= pending.keys || pending.touch || pending.joy;
    enum sound sound = game_tick(pending);
    pending = (Input){0};
    if (sound == LOSE) {
        changed = 1;
        snprintf(panel.result, sizeof(panel.result), "%s  /  %u punti",
                 game.time ? "Collisione" : "Tempo scaduto", game.score);
        SVC_Handler();
    }
    if (sound && !panel.muted)
        tone(sound);
}

static void advance(unsigned ms) {
    if (panel.frozen)
        return;
    unsigned interval = panel.slow ? 40 : 10;
    elapsed += ms;
    while (elapsed >= interval) {
        elapsed -= interval;
        tick();
    }
}

static void key(SDL_Keycode k) {
    switch (k) {
        case SDLK_ESCAPE: running = 0; return;
        case SDLK_r:
            pending = (Input){0};
            elapsed = panel.frozen = 0;
            panel.result[0] = 0;
            best = added = 0;
            reset_game();
            tone(QUIET);
            return;
        case SDLK_m:
            panel.muted = !panel.muted;
            tone(QUIET);
            return;
        case SDLK_l:
            panel.slow = !panel.slow;
            elapsed = 0;
            return;
        case SDLK_f:
            panel.frozen = !panel.frozen;
            elapsed = 0;
            return;
        case SDLK_n:
            panel.frozen = 1;
            elapsed = 0;
            tick();
            return;
        case SDLK_EQUALS: case SDLK_PLUS: case SDLK_KP_PLUS:
            panel.adc = SDL_min(panel.adc + 256, 4095u);
            return;
        case SDLK_MINUS: case SDLK_KP_MINUS:
            panel.adc = panel.adc < 256 ? 0 : panel.adc - 256;
            return;
        case SDLK_RETURN: case SDLK_KP_ENTER: pending.keys |= INT0_PRESS; break;
        case SDLK_p: pending.keys |= KEY1_PRESS; break;
        case SDLK_SPACE: pending.keys |= KEY2_PRESS; break;
        case SDLK_UP: pending.joy = UP; break;
        case SDLK_DOWN: pending.joy = DOWN; break;
        case SDLK_LEFT: pending.joy = LEFT; break;
        case SDLK_RIGHT: pending.joy = RIGHT; break;
        case SDLK_c: pending.joy = CENTER; break;
        case SDLK_t: pending.touch = ADD_TIME; break;
        case SDLK_s: pending.touch = game.stats ? CLOSE : STATS; break;
        default: return;
    }
    if (panel.frozen)
        tick();
}

static void slider(int x) {
    int pos = SDL_clamp(x - SLIDER_X, 0, SLIDER_W);
    panel.adc = (pos * 4095 + SLIDER_W / 2) / SLIDER_W;
}

static void click(int x, int y) {
    if (x >= SLIDER_X - 10 && x <= SLIDER_X + SLIDER_W + 10 &&
        y >= SLIDER_Y - 15 && y <= SLIDER_Y + 15) {
        dragging = 1;
        slider(x);
    }
    else if (x >= LCD_X && x < LCD_X + WIDTH * SCALE &&
             y >= LCD_Y && y < LCD_Y + HEIGHT * SCALE) {
        if (game.stats)
            key(SDLK_s);
        else if (y >= LCD_Y + BUTTON_Y * SCALE)
            key(x < LCD_X + WIDTH * SCALE / 2 ? SDLK_t : SDLK_s);
    }
    else
        key(button_at(x, y));
}

static int handle(SDL_Event e) {
    switch (e.type) {
        case SDL_QUIT: running = 0; break;
        case SDL_KEYDOWN:
            if (e.key.repeat && e.key.keysym.sym != SDLK_n)
                return 0;
            key(e.key.keysym.sym);
            break;
        case SDL_MOUSEBUTTONDOWN:
            if (e.button.button == SDL_BUTTON_LEFT)
                click(e.button.x, e.button.y);
            break;
        case SDL_MOUSEBUTTONUP:
            dragging = 0;
            break;
        case SDL_MOUSEMOTION:
            if (!dragging)
                return 0;
            slider(e.motion.x);
            break;
        case SDL_WINDOWEVENT:
            if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                dragging = 0;
                pending = (Input){0};
                if (game.state == PLAYING && !game.stats)
                    panel.frozen = 1;
            }
            break;
        default: return 0;
    }
    return 1;
}

static void render(void) {
    draw_screen();
    draw_panel(screen);
    changed = 0;
}

static void check_simulator(void) {
    assert(!panel.no_audio);
    render();
    click(96, 585);
    advance(10);
    assert(game.state == PLAYING && game.time == 1000);
    key(SDLK_SPACE);
    advance(360);
    assert(game.jumps == 1 && game.y == 39);
    handle((SDL_Event){.type = SDL_KEYDOWN, .key.repeat = 1, .key.keysym.sym = SDLK_SPACE});
    advance(10);
    assert(game.jumps == 1);
    key(SDLK_f);
    advance(450);
    assert(game.time == 963);
    key(SDLK_SPACE);
    assert(game.jumps == 2 && game.jump_tick == 1);
    key(SDLK_n);
    assert(game.jump_tick == 2);
    key(SDLK_f);
    key(SDLK_l);
    advance(80);
    assert(game.jump_tick == 4);
    key(SDLK_l);
    key(SDLK_p);
    advance(10);
    assert(game.state == PAUSED);
    unsigned time = game.time;
    click(120, 500);
    advance(100);
    assert(game.time == time && !added);
    key(SDLK_p);
    advance(10);
    click(120, 500);
    advance(10);
    assert(added == 10 && game.time == time + 999);
    click(480, 520);
    advance(10);
    assert(game.stats);
    render();
    click(200, 200);
    advance(10);
    assert(!game.stats);
    click(SLIDER_X, SLIDER_Y);
    assert(!panel.adc);
    slider(SLIDER_X + SLIDER_W);
    assert(panel.adc == 4095);
    game.direction = UP;
    game.bonus_time = 500;
    click(784, 520);
    advance(10);
    assert(game.multiplier == 2);
    render();
    game.time = 1;
    game.score = 30;
    advance(10);
    assert(game.state == READY && best == 30 && added == 10);
    key(SDLK_RETURN);
    advance(3000);
    assert(game.state == READY && strstr(panel.result, "Collisione"));
    key(SDLK_r);
    render();
    assert(!best && !added && !panel.result[0]);
    puts("OK: SDL, input, clock, step, sound, touch, bonus, collision, timeout, reset");
}

int main(int argc, char **argv) {
    int test = argc == 2 && strcmp(argv[1], "--test") == 0;
    int silent = argc == 2 && strcmp(argv[1], "--no-audio") == 0;
    if (argc > 1 && !test && !silent) {
        fprintf(stderr, "Uso: %s [--no-audio | --test]\n", argv[0]);
        return 1;
    }
    if (test) {
        SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
        SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "Video SDL: %s\n", SDL_GetError());
        return 1;
    }
    const char *video = SDL_GetCurrentVideoDriver();
    if (!test && (!strcmp(video, "offscreen") || !strcmp(video, "dummy"))) {
        fprintf(stderr, "Display non disponibile. Avvia il gioco dal desktop grafico.\n");
        SDL_Quit();
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("Claude Run - LandTiger",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, VIEW_W, VIEW_H,
        test ? SDL_WINDOW_HIDDEN : SDL_WINDOW_RESIZABLE);
    if (window)
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (renderer && SDL_RenderSetLogicalSize(renderer, VIEW_W, VIEW_H) == 0)
        screen = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB565,
                                   SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);
    if (!screen) {
        fprintf(stderr, "Schermo SDL: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetWindowMinimumSize(window, VIEW_W / 2, VIEW_H / 2);
    reset_game();
    if (!test) {
        render();
        fprintf(stderr, "Claude Run - video %s\n", video);
    }
    panel.no_audio = silent || !open_audio();
    if (!silent && panel.no_audio)
        fprintf(stderr, "Audio non disponibile: %s\n", SDL_GetError());
    if (!test && !panel.no_audio)
        fprintf(stderr, "Audio %s\n", SDL_GetCurrentAudioDriver());
    if (test)
        check_simulator();
    else {
        render();
        Uint32 previous = SDL_GetTicks(), painted = previous;
        while (running) {
            SDL_Event e;
            int dirty = 0;
            Uint32 now = SDL_GetTicks();
            advance(SDL_min(now - previous, 250u));
            previous = now;
            while (SDL_PollEvent(&e))
                dirty |= handle(e);
            int moving = !panel.frozen && !game.stats && game.state == PLAYING;
            if (dirty || changed || (moving && now - painted >= 40)) {
                render();
                painted = now;
            }
            SDL_Delay(moving ? 4 : 8);
        }
    }
    close_audio();
    SDL_DestroyTexture(screen);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
