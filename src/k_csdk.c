// implementation of the minimal C SDK for KhiCAS
extern int (*shutdown)(); // function called after 2 hours of idle
extern short int shutdown_state;
extern short exam_mode,nspire_exam_mode;
extern unsigned exam_start;
extern int exam_duration;

int (*shutdown)()=0;

short shutdown_state=0;
short exam_mode=0,nspire_exam_mode=0;
unsigned exam_start=0; // RTC start
int exam_duration=0;
// <0: indicative duration, ==0 time displayed during exam, >0 end exam_mode after
static const int exam_bg1=0x4321,exam_bg2=0x1234;



extern int clip_ymin;
int clip_ymin=0;
static const int STATUS_AREA_PX=18;
// debug: dbg_printf() Add #include <debug.h> to a source file, and use make debug instead of make to build a debug program. You may need to run make clean beforehand in order to ensure all source files are rebuilt.
// ASM syscalls: https://wikiti.brandonw.net/index.php?title=Category:84PCE:Syscalls:By_Name
// doc: https://ce-programming.github.io/toolchain/index.html
// Makefile options https://ce-programming.github.io/toolchain/static/makefile-options.html
// memory layout: https://ce-programming.github.io/toolchain/static/faq.html
// parameters are in CEdev/meta (and app_tools if present)
// makefile.mk:
// BSSHEAP_LOW ?= D052C6
// BSSHEAP_HIGH ?= D13FD8
// STACK_HIGH ?= D1A87E
// INIT_LOC ?= D1A87F
// Can we set STACK_HIGH to another value? I think the global area stack+data could be "reversed", I mean stack top at 0xD2A87F and data(+code+ro_data for RAM programs) at a new position: INIT_LOC=D1987E (maybe +1 or +2)

// TI stack 4K D1A87Eh: Top of the SPL stack.
// change stack pointer (if STACK_HIGH change does not work)
// requires assembly code (https://0x04.net/~mwk/doc/z80/eZ80.pdf),
// save stack pointer
// LD (Mmn), SP
// set HL to the new stack address (top of the area-3)
// LD SP,HL
// call main
// restore stack pointer
// LD SP,(Mmn)
// 1023 bytes: uint8_t[1023] os_RamCode (do not use if flash write occurs)
// 0xD052C6: 60989 bytes used for bss+heap (temp buffers in TI OS)
// 0xD1A881: Start of UserMem. 64K for code, data, ro data
// size_t os_MemChk(void **free) size and position of free ram area
// Or we could create a VarApp in RAM with no real data inside and use this area for temporary storage.
// 0xD40000: Start of VRAM. 320x240x2 bytes = 153600 bytes.
// half may be used in 8 bits palette mode (graphx)
// half=0x12C00
// ;safeRAM Locations
// pixelShadow		equ 0D031F6h ; 8400 bytes
// pixelShadow2		equ 0D052C6h ; 8400 bytes
// cmdPixelShadow		equ 0D07396h ; 8400 bytes
// plotSScreen		equ 0D09466h ; 21945 bytes	; Set GraphDraw Flag to redraw graph if used
//saveSScreen		equ 0D0EA1Fh ; 21945 bytes	; Set GraphDraw Flag to redraw graph if used
//cursorImage		equ 0E30800h ; 1020 bytes
#include "k_csdk.h"
#include "focus.h"
#include "ui_gfx.h"
#include "ui_fontdata.h"
#include <ti/getkey.h>
#include <ti/getcsc.h>
#include <ti/screen.h>
#include <ti/flags.h>
#include <ti/vars.h>
#include <ti/info.h>
#include <sys/power.h>
#include <sys/rtc.h> // boot_GetTime(uint8_t *seconds, uint8_t *minutes, uint8_t *hours), boot_SetTime(uint8_t seconds, uint8_t minutes, uint8_t hours)
#include <sys/timers.h>
#include <sys/lcd.h>
// #include "graphic.h"
#include <string.h>
#include <debug.h>
#include <time.h>
#ifdef FLOWCE_EVO
#include "evo_api.h"
#include "evo_runtime.h"
#endif
#define FILENAME_MAXRECORDS 32
#define FILENAME_MAXSIZE 9
static char os_filenames[FILENAME_MAXRECORDS][FILENAME_MAXSIZE];

static inline int sdk_rgb(int a, int b, int c) {
  return (((a*32)/256)<<11) | (((b*64)/256)<<5) | ((c*32)/256);
}

void sdk_init(){
  gfx_Begin();
  // 128-254 arc-en-ciel? 255 should remain white
}

void sdk_end(){
  dbg_printf("SDK End\n");
  gfx_End();
}

void clear_screen(void){
  vGL_setArea(0,0,VIR_LCD_PIX_W,VIR_LCD_PIX_H,GL_WHITE);
}

static int alpha=0,alphalock=0,prevalpha=0,shift=0;
int handle_f5(){
  if (alphalock)
    alphalock=3-alphalock;
  else
    alphalock=2;
  alpha=1;
  return alpha;
}

#define kb_On (*(volatile uint8_t*)0xF00020 & 1)
#define kb_ClearOnLatch() ((*(volatile uint8_t*)0xF00028) = 1)

