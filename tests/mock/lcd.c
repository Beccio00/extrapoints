#include <assert.h>
#include "lcd.h"
#include "GLCD/GLCD.h"
#include "GLCD/AsciiLib.h"

uint16_t lcd[HEIGHT][WIDTH];

void LCD_Clear(uint16_t color) {
    for (int y = 0; y < HEIGHT; y++)
        LCD_DrawLine(0, y, WIDTH - 1, y, color);
}

void LCD_DrawLine(uint16_t x, uint16_t y, uint16_t end, uint16_t y1, uint16_t color) {
    assert(y == y1 && y < HEIGHT && x <= end && end < WIDTH);
    for (; x <= end; x++)
        lcd[y][x] = color;
}

void GUI_Text(uint16_t x, uint16_t y, uint8_t *text, uint16_t fg, uint16_t bg) {
    uint8_t glyph[16];
    while (*text) {
        assert(x + 8 <= WIDTH && y + 16 <= HEIGHT);
        GetASCIICode(glyph, *text++);
        for (int i = 0; i < 16; i++)
            for (int j = 0; j < 8; j++)
                lcd[y + i][x + j] = glyph[i] & (128 >> j) ? fg : bg;
        x += 8;
    }
}
