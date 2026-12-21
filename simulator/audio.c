#include <SDL.h>
#include "LPC17xx.h"
#include "board.h"
#include "timer/timer.h"
#include "simulator.h"

#define RATE 48000
#define CLOCK_HZ 25000000u

Reg g2, pin, dac, tim;
static SDL_AudioDeviceID device;

uint32_t init_timer(uint8_t timer_num, uint32_t interval) {
    tim.MR0 = interval;
    return timer_num == 0;
}

void enable_timer(uint8_t timer_num) {
    tim.TCR = timer_num == 0;
}

int open_audio(void) {
    SDL_AudioSpec spec = {.freq = RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = 512};
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
        device = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
    if (!device)
        return 0;
    sound_init();
    SDL_PauseAudioDevice(device, 0);
    return 1;
}

void close_audio(void) {
    if (device)
        SDL_CloseAudioDevice(device);
}

void tone(enum sound sound) {
    if (!device)
        return;
    SDL_ClearQueuedAudio(device);
    if (!sound)
        return;

    static int16_t pcm[RATE];
    unsigned phase = 0, n = 0;
    play_sound(sound);
    /* Convert the variable TIMER0 rate to 48 kHz. */
    while (tim.TCR && n < RATE) {
        phase += CLOCK_HZ;
        if (phase >= tim.MR0 * RATE) {
            phase -= tim.MR0 * RATE;
            TIMER0_IRQHandler();
        }
        pcm[n++] = ((int)(dac.DACR >> 6) - 410) * 10;
    }
    SDL_QueueAudio(device, pcm, n * sizeof(*pcm));
}