// getkey polls (test harness: tools/emu waits for this counter to move = ready for the next key)
volatile unsigned getkey_polls;
volatile char getkey_console; // the console's own wait (Console_GetKey): work ahead is allowed then (focus_warm)
static char lcd_off; // turned off by getkey (2: 2nd ON, 1: idle): the next ON turns the screen on
// Keys read while drawing (key_waiting, key_latch), returned in order by the next getkeys: drawing
// that checks between steps loses no key (os_GetCSC only sees a key still down when it is called).
// Up to 4: keys typed every 0.25 s while a menu card opened for 0.6 s were all kept.
static unsigned char key_q[4], key_n;
static unsigned char key_pop(void){
  const unsigned char k=key_q[0];
  for (unsigned char i=1;i<key_n;++i) key_q[i-1]=key_q[i];
  --key_n;
  return k;
}
static void key_push(void){
  if (key_n<sizeof(key_q)){
    const unsigned char k=os_GetCSC();
    if (k) key_q[key_n++]=k;
  }
}
int key_waiting(void){
  if (!key_n){
    key_push();
    ++getkey_polls;
  }
  return key_n?key_q[0]:0;
}
void key_discard(void){ if (key_n) key_pop(); } // the key that skipped an animation is not typed
// key_waiting() unseen by the test harness (getkey_polls stays), also behind keys already kept: a
// card opening for longer than a key press (the calculus card, 0.5 s: F2 then 1 lost the 1)
void key_latch(void){ key_push(); }
// the next key kept closes a card of n items whatever is chosen on it: enter, clear, or an item's digit
// (not under 2nd or alpha; the arrows, 0 and the menu keys are the card's own business): the rest
// of the card need not be drawn
int key_closes_card(int n){
  static const unsigned char dig[9]={sk_1,sk_2,sk_3,sk_4,sk_5,sk_6,sk_7,sk_8,sk_9};
  key_push();
  if (!key_n || shift || alpha) return 0;
  const unsigned char k=key_q[0];
  if (k==sk_Enter || k==sk_Annul) return 1;
  for (int i=0;i<9 && i<n;++i) if (k==dig[i]) return 1;
  return 0;
}
#ifndef FLOWCE_EVO // (evo/app/sys.c)
// (the OS leaves the keypad in its "any key" mode, where the rows are not valid: scanned once first,
// as keypadc's kb_Scan, then the OS's mode again)
void kb_scan(void){
  volatile unsigned char * const m=(volatile unsigned char *)0xF50000;
  __asm__ volatile("di");
  const unsigned char m0=*m&3;
  *m=2;
  while (*m&3) ;
  *m=m0;
  __asm__ volatile("ei");
}
#endif
// Left or right held on the console: repeated after 0.3 s, then every 70 ms (the OS: 0.5 s, 95 ms). k: the
// key just read, 0 if none; returns the key to use
static unsigned char arrow;     // the one held, 0: none
static long arrow_t0,arrow_t;   // when it was pressed, when it repeats next
#ifdef FLOWCE_EVO
static char slow;               // at the CE's OS's pace: all but left and right on the console
static char arrow_alpha;        // a character: alpha as it was pressed
char getkey_text;
// k types a character (not a template, which would nest, nor an operator): it repeats where text is typed, never in a
// menu, where a held digit would choose in one card after the other
static int types_char(int k){
  if (shift || !(getkey_console || getkey_text)) return 0;
  if (alpha) return (k>=sk_Add && k<=sk_Math && k!=sk_Annul && k!=sk_Vars && k!=sk_Stat && k!=sk_GraphVar) || k==sk_TglExact;
  static const unsigned char c[]={sk_0,sk_1,sk_2,sk_3,sk_4,sk_5,sk_6,sk_7,sk_8,sk_9,sk_DecPnt,sk_LParen,sk_RParen,sk_GraphVar};
  return k && memchr(c,k,sizeof(c));
}
#else
enum { slow=0 };
#endif
enum { ARROW_WAIT=9830, ARROW_NEXT=2294, OS_WAIT=14746, OS_NEXT=3113 }; // 0.3 s, 70 ms, 0.45 s (the OS repeats no sooner)
static __attribute__((noinline)) int arrow_hold(int k){
  const long t=(long)(clock)();
  if (arrow){
#ifdef FLOWCE_EVO // (its OS repeats no key: here also up, down and del, at the CE's pace, on every screen, and characters)
    if (!evo_held(arrow)) arrow=0;
#else
    kb_scan();
    if (!getkey_console || !(kb_row(7)&(arrow==sk_Left?2:4))) arrow=0;
    else if (k==arrow && t-arrow_t0>OS_WAIT) k=0; // (the OS's repeat; sooner, a second quick press)
#endif
  }
  if (arrow && !k && t-arrow_t>=0){
    arrow_t=t+(slow?OS_NEXT:ARROW_NEXT);
#ifdef FLOWCE_EVO
    if (arrow_alpha && !alphalock) alpha=arrow_alpha; // (one letter's alpha, again)
#endif
    return arrow;
  }
  if (k) arrow=0;
  if ((k==sk_Left || k==sk_Right) && getkey_console && !shift && !alpha){
    arrow=(unsigned char)k; arrow_t0=t; arrow_t=t+ARROW_WAIT;
#ifdef FLOWCE_EVO
    slow=arrow_alpha=0;
#endif
  }
#ifdef FLOWCE_EVO
  else if ((((k>=sk_Down && k<=sk_Up) || k==sk_Del) && !shift && (!alpha || alphalock)) || types_char(k)){
    arrow=(unsigned char)k; arrow_t0=t; arrow_t=t+16384; slow=1; arrow_alpha=types_char(k)?alpha:0;
  }
#endif
  return k;
}
// a TI-83 Premium CE (the boot code's hardware type 1; KhiCAS's 83 build: FRANCAIS): its keyboard has
// trig, resol and frac where the TI-84 Plus CE has sin, cos and tan, pi on 2nd trig
int sdk_ti83(void){
#ifdef FLOWCE_EVO
  return 0;
#else
  static signed char m=-1;
  if (m<0){
    const system_info_t * i=os_GetSystemInfo();
    m=i && i->hardwareType==1;
  }
  return m;
#endif
}
static char typed; // a key was pressed since the start
int getkey(int allow_suspend){
  sync_screen();
  display_time();//statusline(0);
#ifdef FLOWCE_EVO
  if (evo_off) return evo_quit(); // (2nd ON: each screen closes, then the console saves and quits)
#endif
  for (;;){
    int i=0,j=0,joff=10000;
#ifdef FLOWCE_EVO
    char away=0;
#endif
    for (;!i;j++){
#ifdef FLOWCE_EVO // shortcut: FlowCE does not turn the Evo off by itself, when the SDK has a call for it (2nd ON leaves FlowCE: sys.c)
      if (j==joff){ // (no key for 100 s: what is new is saved, once until the next key)
        if (getkey_console && !away) idle_save();
        away=1; j=5120; // (still away: focus_idle)
      }
#else
      if (kb_On || j==joff
          //&& allow_suspend
          ){
        dbg_printf("on pressed\n");
        if (shift || j==joff){
          boot_TurnOff();
          lcd_off=j==joff?1:2; // (else 2nd ON: kb_On reads cleared once boot_TurnOff returns)
          shift=false;
        }
        else if (kb_On){
          if (lcd_off){ // the ON that wakes it (boot_TurnOn on a calculator already on reset the
            boot_TurnOn(); // LCD to 16 bpp: the 8 bpp screen flashed garbled, the user saw white)
            lcd_Control = 0b100100100111; // 8bpp like graphx
            if (lcd_off==2 && getkey_console)
              focus_wake(); // (turned off by hand at the console: the start screen again)
            lcd_off=0;
            os_GetCSC(); // (the last key pressed while off)
          }
          j=0;
          display_time();
        }
        kb_ClearOnLatch();
        os_wait_1ms(100);
        continue;
      }
#endif
      if (j<joff && !lcd_off){ // (off: a key pressed in a bag was typed)
        if ((j&0x3ff)==0x3ff)
          display_time();
        if ((j&0x1ff)==0x1ff)
          focus_idle(j>5000);
        else if ((j>=0x1f || !typed) && (j&3)==3 && getkey_console) // (0.3 s after a key, then every 40 ms: a menu opened before it is laid out takes 0.4 s, not 0.15)
          focus_warm();
        i=key_n?key_pop():os_GetCSC();
#ifdef FLOWCE_EVO
        if (evo_off) return evo_quit();
#endif
        if (arrow || i) i=arrow_hold(i);
        if (i) typed=1;
        ++getkey_polls;
      }
      os_wait_1ms(10);      
    }
    int decal=(alpha>>1)<<5; // 0 or 32 for upper or lowercase
    int Alpha=alpha,Shift=shift;
#ifdef FLOWCE_EVO // its letters are elsewhere: D ^, H /, M *, R -, W +, " its exact/decimal key (F4 here: the forms), B n/d
    if (Alpha){
      static const unsigned char at[]={sk_Power,'D',sk_Div,'H',sk_Mul,'M',sk_Sub,'R',sk_Add,'W',sk_TglExact,'"'};
      for (unsigned n=0;n<sizeof(at);n+=2) if (i==at[n]){
        shift=0; prevalpha=alpha; if (!alphalock) alpha=0;
        return at[n+1]=='"'?'"':KEY_CHAR_A+(at[n+1]-'A')+decal;
      }
    }
    else if (i==sk_TglExact){ shift=0; prevalpha=0; return Shift?KEY_CHAR_RECIP:KEY_CTRL_F4; }
    else if (i==sk_Matrice && !Shift){ prevalpha=0; return KEY_CHAR_NDFRAC; }
    else if (Shift){ // (what is printed above + - * / stayed where it was, the keys moved up one; the matrices are above vars, angle above n/d: the settings have it)
      static const struct { unsigned char k; unsigned short to; } at[]={{sk_Power,KEY_CHAR_POWROOT},{sk_Div,KEY_CHAR_PI},{sk_Mul,KEY_CHAR_E+32},
        {sk_Sub,KEY_CHAR_LBRCKT},{sk_Add,KEY_CHAR_RBRCKT},{sk_Vars,KEY_CHAR_MAT},{sk_Matrice,KEY_CTRL_SETUP}};
      for (unsigned n=0;n<sizeof(at)/sizeof(*at);++n) if (i==at[n].k){ shift=0; prevalpha=0; return at[n].to; }
    }
#endif
    shift=0; prevalpha=alpha;
    if (!alphalock)
      alpha=0;
    switch (i){
    case sk_Fx:
      return Alpha?KEY_CTRL_F11:Shift?KEY_CTRL_F6:KEY_CTRL_F1;
    case sk_Fenetre:
      return Alpha?KEY_CTRL_F12:Shift?KEY_CTRL_F7:KEY_CTRL_F2;
    case sk_Zoom:
      return Alpha?KEY_CTRL_F13:Shift?KEY_CTRL_F8:KEY_CTRL_F3;      
    case sk_Trace:
      return Alpha?KEY_CTRL_F14:Shift?KEY_CTRL_F9:KEY_CTRL_F4;      
    case sk_Graph:
      return Alpha?KEY_CTRL_F15:Shift?KEY_CTRL_F10:KEY_CTRL_F5;      
    case sk_Mode:
      return Shift?KEY_CTRL_QUIT:KEY_CTRL_SETUP;
    case sk_Del:
      return Shift?KEY_CTRL_PASTE:KEY_CTRL_DEL;
    case sk_GraphVar: // (TI-83 Premium CE: undo with 2nd too, as KhiCAS's 83 build)
      if (sdk_ti83()) return Shift||Alpha?KEY_CTRL_UNDO:KEY_CTRL_XTT;
      return Alpha?KEY_CTRL_UNDO:(Shift?KEY_EQW_TEMPLATE:KEY_CTRL_XTT);
    case sk_Stat:
      return Shift?KEY_CHAR_LIST:KEY_CTRL_STATS;
    case sk_Right:
      return Shift?KEY_SHIFT_RIGHT:KEY_CTRL_RIGHT;
    case sk_Left:
      return Shift?KEY_SHIFT_LEFT:KEY_CTRL_LEFT;
    case sk_Up:
      return Shift?KEY_CTRL_PAGEUP:KEY_CTRL_UP;
    case sk_Down:
      return Shift?KEY_CTRL_PAGEDOWN:KEY_CTRL_DOWN;
    case sk_Enter:
      return Shift?KEY_CHAR_CR:KEY_CTRL_EXE;    
    case sk_Alpha:
      if (alphalock){
        alpha=alphalock=0;
      }
      else {
        if (Shift)
          alphalock=alpha=2;
        else {
          alpha=2;
          if (prevalpha)
            alphalock=alpha=prevalpha;            
        }
      }
      return KEY_CTRL_ALPHA; // continue;
    case sk_2nd:
      if (alphalock)
        alpha=3-alpha; // maj <> min
      else
        shift=!Shift;
      return KEY_CTRL_SHIFT; // continue;
    case sk_Math: // 2nd MATH (TEST on the keyboard): '=' directly, for x^2-4=0 and f(x)=...
      return Alpha?KEY_CHAR_A+decal:(Shift?KEY_CHAR_EQUAL:KEY_CTRL_SYMB);
    case sk_Matrice:
      return Alpha?KEY_CHAR_B+decal:KEY_CHAR_MAT;
    case sk_Prgm:
      return Alpha?KEY_CHAR_C+decal:(Shift?KEY_CTRL_F15:KEY_CTRL_PRGM);
    case sk_Vars:
      return KEY_CTRL_VARS;
    case sk_Annul:
      return Shift?KEY_CTRL_AC:KEY_CTRL_EXIT;
    case sk_TglExact:
      return Alpha?KEY_CHAR_D+decal:'\t';
    case sk_Sin: // (TI-83 Premium CE: trig, the six functions to choose as KhiCAS's 83 build; 2nd: pi)
      if (sdk_ti83() && !Alpha && !Shift){
        const int k=focus_trig();
        if (k) return k;
        continue; // (none chosen: the next key)
      }
      return Alpha?KEY_CHAR_E+decal:Shift?(sdk_ti83()?KEY_CHAR_PI:KEY_CHAR_ASIN):KEY_CHAR_SIN;
    case sk_Cos: // (resol: the Solve commands; 2nd: apps, as the 84's apps key)
      if (sdk_ti83()) return Alpha?KEY_CHAR_F+decal:(Shift?KEY_CHAR_MAT:KEY_CTRL_SOLVE);
      return Alpha?KEY_CHAR_F+decal:(Shift?KEY_CHAR_ACOS:KEY_CHAR_COS);
    case sk_Tan: // (frac: a fraction)
      if (sdk_ti83()) return Alpha?KEY_CHAR_G+decal:KEY_CHAR_NDFRAC;
      return Alpha?KEY_CHAR_G+decal:(Shift?KEY_CHAR_ATAN:KEY_CHAR_TAN);
    case sk_Power: // (TI-83 Premium CE: pi is 2nd trig)
      return Alpha?KEY_CHAR_H+decal:(Shift&&!sdk_ti83()?KEY_CHAR_PI:KEY_CHAR_POW);
    case sk_Square:
      return Alpha?KEY_CHAR_I+decal:Shift?KEY_CHAR_ROOT:KEY_CHAR_SQUARE;
    case sk_Comma:
      return Alpha?KEY_CHAR_J+decal:Shift?KEY_CHAR_E:KEY_CHAR_COMMA;      
    case sk_LParen:
      return Alpha?KEY_CHAR_K+decal:Shift?KEY_CHAR_LBRACE:KEY_CHAR_LPAR;      
    case sk_RParen:
      return Alpha?KEY_CHAR_L+decal:Shift?KEY_CHAR_RBRACE:KEY_CHAR_RPAR;      
    case sk_Div:
      return Alpha?KEY_CHAR_M+decal:Shift?KEY_CHAR_E+32:KEY_CHAR_DIV;
    case sk_Log:
      return Alpha?KEY_CHAR_N+decal:Shift?KEY_CHAR_EXPN10:KEY_CHAR_LOG;
    case sk_7:
      return Alpha?KEY_CHAR_O+decal:Shift?KEY_LIST7:KEY_CHAR_7;
    case sk_8:
      return Alpha?KEY_CHAR_P+decal:Shift?KEY_LIST8:KEY_CHAR_8;
    case sk_9:
      return Alpha?KEY_CHAR_Q+decal:Shift?KEY_LIST9:KEY_CHAR_9;
    case sk_Mul:
      return Alpha?KEY_CHAR_R+decal:Shift?KEY_CHAR_LBRCKT:KEY_CHAR_MULT;
    case sk_Ln:
      return Alpha?KEY_CHAR_S+decal:Shift?KEY_CHAR_EXPN:KEY_CHAR_LN;
    case sk_4:
      return Alpha?KEY_CHAR_T+decal:Shift?KEY_LIST4:KEY_CHAR_4;
    case sk_5:
      return Alpha?KEY_CHAR_U+decal:Shift?KEY_LIST5:KEY_CHAR_5;
    case sk_6:
      return Alpha?KEY_CHAR_V+decal:Shift?KEY_LIST6:KEY_CHAR_6;
    case sk_Sub:
      return Alpha?KEY_CHAR_W+decal:Shift?KEY_CHAR_RBRCKT:KEY_CHAR_MINUS;
    case sk_Store:
      return Alpha?KEY_CHAR_X+decal:Shift?KEY_SHIFT_ANS:KEY_CHAR_STORE;
    case sk_1:
      return Alpha?KEY_CHAR_Y+decal:Shift?KEY_LIST1:KEY_CHAR_1;
    case sk_2:
      return Alpha?KEY_CHAR_Z+decal:Shift?KEY_LIST2:KEY_CHAR_2;
    case sk_3:
      return Alpha?KEY_CHAR_THETA:Shift?KEY_LIST3:KEY_CHAR_3;
    case sk_Add:
      return Alpha?'"':KEY_CHAR_PLUS;
    case sk_0:
      return Alpha?KEY_CHAR_SPACE:Shift?KEY_CTRL_CATALOG:KEY_CHAR_0;
    case sk_DecPnt:
      return Alpha?':':Shift?KEY_CHAR_I+32:'.';
    case sk_Chs:
      return Alpha?'?':Shift?KEY_CHAR_ANS:KEY_CHAR_PMINUS;
    default:
      return i;
    }
  }
}
// 2nd quit away from the console goes home: a screen that knows the key acts on it, the ones under it (and those
// that do not) get clear until the console waits for a key again
void GetKey(int * key){
  static unsigned char home;
  if (getkey_console) home=0;
  if (home){ --home; *key=KEY_CTRL_EXIT; return; }
  *key=getkey(0);
#ifdef FLOWCE_EVO
  getkey_text=0;
#endif
  if (*key==KEY_CTRL_QUIT && !getkey_console) home=30; // (30: no screen is that deep)
}
int iskeydown(int key){
#ifdef FLOWCE_EVO
  return 0;
#else
  return kb_Data[1] == key;
#endif
}

