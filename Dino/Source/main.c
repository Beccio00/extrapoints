#include "LPC17xx.h"
#include "GLCD/GLCD.h"
#include "TouchPanel/TouchPanel.h"
#include "button_EXINT/button.h"
#include "adc/adc.h"
#include "RIT/RIT.h"
#include "board.h"

#ifdef SIMULATOR
extern volatile uint8_t ScaleFlag;
#endif

static uint8_t read_touch(void) {
    static int held, released;

    if (TP_INT_IN) {
        if (released < 2)
            released++;
        if (released == 2)
            held = 0;
        return NO_TOUCH;
    }
    released = 0;
    if (held || !getDisplayPoint(&display, Read_Ads7846(), &matrix))
        return NO_TOUCH;
    held = 1;
    if (display.x >= WIDTH || display.y >= HEIGHT)
        return NO_TOUCH;
    if (game.stats)
        return CLOSE;
    if (display.y < BUTTON_Y)
        return NO_TOUCH;
    return display.x < WIDTH / 2 ? ADD_TIME : STATS;
}

int main(void) {
    Input in;
    enum sound sound;
    unsigned frame = 0;

    SystemInit();
    LCD_Initialization();
    TP_Init();
    do {
        TouchPanel_Calibrate();
    } while (matrix.Divider == 0);

    reset_game();
    draw_screen();
    LPC_PINCON->PINSEL3 &= ~(0x3FFu << 18);   /* P1.25..29 */
    LPC_GPIO1->FIODIR &= ~(31u << 25);
    BUTTON_init();
    ADC_init();
    ADC_start_conversion();
    sound_init();
    NVIC_SetPriority(RIT_IRQn, 3);
    init_RIT(0x000F4240);                      /* 10 ms at 100 MHz */
    enable_RIT();

    while (1) {
        if (!next_input(&in)) {
            __WFI();
            continue;
        }
        in.touch = read_touch();
        do {
            sound = game_tick(in);
            if (sound == LOSE)
                __asm volatile ("svc 0" ::: "memory");
            play_sound(sound);
            frame++;
        } while (next_input(&in));
        if (frame >= 4) {                     /* up to 25 fps */
            draw_screen();
            frame = 0;
        }
    }
}
