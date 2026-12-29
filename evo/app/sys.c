// sys.c: what FlowCE's screens need from the calculator, on the Evo: the CE's screen, the clock, the keys held, the memory.
// (k_csdk.c has the keys' meanings and what the first version leaves out: files, turning off.)
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/lcd.h>
#include "evo_api.h"
#include "evo_runtime.h"
#include "../../src/graphic.h"
#include "../../src/k_defs.h"

// The screen: FlowCE draws in the CE's 8 bpp memory, and the rows that changed (a checksum of each) are shown at each wait,
// key check and look at the clock.
uint8_t evo_screen[LCD_WIDTH*LCD_HEIGHT] __attribute__((aligned(4)));
uint16_t evo_palette[256] __attribute__((aligned(4)));
static u32 sum(const void * p,int n){ // (each step keeps two different rows apart: only a coincidence of 32 bits hides a change)
  const u32 * w=p; u32 h=0;
  for (n/=4;n;--n) h=((h>>15|h<<17)^*w++)*0x9E3779B1u;
  return h;
}
static u32 synced; static int changed;
void evo_sync(void){
  static u32 rows[LCD_HEIGHT],colors; static u16 rgb[256]; static char on;
  AppAPI * api=evo_api();
  const u32 c=sum(evo_palette,sizeof evo_palette); const int all=!on || c!=colors;
  if (all) for (int i=0;i<256;++i){ const u16 v=evo_palette[i]; rgb[i]=(v&0x7fe0)<<1|(v>>15)<<5|(v&31); } // (1555, bit 15 green's lowest)
  colors=c; on=1; changed=0;
  for (int y=0;y<LCD_HEIGHT;++y){
    const uint8_t * s=evo_screen+y*LCD_WIDTH; const u32 h=sum(s,LCD_WIDTH);
    if (!all && h==rows[y]) continue;
    rows[y]=h; changed=1;
    volatile u16 * d=api->fb+y*LCD_WIDTH;
    for (int x=0;x<LCD_WIDTH;++x) d[x]=rgb[s[x]];
  }
  synced=api->ticks();
}
static void sync_now_and_then(void){ // (a look costs ~2 ms: seldom while nothing moves, a calculation's checks)
  if (evo_api()->ticks()-synced>=(changed?16:100)) evo_sync();
}

void vGL_Initialize(void){ memset(evo_screen,GL_WHITE,sizeof evo_screen); for (int i=0;i<128;++i) evo_palette[i]=(i>>5)*31/3<<10|(i>>2&7)*31/7<<5|(i&3)*31/3; } // (KhiCAS's own colors)
void vGL_End(void){}
void vGL_set_pixel(unsigned x,unsigned y,int c){ if (x<VIR_LCD_PIX_W && y<VIR_LCD_PIX_H) evo_screen[x+y*VIR_LCD_PIX_W]=c; }
int vGL_get_pixel(unsigned x,unsigned y){ return x<VIR_LCD_PIX_W && y<VIR_LCD_PIX_H?evo_screen[x+y*VIR_LCD_PIX_W]:-1; }
void vGL_setArea(unsigned x0,unsigned y0,unsigned x1,unsigned y1,unsigned c){
  if (x1>VIR_LCD_PIX_W) x1=VIR_LCD_PIX_W;
  if (y1>VIR_LCD_PIX_H) y1=VIR_LCD_PIX_H;
  if (x0<x1) for (;y0<y1;++y0) memset(evo_screen+x0+y0*VIR_LCD_PIX_W,c,x1-x0);
}

// The clock, at the CE's 32768 Hz (the screens count in it) from the first look, never 0 ("not started" there: Clawd's greeting didn't come)
clock_t clock(void){
  static u32 t0; const u32 t=evo_api()->ticks();
  if (!t0) t0=t;
  sync_now_and_then();
  return (clock_t)((unsigned long long)(t-t0+1)*32768/1000);
}
unsigned evo_seconds(void){ u32 h=0,m=0; evo_api()->get_time(&h,&m); return h*3600+m*60; } // (no seconds there)
void msleep(uint16_t ms){ evo_sync(); evo_api()->delay_ms(ms); }