// if (kb_On) ...
void enable_back_interrupt(){
}
void disable_back_interrupt(){
}
void lock_alpha(){
  alpha=2; alphalock=1;
  shift=0;
  statusflags();
}
void reset_kbd(){
  shift=alpha=alphalock=0;
  statusflags();
}
int GetSetupSetting(int k){
  if (k!=0x14) return -1;
  if (!alpha) return shift?1:0;
  if (!alphalock) return alpha==2?8:4;
  return alpha==2?0x88:0x84;
}

void os_wait_1ms(int ms){
  msleep(ms); // delay(ms)?
}
double millis(){
  return rtc_Days*86400.0+rtc_Hours*3600.+rtc_Minutes*60.+rtc_Seconds;
}
#ifdef FLOWCE_EVO
static int radians=1;
int os_set_angle_unit(int mode){ radians=mode!=0; return true; }
int os_get_angle_unit(){ return radians; }
extern volatile char oom_soft; // (evo/app/sys.c: malloc returns 0 when memory is short)
// The archive's files, which all apps share: 1 to 8 capitals or digits. FlowCE's own two, and the sessions saved under a name, marked as the CE's
// ("XCAS", 0); any other file is left alone. A script is a Python AppVar ("PYCD") or a plain text.
static const char * evo_name(const char * f){ // 0: no such name
  static char n[9];
  int i=0;
  if (!strcmp(f,"session") || !strcmp(f,"session.xw")) return "FLOWCES";
  if (!strcmp(f,"FocusUI")) return "FLOWCEU";
  for (;i<8 && f[i] && f[i]!='.';++i){
    const char c=f[i]>='a' && f[i]<='z'?f[i]-32:f[i];
    if (!(c>='A' && c<='Z') && !(i && c>='0' && c<='9')) return 0;
    n[i]=c;
  }
  n[i]=0;
  return i && strncmp(n,"FLOWCE",6)?n:0;
}
static bool evo_own(const char * n){ return !strncmp(n,"FLOWCE",6); }
static const char * evo_kind(const char * p,u32 l){ // the CE's extension for a file, 0: another app's
  if (l>5 && !memcmp(p,"XCAS",5)) return "xw";
  if (l>5 && (!memcmp(p,"PYCD",4) || !memcmp(p,"PYSC",4))) return "py";
  if (!l || l>32000) return 0;
  for (u32 i=0;i<l;++i) if ((unsigned char)p[i]<32 && p[i]!='\n' && p[i]!='\r' && p[i]!='\t' && (p[i] || i<l-1 || !i)) return 0;
  return "py";
}
int read_file_size;
const char * read_file(const char * filename){
  static char * text; // a script's, with a 0 at its end
  const char * const n=evo_name(filename),* const ext=strchr(filename,'.'); u32 l=0;
  const char * p=n?(const char *)evo_api()->file_find(n,&l):0;
  if (!p || !l) return 0;
  if (!evo_own(n)){
    const char * const k=evo_kind(p,l);
    if (!k || (ext && strcmp(ext+1,k))) return 0;
    if (*k=='p'){
      const u32 dx=(unsigned char)p[4],skip=l<6 || (memcmp(p,"PYCD",4) && memcmp(p,"PYSC",4))?0:dx?6+dx:5; // (dx: the name it had on the computer)
      if (skip>=l) return 0;
      free(text); oom_soft=1; text=(char *)malloc(l-skip+1); oom_soft=0;
      if (!text) return 0;
      memcpy(text,p+skip,l-skip); text[l-skip]=0;
      read_file_size=l-skip;
      return text;
    }
    p+=5; l-=5;
  }
  if (!l || p[l-1]) return 0; // (FlowCE's end with a 0)
  read_file_size=l;
  return p;
}
int file_exists(const char * filename){ return read_file(filename)?1:0; }
bool session_guard(bool on){ return on && evo_api()->key_down(K_DEL); } // (a session that ends the app at each start: DEL held skips it)
bool session_aside(void){ return false; }
static const char * evo_failed;
const char * write_failed(void){ return evo_failed; }
int write_file(const char * filename,const char * s,int len){
  const char * const n=evo_name(filename); u32 l=0;
  evo_failed="Name: letters, then digits";
  if (!n) return false;
  if (!len) len=strlen(s)+1;
  const char * const old=(const char *)evo_api()->file_find(n,&l);
  const int tag=evo_own(n)?0:5;
  evo_failed="Name used by another app";
  if (old && tag && (l<=5 || memcmp(old,"XCAS",5))) return false;
  if (old && l==(u32)len+tag && !memcmp(old+tag,s,len)) return true; // (the flash wears)
  evo_failed="Not saved: archive full";
  if (!tag) return !evo_api()->file_write(n,s,len); // (without room, the old one is kept)
  oom_soft=1; char * const b=(char *)malloc(len+tag); oom_soft=0;
  if (!b){ evo_failed="Not saved: memory full"; return false; }
  memcpy(b,"XCAS",5); memcpy(b+tag,s,len);
  const bool ok=!evo_api()->file_write(n,b,len+tag);
  free(b);
  return ok;
}
int os_file_browser(const char ** filenames,int maxrecords,const char * extension,int storage){
  static char names[32][9]; // (fileBrowser's)
  u32 at=0,l; int k=0; const void * p;
  while (k<maxrecords && k<31 && (p=evo_api()->file_next(&at,names[k],&l))){
    const char * const kind=evo_own(names[k])?0:evo_kind((const char *)p,l);
    if (kind && !strcmp(kind,extension+2)){ filenames[k]=names[k]; ++k; }
  }
  return k;
}
#else
int os_set_angle_unit(int mode){
  if (mode) os_ResetFlag(TRIG,DEGREES); else os_SetFlag(TRIG,DEGREES);
  return true;
}

