#include "LPC17xx.h"
#include "GLCD/GLCD.h"
#include "TouchPanel/TouchPanel.h"

#ifdef SIMULATOR
extern volatile uint8_t ScaleFlag;
#endif

static int valid_calibration(void) {
    int i;

    for (i = 0; i < 3; i++) {
        if (!getDisplayPoint(&display, &ScreenSample[i], &matrix))
            return 0;
        if (display.x != DisplaySample[i].x || display.y != DisplaySample[i].y)
            return 0;
    }
    return 1;
}

int main(void) {
    SystemInit();
    LCD_Initialization();
    TP_Init();
    TouchPanel_Calibrate();

    if (valid_calibration()) {
        calibration_step = 4;
        LCD_Clear(Green);
        GUI_Text(104, 112, (uint8_t *)"CALIBRATION OK", Black, Green);
    }
    else {
        calibration_step = -1;
        LCD_Clear(Red);
        GUI_Text(76, 112, (uint8_t *)"INVALID POINTS - RESET", White, Red);
    }

    while (1)
        __WFI();
}