// The next key pressed, as the CE's code, 0 if none. After 2nd ON the calculator gives clear without end, until the app is left.
char evo_off;
static char stop_off; static unsigned char early[8],n_early,n_quits; static uint8_t row[8]; // while it calculates: 2nd ON seen, the keys pressed, giac's stop keys
int evo_quit(void){ // getkey's answer then
  stop_off=0; row[6]=0; // (stopped by now: the session is saved in full)
  if (++n_quits>200) _Exit(0); // (a screen that doesn't close)
  return KEY_CTRL_QUIT;
}
static uint8_t next_key(void){
  static unsigned char more; AppAPI * api=evo_api();
  if (evo_off) return 0;
  if (more){ --more; return K_CLEAR; }
  const u16 k=api->poll_key();
  if (k==K_CLEAR){
    while (more<32 && api->poll_key()==K_CLEAR) ++more;
    if (more==32){ evo_off=1; return 0; }
  }
  return k==K_TOGGLE?0x2E:k==K_POW?0x0E:k>=K_ADD && k<=K_DIV?k-1:k; // (sk_Recip, sk_Power: internal.h, __evo_ce_key)
}
int evo_held(unsigned char k){ // (next_key's codes, back)
  return evo_api()->key_down(k==0x2E?K_TOGGLE:k==0x0E?K_POW:k>=K_ADD-1 && k<=K_DIV-1?k+1:k);
}
uint8_t os_GetCSC(void){
  sync_now_and_then();
  if (!n_early || evo_off) return next_key();
  const uint8_t k=early[0];
  memmove(early,early+1,--n_early);
  return k;
}
// the keys held: 7: the arrows (down 1, left 2, right 4, up 8), 6: + 2, - 4
void kb_scan(void){ sync_now_and_then(); }
unsigned kb_row(int g){
  AppAPI * api=evo_api();
  if (g==7) return api->key_down(K_DOWN)|api->key_down(K_LEFT)<<1|api->key_down(K_RIGHT)<<2|api->key_down(K_UP)<<3;
  return g==6?api->key_down(K_ADD)<<1|api->key_down(K_SUB)<<2:0;
}
const uint8_t * evo_stop_keys(void){ // from giac's stop checks (keypadc.h)
  static uint8_t n;
  if (!(++n&15)){
    const uint8_t k=next_key();
    if (k && n_early<sizeof(early)) early[n_early++]=k;
    if (evo_off && !n_quits) stop_off=1;
    row[6]=stop_off || evo_api()->key_down(K_CLEAR)?64:0; sync_now_and_then();
  }
  return row;
}

// Memory: the SDK's allocator (its malloc and realloc under other names, build.sh), with allocator_custom.c's way out when it is
// full: the screen strip and the menus' previews go first, then the reserve (main.cc), and giac is asked to stop.
void * sdk_malloc(size_t); void * sdk_realloc(void *,size_t);
void * oom_reserve; volatile char oom_hit,oom_soft;
void oom_interrupt(void); int ui_strip_release(void); int focus_menu_release(void); unsigned ui_strip_size(void);
static int make_room(void){ // 0: there is none left to make
  if (ui_strip_release() || focus_menu_release()) return 1;
  if (oom_soft) return 0;
  if (oom_reserve){
    void * r=oom_reserve;
    oom_reserve=0; oom_hit=1; free(r); oom_interrupt();
    return 1;
  }
  // giac has no way back from here: leave FlowCE in order, with a word
  AppAPI * api=evo_api();
  api->fill_rect(20,90,280,60,0xFFFF); api->draw_text(36,102,"OUT OF MEMORY",0xF800,2); api->draw_text(36,130,"FLOWCE HAS TO CLOSE: ANY KEY",0,1);
  while (api->poll_key()) ;
  api->wait_key();
  _Exit(1);
}
void * malloc(size_t n){
  if (n==0xffffff) return (void *)(evo_heap_free()+ui_strip_size()); // (as on the CE: the free memory,
  if (n==0xfffffe) return (void *)evo_heap_free();
  if (n==0xfffffd) return (void *)evo_heap_largest_free();           // the largest block)
  void * p;
  while (n && !(p=sdk_malloc(n))) if (!make_room()) return 0;
  return n?p:0;
}
void * realloc(void * q,size_t n){
  void * p;
  while (!(p=sdk_realloc(q,n)) && n) if (!make_room()) return 0;
  return p;
}