int os_get_angle_unit(){
  const int i=os_TestFlag(TRIG,DEGREES);
  return i?0:1;
}

int file_exists(const char * filename){
  int archived=0;
  var_t * ptr_=os_GetAppVarData(filename,&archived);
  dbg_printf("file exists name=%s ptr=%x archived=%i\n",filename,ptr_,archived);
  if (!ptr_)
    return 0;
  return archived?2:1;
}

int read_file_size; // the last read_file's bytes
const char * read_file(const char * filename){
  int l=strlen(filename);
  char var[9]={0};
  strncpy(var,filename,8);
  for (--l;l>0;--l){
    if (filename[l]=='.'){
      if (l<9)
        var[l]=0;
      break;
    }
  }
  int archived;
  var_t * ptr_=os_GetAppVarData(var,&archived);
  if (!ptr_)
    return 0;
  const char * ptrc = (const char*)ptr_->data;
  int s=ptr_->size;
  if (s>7){
    char subtype[8]={0};
    strncpy(subtype,ptrc,4); ptrc+=4;
    if (strncmp(subtype,"PYCD",4)==0 || strncmp(subtype,"PYSC",4)==0 || strncmp(subtype,"XCAS",4)==0 || strncmp(subtype,"TABL",4)==0){
      unsigned char dx = *ptrc; ++ptrc;
      if (dx>0){
        // skip desktop filename
        char buf[256]={0};
        strncpy(buf,ptrc,dx+1); ptrc+=dx+1;
        s -= 6+dx;
      }
      else
        s -= 5; // (the type and dx)
    }
  }
  if (s<=0)
    return 0;
  read_file_size=s;
  if (ptrc[s-1]==0)
    return ptrc; // if it ends with a 0, we are done
  // we must insure a final 0
  // without lcd, using os_MemChk
  char * ptr; int S=os_MemChk((void **)&ptr);
  if (s>=S)
    return 0;
  memcpy(ptr,ptrc,s);
  ptr[s]=0;
  return ptr;
}
// The session at the start: "sessload" exists while it is loaded. Still there at the next start, that load ended the app.
bool session_guard(bool on){ // (true: it was there)
  const bool was=file_exists("sessload")!=0;
  if (on && !was) os_CreateAppVar("sessload",1);
  if (!on && was) os_DelAppVar("sessload");
  return was;
}
// The session that did not load gets the name "sessold", in place (no memory needed), so the next save does not replace it.
// false: there is none, or it is archived (a save leaves that one alone)
bool session_aside(void){
  void * entry,* data;
  if (file_exists("session")!=1 || file_exists("sessold")==2) return false;
  if (file_exists("sessold")) os_DelAppVar("sessold");
  if (!os_ChkFindSym(OS_TYPE_APPVAR,"session",&entry,&data)) return false;
  unsigned char * p=(unsigned char *)entry; // (downwards: type, 2, address 3, length, name)
  if (p[-6]!=7 || p[-7]!='s' || p[-13]!='n') return false;
  p[-11]='o'; p[-12]='l'; p[-13]='d';
  return true;
}
int write_file(const char * filename,const char * s,int len){
  if (!len)
    len=strlen(s)+1;
  // find extension
  const char * ext=0;
  int l=strlen(filename);
  char var[32]={0};
  strncpy(var,filename,8);
  for (--l;l>0;--l){
    if (filename[l]=='.'){
      ext=filename+l+1;
      if (l<9)
        var[l]=0;
      break;
    }
  }
  // first erase filename
  const int i=file_exists(var);
  if (i==2)
    return 0; // appvar in archive should be unarchived first (file.cc says so)
  int effsize=len;
  bool ispy=false,isxw=false,istab=false,with_filename=false;
  if (ext){
    ispy=strncmp(ext,"py",2)==0;
    isxw=strncmp(ext,"xw",2)==0;
    istab=strncmp(ext,"tab",3)==0;
    effsize += 5; // 4 + 1 byte for size of filename
    if (with_filename)
      effsize += strlen(filename)+1;
  }
  void * fr;
  int room=os_MemChk(&fr)-32; // (its size word and its entry in the OS's table)
  if (i==1){
    int archived;
    room+=((var_t *)os_GetAppVarData(var,&archived))->size;
  }
  if (effsize>room)
    return false; // (the old one is kept)
  if (i==1)
    os_DelAppVar(var);
  var_t * ptr_=os_CreateAppVar(var, effsize);
  if (!ptr_){
    dbg_printf("Unable to write appvar %s\n",var);
    return false;
  }
  char * ptrc = (char*)ptr_->data;
  if (ispy || isxw || istab){
    strncpy(ptrc,istab?"TABL":(isxw?"XCAS":"PYCD"),4); ptrc+=4;
    if (with_filename){
      *ptrc=strlen(filename)+1;
      ++ptrc;
      strncpy(ptrc,filename,strlen(filename)); ptrc+=strlen(filename);
    }
    else {
      *ptrc=0;
      ++ptrc;
    }
  }
  memcpy(ptrc,s,len);
  return true;
}

