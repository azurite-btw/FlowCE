#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include <sys/lcd.h>

#include "graphic.h"

#include <ti/ui.h>

#include "dbg.h"

// fontes

// ti screen
#define ti8bpp_screen ((unsigned char*)lcd_Ram)

static const uint8_t minBrightness = 255;//229; // Do NOT set higher, may damage the hardware.
static const uint8_t maxBrightness = 49; // Do NOT set lower, may damage the hardware.


void vGL_set_pixel(unsigned x,unsigned y,int c){
  if (x>=VIR_LCD_PIX_W || y>=VIR_LCD_PIX_H)
    return;
  ti8bpp_screen[x + y * VIR_LCD_PIX_W] = c;
}

int vGL_get_pixel(unsigned int x,unsigned int y){
  if (x >= VIR_LCD_PIX_W || y >= VIR_LCD_PIX_H) 
    return -1;
  return ti8bpp_screen[x + y * VIR_LCD_PIX_W];
}  

void vGL_setArea(unsigned int x0, unsigned int y0, unsigned int x1, unsigned int y1, unsigned int color) {
  if (x0 >= VIR_LCD_PIX_W) 
    x0 = VIR_LCD_PIX_W ;
  if (y0 >= VIR_LCD_PIX_H) 
    y0 = VIR_LCD_PIX_H ;
  if (x1 >= VIR_LCD_PIX_W)
    x1 = VIR_LCD_PIX_W ;
  if ((y1 >= VIR_LCD_PIX_H))
    y1 = VIR_LCD_PIX_H ;
  
  const unsigned color3=(color<<16)|(color<<8)|color;
  for (int y = y0; y < y1; y++){
    unsigned char * ptr=ti8bpp_screen+x0+y*VIR_LCD_PIX_W,*ptrend=ptr+x1-x0;
    ptrend-=2;
    for (; ptr<ptrend; ptr+=3) {
      *(unsigned *) ptr = color3;
    }
    ptrend +=2;
    if (ptr<ptrend){
      *ptr=color;
      ++ptr;
      if (ptr<ptrend){
        *ptr=color;
        ++ptr;
      }
    }
  }
}

void vGL_End(){
  lcd_Control = 0b100100101101; // TI-OS default
  // _boot_InitializeHardware
  ((void(*)(void))0x000384)();
}

inline uint16_t sdk_rgb(int a,int b,int c){
  return (((a*32)/256)<<11) | (((b*64)/256)<<5) | ((c*32)/256);
}

void vGL_Initialize() {

  // the screen's half of VRAM only (boot_ClearVRAM cleared it all): the other half is the
  // allocator's (allocator_custom.c), and the C++ constructors run before main allocate there
  // already (the C runtime's atexit record of focus_menu.cc's AFL: wiped, 2nd quit called 0xFFFFFF)
  memset(ti8bpp_screen, 255, VIR_LCD_PIX_H * VIR_LCD_PIX_W);

  for (int r=0;r<4;r++){
    for (int g=0;g<8;g++){
      for (int b=0;b<4;b++){
        const int R=r*255/3, G=g*255/7, B=b*255/3;
        const int RGB=sdk_rgb(R,G,B);
        lcd_Palette[(r<<5)|(g<<2)|b]=RGB;//gfx_RGBTo1555(R,G,B);
      }
    }
  }

  //   UNDEFINDED      WTRMRK UN LCDVCMP LCDPWR BEPO BEBO BGR LCDDUAL LCDMONO8 LCDTFT LCDBW LCDBPP LCDEN

  // 0b000000000000000 0      00 00      1      0    0    1   0       0        1      0     011    1;
  lcd_Control = 0b100100100111; // 8bpp like graphx
  memset(ti8bpp_screen, 127, VIR_LCD_PIX_H * VIR_LCD_PIX_W);
}
