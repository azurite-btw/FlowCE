/*
  Console Lib for CASIO fx-9860G
  by Mike Smith.
*/

#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdlib.h>
#include "calc.h"
#include <string>
#include <vector>
#if !defined std
#define std ustl
#endif
typedef char Char;
// Python syntax (giac's python2xcas): in the build without units and without steps (the makefile's
// FEATURE_DEFS)
#define FLOWCE_PYTHON 0

#define LARGEDOUBLE 3e38
#define lang 0 // English, for giac

  extern int xthetat;

  bool isalphanum(char c);
  bool isalpha(char c);
const char * paste_clipboard();
const char * select_var();
  void copy_clipboard(const std::string & s,bool status=true);
void set_xcas_status();
void console_disp_status(int keyflag);
  int confirm(const char * msg1,const char * msg2,bool acexit=false);
  bool confirm_overwrite();
  void invalid_varname();
  const char * keytostring(int key,int keyflag,bool py);
int print_msg12(const char * msg1,const char * msg2,int textY=40);
void insert(std::string & s,int pos,const char * add);
int inputline(const char * msg1,const char * msg2,std::string & s,bool numeric,int ypos=65);
  extern "C" int clip_ymin; // 0 or 24
  void draw_line(int x1, int y1, int x2, int y2, int color=0,unsigned short motif=0xffff);
  void draw_circle(int xc,int yc,int r,int color,bool q1=true,bool q2=true,bool q3=true,bool q4=true);
  void draw_arc(int xc,int yc,int rx,int ry,int color,double theta1,double theta2);
  void draw_arc(int xc,int yc,int rx,int ry,int color,double t1, double t2,bool q1,bool q2,bool q3,bool q4);
  void draw_filled_circle(int xc,int yc,int r,int color,bool left=true,bool right=true);
  void draw_rectangle(int x, int y, int width, int height, unsigned short color);
void draw_filled_polygon(std::vector< std::vector<int> > & L,int xmin=0,int xmax=384,int ymin=0,int ymax=218,int color=0);
  void draw_polygon(std::vector< std::vector<int> > & L,int color=0);
  void draw_filled_arc(int x,int y,int rx,int ry,int theta1_deg,int theta2_deg,int color=0,int xmin=0,int xmax=384,int ymin=0,int ymax=218,bool segment=false);

int giacmin(int a,int b);
int giacmax(int a,int b);

#define MAX_FILENAME_SIZE 32 // was 270

enum CONSOLE_SCREEN_SPEC{
  LINE_MAX = 64,
  LINE_DISP_MAX = 14,
  COL_DISP_MAX = 39,
  EDIT_LINE_MAX = 2048
};
#define CONSOLE_ROW_PX 15 // height of a console row (vfontsize in console.cc)

struct location{
  int x;
  int y;
};

enum CONSOLE_RETURN_VAL{
  CONSOLE_NEW_LINE_SET = 1,
  CONSOLE_SUCCEEDED = 0,
  CONSOLE_MEM_ERR = -1,
  CONSOLE_ARG_ERR = -2,
  CONSOLE_NO_EVENT = -3
};

enum CONSOLE_CURSOR_DIRECTION{
  CURSOR_UP,
  CURSOR_DOWN,
  CURSOR_LEFT,
  CURSOR_RIGHT,
  CURSOR_SHIFT_LEFT,
  CURSOR_SHIFT_RIGHT,
  CURSOR_ALPHA_UP,
  CURSOR_ALPHA_DOWN,
};

enum CONSOLE_LINE_TYPE{
  LINE_TYPE_INPUT=0,
  LINE_TYPE_OUTPUT=1,
  LINE_TYPE_CONT=2 // continuation row of a result drawn in 2D (see console_displine)
};

struct line{
  Char *str=nullptr;
  short int readonly;
  short int type;
  int start_col;
  int disp_len;
};
extern struct line * Line;
extern int Start_Line, Last_Line,editline_cursor;

extern struct location Cursor;


int Console_DelStr(Char *str, int end_pos, int n);
int Console_InsStr(Char *dest, const Char *src, int disp_pos);
int Console_GetActualPos(const Char *str, int disp_pos);
int Console_GetDispLen(const Char *str);
int Console_MoveCursor(int direction);
int Console_Input(const Char *str);
int Console_Output(const Char *str);
void Console_Clear_EditLine();
int Console_NewLine(int pre_line_type, int pre_line_readonly);
int Console_Backspace(void);
int Console_GetKey(void);
int Console_Init(void);
void console_displine(int i,int redraw_mode);
int Console_Disp(int redraw_mode); // bit0=0 means minimal redraw (current line only)
int Console_FMenu(int key);
// named by giac's own screens only (kdisplay.cc, kmisc.cc: draw_arc, draw_filled_arc, draw_filled_polygon, translate_fkey too), which the link drops: not defined here
const char * console_menu(int key,Char* cfg,int active_app);
const char * console_menu(int key,int active_app);
void Console_FMenu_Init(void);
const Char *Console_GetLine(void);
Char* Console_GetEditLine();
void dConsolePut(const char *);
void dConsolePutChar(const char );
void dConsoleRedraw(void);
extern int dconsole_mode;
extern int console_changed; // 1 if something new in history
extern char * session_script; // a script saved with the session: kept as it is (no editor here)
extern char session_filename[MAX_FILENAME_SIZE+1];
unsigned translate_fkey(unsigned input_key);
bool inputdouble(const char * msg1,double & d);
#endif