static inline bool isalpha(char c) {
  return (c>='a' && c<='z') || (c>='A' && c<='Z');
}

int os_file_browser(const char ** filenames,int maxrecords,const char * extension,int storage){
  if (extension && extension[0]=='*' && extension[1]=='.')
    extension+=2;
  if (maxrecords>FILENAME_MAXRECORDS)
    maxrecords=FILENAME_MAXRECORDS;
  void * ptr=os_GetSymTablePtr();
  int cur=0;
  while (cur<maxrecords && ptr){
    uint24_t type, l;
    char s[16]={0};
    char * dataptr = NULL;
    char * ext = NULL;
    const uint8_t * ptr2 = (uint8_t*)ptr - 1;
    ptr = os_NextSymEntry(ptr, &type, &l, s, (void**)&dataptr);
    if (l >= FILENAME_MAXSIZE || !dataptr || !isalpha(s[0]) || type != 21 || *ptr2)
      continue;
    s[l] = '\0';
    var_t * ptr_=os_GetAppVarData(s,0);
    dataptr = (char*)(ptr_->data - 2);
    // if type==21 dataptr[1]*256+dataptr[0]==size, then data
    // xcas session begins with 4 bytes size, on the 83 should be 00 00 xx xx
    if (type==21 && dataptr[2]==0 && dataptr[3]==0)
      ext="xw";
    // python app, starts with 2 bytes size, "PYCD" or "PYSC"
    // the script ifself begins at data.begin() + 6 + scriptOffset
    // where scriptOffset = dataptr[6] + 1
    if (!ext){
      if (strncmp(&dataptr[2],"PYCD",4)==0 || strncmp(&dataptr[2],"PYSC",4)==0)
        ext="py";
      else if (strncmp(&dataptr[2],"XCAS",4)==0)
        ext="xw";
      else if (strncmp(&dataptr[2],"TABL",4)==0)
        ext="tab";
      else { // extension from filename _xw or _py or _...
        for (uint24_t j = l - 1;j>0;--j){
          if (s[j]=='_'){
            ext=s+j+1;
            break;
          }
        }
      }
    }
    if (ext && strcmp(ext,extension)==0){
      strncpy(os_filenames[cur],s,FILENAME_MAXSIZE);
      filenames[cur]=os_filenames[cur];
      ++cur;
    }
  }
  return cur;
}
#endif
// gfx_Begin, gfx_SetDrawBuffer(); gfx_End
// GFX_LCD_WIDTH, HEIGHT, gfx_vbuffer=LCD RAM buffer 76800 bytes
// gfx_vram Total of 153600 bytes in size = 320x240x2
// gfx_SetDrawBuffer()gfx_SetDrawScreen()
// uint8_t gfx_SetColor(uint8_t index)
// gfx_SetPixel(uint24_t x, uint8_t y)
// uint8_t gfx_GetPixel(uint24_t x, uint8_t y)
// gfx_FillRectangle(int x, int y, int width, int height)
// gfx_FillRectangle_NoClip(uint24_t x, uint8_t y, uint24_t width, uint8_t height)
// gfx_Wait(void)
// gfx_PrintStringXY(const char *string, int x, int y)
//gfx_SetTextFGColor(uint8_t color)
// gfx_SetTextScale(uint8_t width_scale, uint8_t height_scale)
// gfx_SetTextConfig
void sync_screen(){
#ifdef FLOWCE_EVO
  evo_sync();
#endif
}

