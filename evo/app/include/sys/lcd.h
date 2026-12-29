// The CE's 8 bpp screen and its palette, in RAM: evo/app/sys.c shows them on the Evo's
#pragma once
#include <stdint.h>
#define LCD_WIDTH 320
#define LCD_HEIGHT 240
#ifdef __cplusplus
extern "C" {
#endif
extern uint8_t evo_screen[LCD_WIDTH*LCD_HEIGHT];
extern uint16_t evo_palette[256];
void evo_sync(void);
#ifdef __cplusplus
}
#endif
#define lcd_Ram ((void*)evo_screen)
#define lcd_Palette evo_palette