int convertcolor(int c){
  // convert 16 bits to default palette
  c &= 0xffff;
  const int r=(c>>11)&0x1f,g=(c>>5)&0x3f,b=c&0x1f;
  const int R = ((r>>3)<<5) | ((g>>3)<<2) | (b>>3);
  return R;
}

int convertbackcolor(int c){
  c &= 0x7f;
  int r=(c>>5)&0x3,g=(c>>2)&0x7,b=c&0x3;
  r <<= 3; g <<= 3; b <<= 3;
  const int R = (r<<11) | (g<<5) | b;
  return R;
  
}

  void os_set_pixel(int x,int y,int c){
    vGL_set_pixel(x,y,convertcolor(c));
  }

void os_fill_rect(int x,int y,int w,int h,int c){
  if (x<0){
    w+=x;
    x=0;
  }
  if (y<0){
    h+=y;
    y=0;
  }
  vGL_setArea(x,y,x+w,y+h,convertcolor(c));
}
int os_get_pixel(int x,int y){
  return convertbackcolor(vGL_get_pixel(x,y));
}

// text of draw_string (and of giac's own screens, which the app does not open), in the interface's font
int os_draw_string_small(int x,int y,int c,int bg,const char * s,int fake){
  const int w=ui_text_width(&ui_tr10,s,-1);
  y+=STATUS_AREA_PX;
  if (!fake){
    const unsigned char b=convertcolor(bg),f=convertcolor(c),r[4]={b,b,f,f};
    vGL_setArea(x,y,x+w,y+13,b);
    ui_noclip();
    ui_draw_text(&ui_tr10,s,-1,x,y+10,r,0);
  }
  return x+w;
}
int os_draw_string_medium(int x,int y,int c,int bg,const char * s,int fake){
  return os_draw_string_small(x,y,c,bg,s,fake);
}
int os_draw_string(int x,int y,int c,int bg,const char * s,int fake){
  return os_draw_string_small(x,y,c,bg,s,fake);
}

int os_key_flags(void){ // for the Focus status bar: 1 2nd, 2 alpha, 4 alpha lock, 8 lowercase
  return (shift?1:0)|(alpha?2:0)|(alphalock?4:0)|(alpha==2?8:0);
}
static const int statuscolor=2016;
void statuslinemsg(const char * msg,int warncolor){
  focus_status_msg(msg);
}

void set_time(int h,int m){
#ifdef FLOWCE_EVO
  evo_api()->set_time(h,m);
#else
  uint8_t month;
  uint16_t year;
  uint8_t day_of_month;
  uint8_t s = rtc_Seconds;
  boot_GetDate(&day_of_month, &month, &year);
  boot_SetTime(s,m,h);
  boot_SetDate(day_of_month, month, year);
#endif
}

void get_time(int *h,int *m){
  *h=rtc_Hours;
  *m=rtc_Minutes;
}

void display_time(){

}

void statusflags(){
  focus_status();
}
void statusline(int mode){
  statusflags();
  if (mode==0)
    return;
  sync_screen();
}
