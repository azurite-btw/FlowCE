#include <cmath>
#include <string>
#include <cstdio>
#include "console.h"
#include "menuGUI.h"
#include "textGUI.h"
#include "file.h"
#include "main.h"
#include <cstring>
#include <ti/sprintf.h>
#ifndef GIAC_FAKE
namespace xcas {
  bool eqws(char * s,bool eval);
}
#endif
#include <sys/lcd.h>
#if !defined std
#define std ustl
#endif
using namespace std;
#include "mathinput.h" // after "#define std ustl": its vector is uSTL's
#include <ctype.h>
#include "focus.h"
#include "mathedit.h"

//#define POPUP_PRETTY 1
#define POPUP_PRETTY_STR "Pretty print"

struct line * Line;
constexpr const int maxfmenusize=16;

char menu_f1[maxfmenusize]={0};
char menu_f2[maxfmenusize]={0};
char menu_f3[maxfmenusize]={0};
char menu_f4[maxfmenusize]={0};
char menu_f5[maxfmenusize]={0};
char menu_f6[maxfmenusize]={0};
// these menus are unused
static char menu_f7[maxfmenusize]={0};
static char menu_f8[maxfmenusize]={0};
static char menu_f9[maxfmenusize]={0};
static char menu_f10[maxfmenusize]={0};
static char menu_f11[maxfmenusize]={0};
static char menu_f12[maxfmenusize]={0};
static char menu_f13[maxfmenusize]={0};
static char menu_f14[maxfmenusize]={0};
static char menu_f15[maxfmenusize]={0};
static char menu_f16[maxfmenusize]={0};
static char menu_f17[maxfmenusize]={0};
static char menu_f18[maxfmenusize]={0};
static char menu_f19[maxfmenusize]={0};
static char menu_f20[maxfmenusize]={0};

static char * const FMenu_entries_name[]={
  menu_f1,
  menu_f2,
  menu_f3,
  menu_f4,
  menu_f5,
  menu_f6,
  menu_f7,
  menu_f8,
  menu_f9,
  menu_f10,
  menu_f11,
  menu_f12,
  menu_f13,
  menu_f14,
  menu_f15,
  menu_f16,
  menu_f17,
  menu_f18,
  menu_f19,
  menu_f20,
};

char session_filename[MAX_FILENAME_SIZE+1]="session";

struct location Cursor;
static Char *Edit_Line;
int Start_Line, Last_Line,editline_cursor;
static int Case;
int console_changed=0; // 1 if something new in history
int dconsole_mode=1; // 0 disables dConsole commands

#define Current_Line (Start_Line + Cursor.y)
#define Current_Col (Line[Cursor.y + Start_Line].start_col + Cursor.x)

// MathPrint-style input (mathinput.cc, mathinput_glue.cc): the edit line is shown as 2D math
// with the caret inside; editing stays on the 1D text (giac syntax), structure keys insert
// templates (/ -> /(), ^ -> ^(), sin -> sin()), arrows and Backspace follow the 2D layout.
extern const mi_metrics mi_device_metrics;
static bool console_input2d();
static const mi_metrics & edit_metrics();
static void console_set_caret(int p);
int console_caret();
static int input2d_rows=1; // rows of the 2D edit line at the last full redraw

int xthetat;

  int asc_sort_int(const void * vptr,const void *wptr){
    const vector<int> * v=(const vector<int> * )vptr;
    const vector<int> * w=(const vector<int> * )wptr;
    for (size_t i=0;i<v->size();++i){
      const int vi=(*v)[i];
      const int wi=(*w)[i];
      if (vi!=wi)
	return vi<wi?-1:1;
    }
    return 0;
  }

  int asc_sort_double(const void * vptr,const void *wptr){
    const vector<double> * v=(const vector<double> * )vptr;
    const vector<double> * w=(const vector<double> * )wptr;
    for (size_t i=0;i<v->size();++i){
      const double vi=(*v)[i];
      const double wi=(*w)[i];
      if (fabs(vi-wi)>1e-6*fabs(wi))
        return vi<wi?-1:1;
    }
    return 0;
  }

void raw_set_pixel(unsigned x,unsigned y,int c){
  if (x<0 || x>=LCD_WIDTH_PX || y<0 || y>=LCD_HEIGHT_PX)
    return;
  ((unsigned char *) lcd_Ram)[x+y*LCD_WIDTH_PX] = c;
}

  // L might be modified by closing the polygon
  void draw_filled_polygon(vector< vector<int> > &L,int xmin,int xmax,int ymin,int ymax,int color){
    color=convertcolor(color);
    int n=L.size();
    // close polygon if it is open
    if (L[n-1]!=L[0])
      L.push_back(L[0]);
    else
      n--;
    // ordered list of ymin,x,index (ordered by ascending ymin)
    vector< vector<int> > om(n,vector<int>(4)); // size==12K for n==384
    for (int j=0;j<n;j++){
      int y0=L[j][1],y1=L[j+1][1];
      om[j][0]=y0<y1?y0:y1;
      om[j][1]=y0<y1?L[j][0]:L[j+1][0];
      om[j][2]=j;
      om[j][3]=y0<y1?j:(j==n-1?0:j+1);
    }
    qsort(&om.front(),om.size(),sizeof(vector<int>),asc_sort_int);
    //stable_sort(om.begin(),om.end(),asc_sort_int_);
    // vreverse(om.begin(),om.end());
    vector<double> p(n); // inverses of slopes
    for (int j=0;j<n;j++){
      const double dx=L[j+1][0]-L[j][0];
      const double dy=L[j+1][1]-L[j][1];
      p[j]=dy==0?(dx>0?
                  1e38:-1e38
                  ):dx/dy;
    }
    // initialization, lowest horizontal that is crossing the polygon
    // y at ymin-1, that way lxj is initialized in the loop
    int y=om[0][0]-1,j,ompos=0;
    vector< vector<double> > lxj; // size about 12K for n==384
    // main loop
    for (;y<ymax;){
      if (y>=ymin){ // draw pixels for this horizontal frame
	const size_t lxjs=lxj.size();
	qsort(&lxj.front(),lxjs,sizeof(vector<double>),asc_sort_double);
	bool odd=false;
	vector<char> impair(lxjs);
	for (size_t k=0;k<lxjs;++k){
	  const int arete=lxj[k][1]; // edge L[arete]->L[arete+1]
	  const int y1=L[arete][1],y2=L[arete+1][1];
	  if (y!=y1 && y!=y2)
	    odd=!odd;
	  else {
	    const int ym=giacmin(y1,y2);
	    if ( y1!=y2 && (ym==y || ym==y)){
	      odd=!odd;
	    }
	  }
	  impair[k]=odd;
	}
	for (size_t k=0;k<lxjs;++k){
	  if (impair[k]){
	    int x1=giacmax(xmin,int(lxj[k][0]+.5));
	    const int x2=k==lxjs-1?xmax:giacmin(xmax,int(lxj[k+1][0]+.5));
	    for (;x1<=x2;++x1)
	      raw_set_pixel(x1,y,color);
	  }
	}
      } // end if y>=ymin
      y++;
      if (y>=ymax) break;
      // update lxj
      for (j=0;j<int(lxj.size());++j){
        const int k=lxj[j][1];
        if (y<=giacmax(L[k][1],L[k+1][1]))
          lxj[j][0] += p[k];
        else {
          lxj.erase(lxj.begin()+j);
          --j;
        }
      }
      // new edges
      for (j=ompos;j<n;++j){
	ompos=j;
	if (om[j][0]>y)
	  break;
	if (om[j][0]<y)
	  continue;
	vector<double> add(2,om[j][1]);
	add[1]=om[j][2];
	lxj.push_back(add);
      }
    } // end for (;y<ymax;)
  }

  void draw_polygon(vector< vector<int> > & v1,int color){
    //chk_freeze();
    if (v1.back()!=v1.front())
      v1.push_back(v1.front());
    const int n=v1.size()-1;
    for (int i=0;i<n;++i){
      const int x1=v1[i][0],y1=v1[i][1],x2=v1[i+1][0],y2=v1[i+1][1];
      draw_line(x1,y1,x2,y2,color);
    }
  }

void draw_circle(int xc,int yc,int r,int color,bool q1,bool q2,bool q3,bool q4){
  color=convertcolor(color);
  int x=0,y=r,delta=0;
  while (x<=y){
    if (q4){
      raw_set_pixel(xc+x,yc+y,color);
      raw_set_pixel(xc+y,yc+x,color);
    }
    if (q3){
      raw_set_pixel(xc-x,yc+y,color);
      raw_set_pixel(xc-y,yc+x,color);
    }
    if (q1){
      raw_set_pixel(xc+x,yc-y,color);
      raw_set_pixel(xc+y,yc-x,color);
    }
    if (q2){
      raw_set_pixel(xc-x,yc-y,color);
      raw_set_pixel(xc-y,yc-x,color);
    }
    ++x;
    if (delta<0){
      delta += 2*y+1;
      --y;
    }
    delta += 1-2*x;
  }
}

  void draw_filled_arc(int x,int y,int rx,int ry,int color,int theta1_deg,int theta2_deg,int xmin,int xmax,int ymin,int ymax,bool segment){
    //chk_freeze();
    // approximation by a filled polygon
    // points: (x,y), (x+rx*cos(theta)/2,y+ry*sin(theta)/2) theta=theta1..theta2
    while (theta2_deg<theta1_deg)
      theta2_deg+=360;
    if (theta2_deg-theta1_deg>=360){
      theta1_deg=0;
      theta2_deg=360;
    }
    const int N0=theta2_deg-theta1_deg+1;
    // reduce N if rx or ry is small
    double red=double(rx)/1024*double(ry)/768;
    if (red>1) red=1;
    if (red<0.1) red=0.1;
    int N=red*N0;
    if (N<5)
      N=N0>5?5:N0;
    if (N<2)
      N=2;
    vector< vector<int> > v(segment?N+1:N+2,vector<int>(2));
    int i=0;
    if (!segment){
      v[0][0]=x;
      v[0][1]=y;
      ++i;
    }
    double theta=theta1_deg*M_PI/180;
    const double thetastep=(theta2_deg-theta1_deg)*M_PI/(180*(N-1));
    for (;i<int(v.size())-1;++i){
      v[i][0]=int(x+rx*cos(theta)+.5);
      v[i][1]=int(y-ry*sin(theta)+.5); // y is inverted
      theta += thetastep;
    }
    v.back()=v.front();
    draw_filled_polygon(v,xmin,xmax,ymin,ymax,color);
  }

// arc of ellipse, for y/x in [t1,t2] and in quadrant 1, 2, 3, 4
// y must be replaced by -y
void draw_arc(int xc,int yc,int rx,int ry,int color,double t1, double t2,bool q1,bool q2,bool q3,bool q4){
  color=convertcolor(color);
  int x=0,y=rx,delta=0;
  const double ryx=double(ry)/rx;
  // *logptr(contextptr) << "t1,t2:" << t1 << "," << t2 << ",q1234" << q1 << "," << q2 << "," << q3 << "," << q4 << endl;
  while (x<=y){
    const int xeff=x*ryx,yeff=y*ryx;
    if (q4){
      if (y>=-x*t2 && y<=-x*t1) raw_set_pixel(xc+x,yc+yeff,color);
      if (x>=-y*t2 && x<=-y*t1) raw_set_pixel(xc+y,yc+xeff,color);
    }
    if (q3){
      if (y>=x*t1 && y<=x*t2) raw_set_pixel(xc-x,yc+yeff,color);
      if (x>=y*t1 && x<=y*t2) raw_set_pixel(xc-y,yc+xeff,color);
    }
    if (q1){
      if (y>=x*t1 && y<=x*t2) raw_set_pixel(xc+x,yc-yeff,color);
      if (x>=y*t1 && x<=y*t2) raw_set_pixel(xc+y,yc-xeff,color);
    }
    if (q2){
      if (y>=-x*t2 && y<=-x*t1) raw_set_pixel(xc-x,yc-yeff,color);
      if (x>=-y*t2 && x<=-y*t1) raw_set_pixel(xc-y,yc-xeff,color);
    }
    ++x;
    if (delta<0){
      delta += 2*y+1;
      --y;
    }
    delta += 1-2*x;
  }
}

void draw_arc(int xc,int yc,int rx,int ry,int color,double theta1, double theta2){
  //chk_freeze();
  if (theta2-theta1>=2*M_PI){
    draw_arc(xc,yc,rx,ry,color,-LARGEDOUBLE,LARGEDOUBLE,true,true,true,true);
    return;
  }
  // at most one vertical in [theta1,theta2]
  double t1=tan(theta1);
  const double t2=tan(theta2);
  const int n=int(floor(theta1/M_PI+.5));
  // n%2==0 -pi/2<theta1<pi/2, n%2==1 pi/2<theta1<3*pi/2
  const double theta=(n+.5)*M_PI;
  // if theta1 is almost pi/2 mod pi, t1 might be wrong because of rounding
  if (fabs(theta1-(theta-M_PI))<1e-6 && t1>0)
    t1=-LARGEDOUBLE;
  //*logptr(contextptr) << "thetas:" << theta1 << "," << theta << "," << theta2 << ", n " << n << ", t:" << t1 << "," << t2 << endl;
  if (theta2>theta){
    if (theta2>=theta+M_PI){
      if (n%2==0){ // -pi/2<theta1<pi/2<3*pi/2<theta2
        draw_arc(xc,yc,rx,ry,color,t1,LARGEDOUBLE,true,false,false,false);
        draw_arc(xc,yc,rx,ry,color,-LARGEDOUBLE,LARGEDOUBLE,false,true,true,false);
        draw_arc(xc,yc,rx,ry,color,-LARGEDOUBLE,t2,false,false,false,true);
      }
      else { // -3*pi/2<theta1<-pi/2<pi/2<theta2
	draw_arc(xc,yc,rx,ry,color,t1,LARGEDOUBLE,false,false,true,false);
	draw_arc(xc,yc,rx,ry,color,-LARGEDOUBLE,LARGEDOUBLE,true,false,false,true);
	draw_arc(xc,yc,rx,ry,color,-LARGEDOUBLE,t2,false,true,false,false);
      }
      return;
    }
    if (n%2==0){ // -pi/2<theta1<pi/2<theta2<3*pi/2
      draw_arc(xc,yc,rx,ry,color,t1,LARGEDOUBLE,true,false,false,false);
      draw_arc(xc,yc,rx,ry,color,-LARGEDOUBLE,t2,false,true,false,false);
    }
    else { // -3*pi/2<theta1<-pi/2<theta2<pi/2
      draw_arc(xc,yc,rx,ry,color,t1,LARGEDOUBLE,false,false,true,false);
      draw_arc(xc,yc,rx,ry,color,-LARGEDOUBLE,t2,false,false,false,true);
    }
    return;
  }
  if (n%2==0) { // -pi/2<theta1<theta2<pi/2
    draw_arc(xc,yc,rx,ry,color,t1,t2,true,false,false,true);
  }
  else { // pi/2<theta1<theta2<3*pi/2
    draw_arc(xc,yc,rx,ry,color,t1,t2,false,true,true,false);
  }
}

void draw_filled_circle(int xc,int yc,int r,int color,bool left,bool right){
  color=convertcolor(color);
  int x=0,y=r,delta=0;
  while (x<=y){
    for (int Y=-y;Y<=y;Y++){
      if (right)
	raw_set_pixel(xc+x,yc+Y,color);
      if (left)
	raw_set_pixel(xc-x,yc+Y,color);
    }
    for (int Y=-x;Y<=x;Y++){
      if (right)
	raw_set_pixel(xc+y,yc+Y,color);
      if (left)
	raw_set_pixel(xc-y,yc+Y,color);
    }
    ++x;
    if (delta<0){
      delta += 2*y+1;
      --y;
    }
    delta += 1-2*x;
  }
}

void draw_rectangle(int x, int y, int width, int height, unsigned short color){
  //chk_freeze();
  drawRectangle(x,y,width,height,color);
}

//Uses the Bresenham line algorithm
void draw_line(int x1, int y1, int x2, int y2, int color,unsigned short motif) {
  if ( (absint(x1) & 0xfffff000) ||
       (absint(x2) & 0xfffff000) ||
       (absint(y1) & 0xfffff000) ||
       (absint(y2) & 0xfffff000)
       )
    return;
  color=convertcolor(color);
  int w =(color & 0x00070000) >> 16;
  ++w;
  color &= 0xffff;
  if ( (x1<0 && x2<0) || (x1>=LCD_WIDTH_PX && x2>=LCD_WIDTH_PX) || (y1<clip_ymin && y2<clip_ymin) || (y1>=LCD_HEIGHT_PX && y2>=LCD_HEIGHT_PX))
    return;
  signed char ix;
  signed char iy;

  // if x1 == x2 or y1 == y2, then it does not matter what we set here
  const int delta_x = (x2 > x1?(ix = 1, x2 - x1):(ix = -1, x1 - x2)) << 1;
  const int delta_y = (y2 > y1?(iy = 1, y2 - y1):(iy = -1, y1 - y2)) << 1;
  unsigned char * lcdptr=nullptr;
  int doit=motif;
  if (w==1 && motif==0xffff){
    if (x1==x2){ // vertical segment
      if (x1<0 || x1>=LCD_WIDTH_PX)
        return;
      if (y1>y2){
        const int tmp=y1;
        y1=y2;
        y2=tmp;
      }
      if (y2>=LCD_HEIGHT_PX)
        y2=LCD_HEIGHT_PX-1;
      if (y1<0)
        y1=0;
      lcdptr=((unsigned char *) lcd_Ram)+x1+(y1<<8)+(y1<<6);
      for (;y1<=y2;++y1){
        *lcdptr=color;
        lcdptr+=LCD_WIDTH_PX;
      }
      return;
    }
    else if (y1==y2){ // horizontal segment
      if (y1<0 || y1>=LCD_HEIGHT_PX)
        return;
      if (x1>x2){
        const int tmp=x1;
        x1=x2;
        x2=tmp;
      }
      if (x1<0)
        x1=0;
      if (x2>=LCD_WIDTH_PX)
        x2=LCD_WIDTH_PX-1;
      lcdptr=((unsigned char *) lcd_Ram)+x1+(y1<<8)+(y1<<6);
      const unsigned char * lcdend=lcdptr+(x2-x1);
      for (;lcdptr<=lcdend;++lcdptr)
        *lcdptr=color;
      return;
    }
  }
#ifdef TICE
  lcdptr=((unsigned char *) lcd_Ram)+x1+(y1<<8)+(y1<<6);
#else
  lcdptr=((unsigned char *) lcd_Ram)+x1+y1*LCD_WIDTH_PX;
#endif
  if (doit&1)
    raw_set_pixel(x1, y1, color);
  doit >>=1;
  if (!doit) doit=motif;
  if (delta_x >= delta_y) {
    int error = delta_y - (delta_x >> 1);        // error may go below zero
    if (lcdptr){
      //dbg_printf("Bresenham lcd delta_x>delta_y\n");
      while (x1 != x2) {
        if (error >= 0) {
          if (error || (ix > 0)) {
            if (iy==1) lcdptr+=LCD_WIDTH_PX; else lcdptr-=LCD_WIDTH_PX;
            y1 += iy;
            error -= delta_x;
          }                           // else do nothing
        }                              // else do nothing
        x1 += ix;
        lcdptr += ix;
        error += delta_y;
        if (x1>=0 && x1<LCD_WIDTH_PX && y1>=0 && y1<LCD_HEIGHT_PX)
          *lcdptr=color;
      }
      return;
    }
    //dbg_printf("Bresenham delta_x>delta_y\n");
    while (x1 != x2) {
      if (error >= 0) {
        if (error || (ix > 0)) {
          y1 += iy;
          error -= delta_x;
        }                           // else do nothing
      }                              // else do nothing
      x1 += ix;
      error += delta_y;
      const int y__=y1+(w+1)/2;
      for (int y_=y1-w/2;y_<y__;++y_){
        if (doit&1)
          raw_set_pixel(x1, y_, color);
        doit >>=1;
        if (!doit) doit=motif;
      }
    }
    return;
  }
  int error = delta_x - (delta_y >> 1);      // error may go below zero
  if (lcdptr){
    //dbg_printf("Bresenham lcd delta_y>delta_x\n");
    while (y1 != y2) {
      if (error >= 0) {
        if (error || (iy > 0)) {
          x1 += ix;
          lcdptr += ix;
          error -= delta_y;
        }                           // else do nothing
      }                              // else do nothing
      y1 += iy;
      if (iy==1) lcdptr+=LCD_WIDTH_PX; else lcdptr-=LCD_WIDTH_PX;
      error += delta_x;
      if (x1>=0 && x1<LCD_WIDTH_PX && y1>=0 && y1<LCD_HEIGHT_PX)
        *lcdptr=color;
    }
    return;
  }
  //dbg_printf("Bresenham delta_y>delta_x\n");
  while (y1 != y2) {
    if (error >= 0) {
      if (error || (iy > 0)) {
        x1 += ix;
        error -= delta_y;
      }                           // else do nothing
    }                              // else do nothing
    y1 += iy;
    error += delta_x;
    const int x__=x1+(w+1)/2;
    for (int x_=x1-w/2;x_<x__;++x_){
      if (doit&1)
        raw_set_pixel(x_, y1, color);
      doit >>=1;
      if (!doit) doit=motif;
    }
  }
}

bool isalpha(char c){
  return (c>='A' && c<='Z') || (c>='a' && c<='z');
}

bool isalphanum(char c){
  return isalpha(c) || (c>='0' && c<='9');
}

void delete_clipboard(){}

std::string * clipboard(){
  static std::string * ptr=nullptr;
  if (!ptr)
    ptr=new std::string;
  return ptr;
}

void copy_clipboard(const std::string & s,bool status){
  //dbg_printf("-> clipboard %s\n",s.c_str());
  *clipboard()=s;
}

const char * paste_clipboard(){
  //dbg_printf("-> clipboard %s\n",clipboard()->c_str());
  return clipboard()->c_str();
}

void PrintMini(int x,int y,const char * s,int mode){
  x *=3;
  y *=3;
  x=os_draw_string_medium(x,y,COLOR_BLACK,mode?COLOR_SELECTED:COLOR_WHITE,s,false);
}
int print_msg12(const char * msg1,const char * msg2,int textY){
  if ((focus_screen() || focus_view)){ // a Focus card; the caller reads the key
    focus_note(msg1,msg2);
    return 0;
  }
  drawRectangle(0, textY+10, LCD_WIDTH_PX, 60, SDK_WHITE);
  drawRectangle(3,textY+10,300,3, SDK_BLACK);
  drawRectangle(3,textY+10,3,60, SDK_BLACK);
  drawRectangle(300,textY+10,3,60, SDK_BLACK);
  drawRectangle(3,textY+70,300,3, SDK_BLACK);
  int textX=30;
  if (msg1){
    textX=os_draw_string_medium(textX,textY,COLOR_BLACK,COLOR_WHITE,msg1,false);
  }
  textX=10;
  textY+=25;
  if (msg2){
    textX=os_draw_string_medium(textX,textY,COLOR_BLACK,COLOR_WHITE,msg2,false);
  }
  return textX;
}

void insert(string & s,int pos,const char * add){
  if (pos>int(s.size()))
    pos=s.size();
  if (pos<0)
    pos=0;
  s=s.substr(0,pos)+add+s.substr(pos,s.size()-pos);
}

  void printCentered(const char* text, int y) {
    const int len = strlen(text);
    int x = LCD_WIDTH_PX/2-(len*6)/2;
    x/=3;
    Printxy(x,y,text,0);
  }

int giacmax(int a,int b){
  return a<b?b:a;
}

int giacmin(int a,int b){
  return a<b?a:b;
}

int focus_prompt(const char * title, const char * label, std::string & s, bool numeric); // focus_menu.cc
int inputline(const char * msg1,const char * msg2,std::string & s,bool numeric,int ypos){
  if ((focus_screen() || focus_view)) // a Focus card
    return focus_prompt(msg1,msg2,s,numeric);
  // s="";
  int pos=s.size(),beg=0;
  for (;;){
    const int X1=print_msg12(msg1,msg2,ypos-25);
    int textX=X1,textY=ypos;
    drawRectangle(textX,textY+24,LCD_WIDTH_PX-textX-4,18,COLOR_WHITE);
    if (pos-beg>36)
      beg=pos-12;
    if (int(s.size())-beg<36)
      beg=giacmax(0,int(s.size())-36);
    if (beg>pos)
      beg=pos;
    textX=X1;
    const int cursorpos=os_draw_string_medium(textX,textY,SDK_BLACK,SDK_WHITE,s.substr(beg,pos-beg).c_str(),false); // PrintMini(&textX,&textY,(Char *)s.substr(beg,pos-beg).c_str(),0x02, 0xFFFFFFFF, 0, 0, COLOR_BLACK, COLOR_WHITE, 1, 0); int cursorpos=textX;
    os_draw_string_medium(cursorpos,textY,SDK_BLACK,SDK_WHITE,s.substr(pos,s.size()-pos).c_str(),false);// PrintMini(&textX,&textY,(Char*)s.substr(pos,s.size()-pos).c_str(),0x02, 0xFFFFFFFF, 0, 0, COLOR_BLACK, COLOR_WHITE, 1, 0);
    drawRectangle(cursorpos,textY+16,3,18,COLOR_BLACK); // cursor
    Printmini(0,C58,"         |        |        |        |  A<>a  ",4);
    const int keyflag = GetSetupSetting( (unsigned int)0x14);
    int key;
    ck_getkey(&key);
    //if (key==KEY_CTRL_F5){ handle_f5(); continue;    }
    if (key==KEY_CTRL_EXE){
      reset_kbd();
      return key;
    }
    if (key>=32 && key<128){
      if (!numeric || key=='-' || key=='.' || key=='e' || key=='E' || (key>='0' && key<='9')){
	s.insert(s.begin()+pos,char(key));
	++pos;
      }
      continue;
    }
    if (key==KEY_CTRL_DEL){
      if (pos){
	s.erase(s.begin()+pos-1);
	--pos;
      }
      continue;
    }
    if (key==KEY_CTRL_AC){
      if (s=="")
	return KEY_CTRL_EXIT;
      s="";
      pos=0;
      continue;
    }
    if (key==KEY_CTRL_EXIT)
      return key;
    if (key==KEY_CTRL_RIGHT){
      if (pos<s.size())
	++pos;
      continue;
    }
    // if (key==KEY_SHIFT_RIGHT){ pos=s.size(); continue; }
    if (key==KEY_CTRL_LEFT){
      if (pos)
	--pos;
      continue;
    }
    //if (key==KEY_SHIFT_LEFT){ pos=0;continue;}
    if (const char * ans=keytostring(key,keyflag,false)){
      insert(s,pos,ans);
      pos+=strlen(ans);
      continue;
    }
  }
}

// confirm() as a Focus card: the texts after "F1:" and "F5:" in msg2 are its two choices
// (Cancel / Erase); a msg2 without them is a value under the title (graph: Root at, -3.14159)
static __attribute__((noinline)) int focus_confirm(const char * msg1,const char * msg2,bool acexit){
  const char * f[2]={msg2?strstr(msg2,"F1"):0,msg2?strstr(msg2,"F5"):0};
  int key;
  if (!f[0] || !f[1]){
    focus_note(msg1,msg2);
    GetKey(&key);
    if (key==KEY_CTRL_EXIT || key==KEY_CTRL_AC) // cancels, as in the classic confirm
      return acexit?-1:KEY_CTRL_F5;
    return KEY_CTRL_F1;
  }
  char lab[2][24];
  const char * L[2]={lab[0],lab[1]};
  for (int k=0;k<2;++k){ // "F1: cancel,   F5: erase": Cancel, Erase
    const char * c=strchr(f[k],':');
    int n=0;
    if (c)
      for (++c;*c==' ';++c) ;
    for (;c && c[n] && c[n]!=',' && !(c[n]==' ' && c[n+1]==' ') && n<23;++n)
      lab[k][n]=c[n];
    lab[k][n]=0;
    if (lab[k][0]>='a' && lab[k][0]<='z')
      lab[k][0]+='A'-'a';
  }
  const int r=focus_list(msg1,L,strcmp(lab[0],lab[1])?2:1,0); // "F1 or F5: ok": one choice
  return r<0?(acexit?-1:KEY_CTRL_F5):r?KEY_CTRL_F5:KEY_CTRL_F1;
}

int confirm(const char * msg1,const char * msg2,bool acexit){
  if ((focus_screen() || focus_view))
    return focus_confirm(msg1,msg2,acexit);
  print_msg12(msg1,msg2);
  Printmini(0,C58,"    F1      |            |            |           |     F5    ",4);
  int key=0;
  while (key!=KEY_CTRL_F1 && key!=KEY_CTRL_F5){
    ck_getkey(&key);
    if (key==KEY_CTRL_EXE)
      key=KEY_CTRL_F1;
    if (key==KEY_CTRL_AC || key==KEY_CTRL_EXIT){
      if (acexit) return -1;
      key=KEY_CTRL_F5;
    }
    if (key>=KEY_CTRL_F7 && key<=KEY_CTRL_F12)
      key -= 906;
    if (key>=KEY_CTRL_F13 && key<=KEY_CTRL_F18)
      key -= 912;
    // set_xcas_status();
  }
  return key;
}

bool confirm_overwrite(){
  static const char * const yesno[]={"Clear variables","Cancel"};
  return focus_choose("Clear the variables?",yesno,2)==0;
}

void invalid_varname(){
  confirm("Invalid variable name", "F1 or F5: ok");
}

int run_session(int start=0){
  std::vector<std::string> v;
  for (int i=start;i<Last_Line;++i){
    if (Line[i].type==LINE_TYPE_INPUT)
      v.push_back((const char *)Line[i].str);
    free(Line[i].str);
    Line[i].str=nullptr;
    Line[i].readonly = 0;
    Line[i].type = LINE_TYPE_INPUT;
    Line[i].start_col = 0;
    Line[i].disp_len = 0;
  }
    Line[Last_Line].str=nullptr;
    Last_Line=start;
    if (start<Start_Line)
      Start_Line=start;
    const int savestartline=Start_Line;
    Start_Line=Last_Line>LINE_DISP_MAX?Last_Line-LINE_DISP_MAX:0;
    Cursor.x=0;
    Cursor.y=start-Start_Line;
    Line[start].str=Edit_Line;
    Edit_Line[0]=0;
  if (v.empty()) return 0;
  //Console_Init();
  for (int i=0;i<v.size();++i){
    Console_Output((const Char *)v[i].c_str());
    //int j=Last_Line;
    Console_NewLine(LINE_TYPE_INPUT, 1);
    Console_Disp(1);
    sync_screen();
    // Line[j].type=LINE_TYPE_INPUT;
    run(v[i].c_str(),6); /* show logo and graph but not eqw */
    // j=Last_Line;
    Console_NewLine(LINE_TYPE_OUTPUT, 1);
    // Line[j].type=LINE_TYPE_OUTPUT;
  }
  const int cl=Current_Line;
#define c8 8
  Cursor.y += (Start_Line-savestartline);
  if (Cursor.y<0) Cursor.y=0;
  Start_Line=savestartline;
  if (Current_Line>cl || Cursor.y>c8){
    if (cl>c8){
      Start_Line=cl-c8;
      Cursor.y=c8;
    }
    else {
      Start_Line=0;
      Cursor.y=cl;
    }
  }
  Console_Disp(1);
  sync_screen();
  return 0;
}

bool answer_simplify(); // answer.cc: Simplify answers (giac's autosimplify, kept with the session)
void answer_set_simplify(bool on);
void menu_setup(){
  //drawRectangle(0, 18, LCD_WIDTH_PX, LCD_HEIGHT_PX-18, SDK_WHITE);
  enum { SIMP, DEG, TIME, CLEAR, SHORT, ABOUT, N }; // (DEG: the angles in degrees, the OS's setting, RAD in the status bar)
  Menu smallmenu;
  smallmenu.numitems=N;
  MenuItem smallmenuitems[N];
  smallmenu.items=smallmenuitems;
  smallmenu.height=6;
  smallmenu.width=20;
  smallmenu.startY=3;
  smallmenu.scrollbar=1;
  smallmenu.scrollout=1;
  smallmenu.title = (char*)"Config";
  // off: an answer stays as giac gives it (B. Parisse: to store a result with sto as it is)
  smallmenuitems[SIMP].type = MENUITEM_CHECKBOX;
  smallmenuitems[SIMP].text = (char*)"Simplify answers";
  smallmenuitems[DEG].type = MENUITEM_CHECKBOX;
  smallmenuitems[DEG].text = (char*)"Degrees";
  smallmenuitems[TIME].text = (char*)"Set time";
  smallmenuitems[CLEAR].text = (char*)"Clear variables";
  smallmenuitems[SHORT].text = (char *) "Shortcuts";
  smallmenuitems[ABOUT].text = (char*) "About";
  while(1) {
    smallmenuitems[SIMP].value = answer_simplify();
    smallmenuitems[DEG].value = !os_get_angle_unit();
    const int sres = doMenu(&smallmenu);
    if (sres==MENU_RETURN_EXIT)
      break;
    if (sres == MENU_RETURN_SELECTION) {
      const int c=smallmenu.selection-1;
      if (c==SIMP){
        answer_set_simplify(!answer_simplify());
        continue;
      }
      if (c==DEG){ // (four visitors asked: the angle unit without leaving for the OS's MODE)
        os_set_angle_unit(!os_get_angle_unit());
        flowce_angle_from_os();
        continue;
      }
      if (c==TIME){
	int h,m; get_time(&h,&m);
	char buf[64]="Time as HH.mm, now ";
	sprintf(buf+strlen(buf),"%02d.%02d",h,m);
	double d=0;
	if (inputdouble(buf,d) && d>=0 && d<24){
	  h=floor(d);
	  m=100*(d-h)+0.5; // (1.01 is 1.00999 as a float)
	  if (m<60)
	    set_time(h,m);
	}
      }
      if (c==CLEAR && confirm_overwrite()){
        run("restart");
        //break;
      }
      if ((c==SHORT || c==ABOUT)){
        focus_text(smallmenuitems[c].text,c==SHORT?shortcuts_string:apropos_string);
        Console_Disp(1);
        continue;
      }
    }
  }
}

/*

  The following functions will be used to specify the location before deleting a string of n characters altogether. Among them, a wide character (2 bytes) will be counted as a character.

  For example, we have the following string str:

  Location  |  0  |  1  |  2  |  3  |  4  |  5  | 6 |
  Character | 'a' | 'b' | 'c' | 'd' | 'e' | 'f' | 0 |

  After the call Console_DelStr (str, 3, 2), position 1 and 2 characters will be deleted, then the characters will be in advance.

  Results are as follows:

  Location  |  0  |  1  |  2  |  3  | 4 |  5  | 6 |
  Character | 'a' | 'd' | 'e' | 'f' | 0 | 'f' | 0 |

  (Note: the extra positions will not be filled with '\ 0', but '\ 0' will be a copy of the original end of the string.)

*/

int Console_DelStr(Char *str, int end_pos, int n)
{
  int actual_end_pos, start_pos, actual_start_pos;

  int str_len = strlen((const char*)str);
  if ((start_pos = end_pos - n) < 0) return CONSOLE_ARG_ERR;

  if ((actual_end_pos = Console_GetActualPos(str, end_pos)) == CONSOLE_ARG_ERR) return CONSOLE_ARG_ERR;
  if ((actual_start_pos = Console_GetActualPos(str, start_pos)) == CONSOLE_ARG_ERR) return CONSOLE_ARG_ERR;

  int del_len = actual_end_pos - actual_start_pos;

  for (int i = actual_start_pos; i < str_len; i++)
    {
      str[i] = str[i + del_len];
    }

  return CONSOLE_SUCCEEDED;
}

/*
  ÒÔÏÂº¯ÊýÓÃÓÚÔÚÖ¸¶¨Î»ÖÃ²åÈëÖ¸¶¨µÄ×Ö·û´®¡£

  £¨×¢Òâ£ºÕâÀïµÄÎ»ÖÃÖ¸µÄÊÇ´òÓ¡Ê±µÄÎ»ÖÃ£¬¶ø²»ÊÇÊµ¼ÊµÄÎ»ÖÃ¡££©

  The following functions are used to specify the location of the insertion in the specified string.
  (Note: This refers to the position of the printing position when, rather than the actual position.)
*/

int Console_InsStr(Char *dest, const Char *src, int disp_pos)
{
  int i;

  int ins_len = strlen((const char*)src);
  int str_len = strlen((const char*)dest);

  int actual_pos = Console_GetActualPos(dest, disp_pos);

  if (ins_len + str_len >= EDIT_LINE_MAX) { focus_status_keep("Line full"); return CONSOLE_NO_EVENT; } // (MEM_ERR ends the app)
  if (actual_pos > str_len) return CONSOLE_ARG_ERR;

  for (i = str_len; i >= actual_pos; i--)
    {
      dest[i + ins_len] = dest[i];
    }

  for (i = 0; i < ins_len; i++)
    {
      Char c=src[i];
      if (c=='\n') c=' ';
      dest[actual_pos + i] = (c==0x0a?' ':c);
    }

  return CONSOLE_SUCCEEDED;
}

/*
  ÒÔÏÂº¯ÊýÓÃÓÚÈ·¶¨¶ÔÓ¦ÓÚ×Ö·û´®´òÓ¡Î»ÖÃµÄÕæÊµÎ»ÖÃ¡£

  ÀýÈç£¬ÔÚÒÔÏÂÕâÒ»°üº¬¿í×Ö·ûµÄ×Ö·û´®strÖÐ£¬´òÓ¡Ê±µÄÎ»ÖÃÈçÏÂ£º

  Î»ÖÃ | 00 | 01 | 02 | 03 | 04 | 05 | 06 |
  ×Ö·û | Ò» | ¶þ | Èý | ËÄ | Îå | Áù | \0 |

  ¶øÔÚÊµ¼Ê´æ´¢Ê±µÄÎ»ÖÃÈçÏÂ£º

  Î»ÖÃ |  00  |  01  |  02  |  03  |  04  |  05  |  06  |  07  |  08  |  09  |  10  |  11  |
  Öµ   | 0xD2 | 0xBB | 0xB6 | 0xFE | 0xC8 | 0xFD | 0xCB | 0xC4 | 0xCE | 0xE5 | 0xC1 | 0xF9 |

  ¿ÉÒÔ·¢ÏÖ£¬µÚ4¸ö×Ö·û¡®Îå¡¯Êµ¼ÊÉÏ´æ´¢ÓÚµÚ8µÄÎ»ÖÃ¡£
  Òò´Ë£¬µ±µ÷ÓÃConsole_GetActualPos(str, 4)Ê±£¬½«·µ»Ø8¡£

  The following function is used to determine the true position of the string corresponding to the printing position.
  For example, in the following this string str contains wide characters, the location of the print is as follows:

  Location  | 00  |  01 |   02  |  03  | 04   | 05  | 06  |
  Character | one | two | three | four | five | six | \ 0 |

  The actual storage location is as follows:

  Location | 	00  | 01   |  02  |  03  |  04  |  05  |  06  |  07  |  08  |  09  |  10  |  11  |
  Value 	 | 0xD2 | 0xBB | 0xB6 | 0xFE | 0xC8 | 0xFD | 0xCB | 0xC4 | 0xCE | 0xE5 | 0xC1 | 0xF9 |

  You can find the first four characters 'five' is actually stored in the eighth position.
  So, when you call Console_GetActualPos (str, 4), it will return 8.
*/

int Console_GetActualPos(const Char *str, int disp_pos)
{
  int actual_pos, count;

  for (actual_pos = count = 0; count < disp_pos; count++)
    {
      if (str[actual_pos] == '\0') return CONSOLE_ARG_ERR;

      if (is_wchar(str[actual_pos]))
	{
	  actual_pos += 2;
	}
      else
	{
	  actual_pos++;
	}
    }

  return actual_pos;
}

/*
  ÒÔÏÂº¯ÊýÓÃÓÚ»ñÈ¡×Ö·û´®µÄ´òÓ¡³¤¶È£¬¼´£¬1¸ö¿í×Ö·û£¨Õ¼ÓÃ2×Ö½Ú£©¼Ç×÷1×Ö·û¡£
  The following functions are used to obtain a string of print length, ie, a wide character (2 bytes) recorded as a character.
*/

int Console_GetDispLen(const Char *str)
{
  int len;

  for (int i = len = 0; str[i]!='\0'; len++)
    {
      if (is_wchar(str[i]))
	{
	  i += 2;
	}
      else
	{
	  i++;
	}
    }

  return len;
}

/*
  The following functions are used to move the cursor.
*/
int Console_MoveCursor(int direction){
  switch (direction){
    case CURSOR_UP:
      if (Current_Line==Last_Line)
	editline_cursor=Cursor.x;
      //If you need to operate.
      if ( Cursor.y>0 || Start_Line>0) {
	  //If the current line is not read-only, then Edit_Line copy to the current line.
	  if (!Line[Current_Line].readonly){
            if ((Line[Current_Line].str = (Char *)malloc(strlen((const char *)Edit_Line) + 1)) == nullptr) return CONSOLE_MEM_ERR;
            strcpy((char *)Line[Current_Line].str, (const char *)Edit_Line);
            Line[Current_Line].disp_len = Console_GetDispLen(Line[Current_Line].str);
            Line[Current_Line].type = LINE_TYPE_INPUT;
          }

	  //If the cursor does not move to the top of, directly move the cursor upward.
	  if (Cursor.y > 0){
            Cursor.y--;
          }
	  //Otherwise, the number of rows, if the screen's first line is not the first line, then began to show minus one.
	  else if (Start_Line > 0){
            Start_Line--;
          }
	  //End if the horizontal position after moving the cursor over the line, then move the cursor to the end of the line.
	  if (Cursor.x > Line[Current_Line].disp_len){
            Cursor.x = Line[Current_Line].disp_len;
          }
	  else if (Line[Current_Line].disp_len - Line[Current_Line].start_col > COL_DISP_MAX){
            if (Cursor.x == COL_DISP_MAX) Cursor.x = COL_DISP_MAX - 1;
          }
	  //If you move the cursor to the line after the first, and the front of the line there is a character does not appear, then move the cursor to position 1.
	  if (Cursor.x == 0 && Line[Current_Line].start_col > 0) Cursor.x = 1;
	  //If the current cursor line is not read-only, then it is a string copy to Edit_Line for editing.
	  if (!Line[Current_Line].readonly&& Line[Current_Line].str){
            strcpy((char *)Edit_Line, (const char *)Line[Current_Line].str);
            free(Line[Current_Line].str);
            Line[Current_Line].str = Edit_Line;
          }
      }
      break;
    case CURSOR_DOWN:
      if (Current_Line==Last_Line)
	editline_cursor=Cursor.x;
      //If you need to operate.
      if ((Cursor.y < LINE_DISP_MAX - 1) && (Current_Line < Last_Line) || (Start_Line + LINE_DISP_MAX - 1 < Last_Line))
	{
	  //If the current line is not read-only, then Edit_Line copy to the current line.
	  if (!Line[Current_Line].readonly)
	    {
	      if ((Line[Current_Line].str = (Char *)malloc(strlen((const char *)Edit_Line) + 1)) == nullptr) return CONSOLE_MEM_ERR;
	      strcpy((char *)Line[Current_Line].str, (const char *)Edit_Line);
	      Line[Current_Line].disp_len = Console_GetDispLen(Line[Current_Line].str);
	      Line[Current_Line].type = LINE_TYPE_INPUT;
	    }

	  //Èç¹û¹â±êÎ´ÒÆµ½×îÏÂ·½,ÔòÖ±½Ó½«¹â±êÏòÏÂÒÆ¡£
	  //If the cursor does not move to the bottom, the cursor moves down directly.
	  if (Cursor.y < LINE_DISP_MAX - 1 && Current_Line < Last_Line)
	    {
	      Cursor.y++;
	    }
	  //·ñÔò£¬Èç¹ûÆÁÄ»ÉÏÄ©ÐÐ²»ÊÇ×îºóÒ»ÐÐ£¬Ôò½«¿ªÊ¼ÏÔÊ¾µÄÐÐÊý¼ÓÒ»¡£
	  //The number of rows Otherwise, if the last line is not the last line on the screen, it will begin to show a plus.
	  else if (Start_Line + LINE_DISP_MAX - 1 < Last_Line)
	    {
	      Start_Line++;
	    }

	  //Èç¹ûÒÆ¶¯ºó¹â±êË®Æ½Î»ÖÃ³¬¹ýÐÐÄ©£¬Ôò½«¹â±êÒÆÖÁÐÐÄ©¡£
	  //If you move the cursor after the end of the horizontal position over the line, then move the cursor to the end of the line.
	  if (Cursor.x > Line[Current_Line].disp_len)
	    {
	      Cursor.x = Line[Current_Line].disp_len;
	    }
	  else if (Line[Current_Line].disp_len - Line[Current_Line].start_col >= COL_DISP_MAX)
	    {
	      if (Cursor.x == COL_DISP_MAX) Cursor.x = COL_DISP_MAX - 1;
	    }

	  //Èç¹ûÒÆ¶¯ºó¹â±êÔÚÐÐÊ×£¬ÇÒ¸ÃÐÐÇ°ÃæÓÐ×Ö·ûÎ´ÏÔÊ¾£¬Ôò½«¹â±êÒÆÖÁÎ»ÖÃ1¡£
	  //If you move the cursor to the line after the first, and the front of the line there is a character does not appear, then move the cursor to position 1.
	  if (Cursor.x == 0 && Line[Current_Line].start_col > 0) Cursor.x = 1;

	  //Èç¹ûÏÖÔÚ¹â±êËùÔÚÐÐ²»ÊÇÖ»¶ÁµÄ£¬Ôò½«Æä×Ö·û´®¿½±´¸øEdit_LineÒÔ¹©±à¼­¡£
	  //If the current cursor line is not read-only, then it is a string copy to Edit_Line for editing.
	  if (!Line[Current_Line].readonly&& Line[Current_Line].str)
	    {
	      strcpy((char *)Edit_Line, (const char *)Line[Current_Line].str);
	      free(Line[Current_Line].str);
	      Line[Current_Line].str = Edit_Line;
	    }
	  // back on the input line: restore the column the user left (UP clamps it to shorter history lines)
	  if (Current_Line==Last_Line){
	    Cursor.x=editline_cursor;
	    if (Cursor.x>Line[Current_Line].disp_len) Cursor.x=Line[Current_Line].disp_len;
	  }
	}
      break;
    case CURSOR_LEFT:
      if (Line[Current_Line].readonly){
	if (Line[Current_Line].start_col > 0){
	  Line[Current_Line].start_col--;
	}
	break;
      }
      else {
	if (Line[Current_Line].start_col > 0){
	  if (Cursor.x > 1)
	    Cursor.x--;
	  else
	    Line[Current_Line].start_col--;
	  break;
	}
	if (Cursor.x > 0){
	  Cursor.x--;
	  break;
	}
      }
    case CURSOR_SHIFT_RIGHT:
      if (!Line[Current_Line].readonly)
        Cursor.x = std::min<int>(Line[Current_Line].disp_len,COL_DISP_MAX);
      if (Line[Current_Line].disp_len > COL_DISP_MAX)
	Line[Current_Line].start_col = Line[Current_Line].disp_len - COL_DISP_MAX;
      break;
    case CURSOR_RIGHT:
      if (Line[Current_Line].readonly){
	if (Line[Current_Line].disp_len - Line[Current_Line].start_col > COL_DISP_MAX){
	  Line[Current_Line].start_col++;
	}
	break;
      }
      else {
	if (Line[Current_Line].disp_len - Line[Current_Line].start_col > COL_DISP_MAX){
	  if (Cursor.x < COL_DISP_MAX - 1)
	    Cursor.x++;
	  else
	    Line[Current_Line].start_col++;
	  break;
	}
	if (Cursor.x < Line[Current_Line].disp_len - Line[Current_Line].start_col){
	  Cursor.x++;
	  break;
	}
      }
    case CURSOR_SHIFT_LEFT:
      if (!Line[Current_Line].readonly)
	Cursor.x=0;
      Line[Current_Line].start_col=0;
      break;
    default:
      return CONSOLE_ARG_ERR;
      break;
    }
  return CONSOLE_SUCCEEDED;
}

/*
  ÒÔÏÂº¯ÊýÓÃÓÚÊäÈë¡£
  ×Ö·û´®½«ÊäÈëµ½¹â±ê´¦£¬¹â±ê½«×Ô¶¯ÒÆ¶¯¡£

  The following function is used for input.
  String input to the cursor, the cursor will automatically move.
*/

static void to_edit_line(){ // from an entry selected in the history
  for (int g=0;Current_Line<Last_Line && g<1000;++g)
    Console_MoveCursor(CURSOR_DOWN);
}
int Console_Input(const Char *str)
{
  console_changed=1;
  if (*str) to_edit_line(); // (what was typed with an entry selected was lost)

  if (!Line[Current_Line].readonly)
    {
      int old_len = Line[Current_Line].disp_len;
      int return_val = Console_InsStr(Edit_Line, str, Current_Col);
      if (return_val != CONSOLE_SUCCEEDED) return return_val;
      if ((Line[Current_Line].disp_len = Console_GetDispLen(Edit_Line)) == CONSOLE_ARG_ERR) return CONSOLE_ARG_ERR;
      for (int i = 0; i < Line[Current_Line].disp_len - old_len; i++)
	{
	  Console_MoveCursor(CURSOR_RIGHT);
	}
      return CONSOLE_SUCCEEDED;
    }
  else
    {
      return CONSOLE_NO_EVENT; // return CONSOLE_ARG_ERR;
    }
}

/*
  ÒÔÏÂº¯ÊýÓÃÓÚÊä³ö×Ö·û´®µ½µ±Ç°ÐÐ¡£
  The following functions are used to output the string to the current line.
*/

int Console_Output(const Char *str)
{
  console_changed=1;

  if (!Line[Current_Line].readonly)
    {
      int old_len = Line[Current_Line].disp_len;

      int return_val = Console_InsStr(Edit_Line, str, Current_Col);
      if (return_val != CONSOLE_SUCCEEDED) return return_val;
      if ((Line[Current_Line].disp_len = Console_GetDispLen(Edit_Line)) == CONSOLE_ARG_ERR) return CONSOLE_ARG_ERR;
      Line[Current_Line].type = LINE_TYPE_OUTPUT;

      for (int i = 0; i < Line[Current_Line].disp_len - old_len; i++)
	{
	  Console_MoveCursor(CURSOR_RIGHT);
	}
      return CONSOLE_SUCCEEDED;
    }
  else
    {
      return CONSOLE_ARG_ERR;
    }
}

void dConsolePut(const char * S){
  if (!dconsole_mode)
    return;
  const int l=strlen(S);
  char *s=(char *) malloc(l+1);
  strcpy(s,S);
  for (int i=0;i<l-1;++i){
    if (s[i]=='\n' ||
        s[i]==10)
      s[i]=' ';
  }
  Console_Output((const Char *)s);
  free(s);
  if (l && S[l-1]=='\n')
    Console_NewLine(LINE_TYPE_OUTPUT, 1);
}

#define PUTCHAR_LEN 35
static char putchar_buf[PUTCHAR_LEN+2];
static int putchar_pos=0;
void dConsolePutChar(const char ch){
  if (!dconsole_mode)
    return;
  if (putchar_pos==PUTCHAR_LEN)
    dConsolePutChar('\n');
  if (ch=='\n'){
    putchar_buf[putchar_pos]='\n';
    putchar_buf[putchar_pos+1]=0;
    putchar_pos=0;
    dConsolePut(putchar_buf);
  }
  else {
    putchar_buf[putchar_pos]=ch;
    ++putchar_pos;
  }
}

/*
  Clear the current output line
*/

void Console_Clear_EditLine()
{
  if(!Line[Current_Line].readonly) {
    Edit_Line[0] = '\0';
    Line[Current_Line].start_col = 0;
    Line[Current_Line].disp_len = 0;
    Cursor.x = 0;
  }
}

/*
  ÒÔÏÂº¯ÊýÓÃÓÚ´´½¨ÐÂÐÐ¡£
  ²ÎÊýpre_line_typeÓÃÓÚÖ¸¶¨ÉÏÒ»ÐÐµÄÀàÐÍ£¬²ÎÊýpre_line_readonlyÓÃÓÚÖ¸¶¨ÉÏÒ»ÐÐÊÇ·ñÖ»¶Á¡£
  ²ÎÊýnew_line_typeÓÃÓÚÖ¸¶¨ÏÂÒ»ÐÐµÄÀàÐÍ£¬²ÎÊýnew_line_readonlyÓÃÓÚÖ¸¶¨ÏÂÒ»ÐÐÊÇ·ñÖ»¶Á¡£

  The following functions are used to create a new line.
  Pre_line_type type parameter is used to specify the line, pre_line_readonly parameter is used to specify the line is read-only.
  New_line_type parameter is used to specify the type of the next line, new_line_readonly parameter is used to specify the next line is read-only.
*/

int Console_NewLine(int pre_line_type, int pre_line_readonly)
{
  console_changed=1;

  if (strlen((const char *)Edit_Line)||Line[Current_Line].type==LINE_TYPE_OUTPUT)
    {
      //Èç¹ûÒÑ¾­ÊÇËùÄÜ´æ´¢µÄ×îºóÒ»ÐÐ£¬ÔòÉ¾³ýµÚÒ»ÐÐ¡£
      //If this is the last line we can store, delete the first line.
      if (Last_Line == LINE_MAX - 1)
	{
	  free(Line[0].str);
	  for (int i = 0; i < Last_Line; i++)
	    {
	      Line[i].disp_len = Line[i + 1].disp_len;
	      Line[i].readonly = Line[i + 1].readonly;
	      Line[i].start_col = Line[i + 1].start_col;
	      Line[i].str = Line[i + 1].str;
	      Line[i].type = Line[i + 1].type;
	    }
	  Last_Line--;

	  if (Start_Line > 0) Start_Line--;
	}

      if (Line[Last_Line].type == LINE_TYPE_OUTPUT && strlen((const char *)Edit_Line) == 0) Console_Output((const Char *)"Done");

      //½«Edit_LineµÄÄÚÈÝ¿½±´¸ø×îºóÒ»ÐÐ¡£
      //Edit_Line copy the contents to the last line.

      if ((Line[Last_Line].str = (Char *)malloc(strlen((const char *)Edit_Line) + 1)) == nullptr) return CONSOLE_MEM_ERR;
      strcpy((char *)Line[Last_Line].str, (const char *)Edit_Line);

      if ((Line[Last_Line].disp_len = Console_GetDispLen(Line[Last_Line].str)) == CONSOLE_ARG_ERR) return CONSOLE_ARG_ERR;
      Line[Last_Line].type = pre_line_type;
      Line[Last_Line].readonly = pre_line_readonly;
      Line[Last_Line].start_col = 0;

      Edit_Line[0] = '\0';

      Last_Line++;

      Cursor.x = 0;

      if ((Last_Line - Start_Line) == LINE_DISP_MAX)
	{
	  Start_Line++;
	}
      else
	{
	  Cursor.y++;
	}

      Line[Last_Line].str = Edit_Line;
      Line[Last_Line].readonly = 0;
      Line[Last_Line].type = LINE_TYPE_INPUT;
      Line[Last_Line].start_col = 0;
      Line[Last_Line].disp_len = 0;

      return CONSOLE_NEW_LINE_SET;
    }
  else
    {
      return CONSOLE_NO_EVENT;
    }
}

/*
  The following function is used to delete a character before the cursor.
*/

// removes history line i (not the edit line): no clipboard, no cursor change
static void console_remove_line(int i){
  if (Line[i].str)
    free(Line[i].str);
  for (;i<Last_Line;++i)
    Line[i]=Line[i+1];
  Line[i].readonly=0;
  Line[i].type=LINE_TYPE_INPUT;
  Line[i].start_col=0;
  Line[i].disp_len=0;
  Line[i].str=nullptr;
  --Last_Line;
}

// a LINE_TYPE_CONT row inserted at index i (the lines below, edit line included, move down)
static __attribute__((noinline)) bool console_insert_cont(int i){
  if (Last_Line>=LINE_MAX-1)
    return false;
  for (int j=Last_Line+1;j>i;--j)
    Line[j]=Line[j-1];
  Line[i].str=(Char *)malloc(2);
  if (!Line[i].str)
    return false;
  Line[i].str[0]=1;
  Line[i].str[1]=0;
  Line[i].type=LINE_TYPE_CONT;
  Line[i].readonly=1;
  Line[i].start_col=0;
  Line[i].disp_len=1;
  ++Last_Line;
  return true;
}
// history result l gets a new text drawn on rows rows (F4 forms, main.cc); false if it can't
bool console_replace_result(int l,const char * text,int rows){
  int cur=0;
  while (l+1+cur<Last_Line && Line[l+1+cur].type==LINE_TYPE_CONT)
    ++cur;
  if (rows<1)
    rows=1;
  if (Last_Line+(rows-1-cur)>=LINE_MAX-1)
    return false;
  Char * s=(Char *)malloc(strlen(text)+1);
  if (!s)
    return false;
  strcpy((char *)s,text);
  free(Line[l].str);
  Line[l].str=s;
  Line[l].disp_len=Console_GetDispLen(s);
  for (;cur>rows-1;--cur)
    console_remove_line(l+1);
  for (;cur<rows-1;++cur)
    console_insert_cont(l+1);
  console_changed=1;
  return true;
}

int Console_Backspace()
{
  console_changed=1;
  if (Last_Line>0 && Current_Line<Last_Line){
    int i=Current_Line;
    while (i+1<Last_Line && Line[i+1].type==LINE_TYPE_CONT) // a 2D result goes as a whole
      console_remove_line(i+1);
    if (Edit_Line==Line[i].str)
      Edit_Line=Line[i+1].str;
    if (Line[i].str){
      copy_clipboard((const char *)Line[i].str);
      free(Line[i].str);
    }
    for (;i<Last_Line;++i){
      Line[i]=Line[i+1];
    }
    Line[i].readonly = 0;
    Line[i].type = LINE_TYPE_INPUT;
    Line[i].start_col = 0;
    Line[i].disp_len = 0;
    Line[i].str=nullptr;
    --Last_Line;
    if (Start_Line>0)
      --Start_Line;
    else {
      if (Cursor.y>0)
	--Cursor.y;
    }
    if (Last_Line==0 && Current_Line==0){ // workaround
      char buf[strlen((const char*)Edit_Line)+1];
      strcpy(buf,(const char*)Edit_Line);
      Console_Init();
      Console_Clear_EditLine();
      if (buf[0])
	Console_Input((const Char *)buf);
      //std::string status(giac::print_INT_(Last_Line)+" "+(giac::print_INT_(Current_Line)+" ")+giac::print_INT_(Line[Current_Line].str)+" "+(const char*)Line[Current_Line].str);
      //DefineStatusMessage(status.c_str(),1,0,0);
      //DisplayStatusArea();
    }
    Console_Disp(1);
    return CONSOLE_SUCCEEDED;
  }
  int return_val = Console_DelStr(Edit_Line, Current_Col, 1);
  if (return_val != CONSOLE_SUCCEEDED) return return_val;
  Line[Current_Line].disp_len = Console_GetDispLen(Edit_Line);
  return_val=Console_MoveCursor(CURSOR_LEFT);
  Console_Disp(0);
  return return_val;
}

/*
  ÒÔÏÂº¯ÊýÓÃÓÚ´¦Àí°´¼ü¡£
  The following functions are used to deal with the key.
*/

unsigned translate_fkey(unsigned input_key){
  if (input_key==KEY_CHAR_MAT) input_key=KEY_CTRL_F10;
  if (input_key==KEY_CTRL_QUIT) input_key=KEY_CTRL_F16;
  return input_key;
}

void chk_clearscreen(){
  // 2nd clear on an empty line: the card clear asks with (KhiCAS's full screen was shown)
  static const char * const yesno[]={"Clear history","Cancel"};
  if (Last_Line && focus_choose("Clear the history?",yesno,2)==0){
    Console_Init();
    Console_Clear_EditLine();
  }
  Console_Disp(1);
}

void reload_edptr(const char * filename,textArea *r_edptr){
  if (r_edptr){
    std::string s(merge_area(r_edptr->elements));
    copy_clipboard(s);
    s="\n";
    r_edptr->elements.clear();
    r_edptr->clipline=-1;
    r_edptr->filename=remove_path(remove_extension(filename))+".py";
    load_script(r_edptr->filename.c_str(),s);
    if (s.empty())
      s="\n";
    // cout << "script " << r_edptr->filename << endl;
    r_edptr->editable=true;
    r_edptr->changed=false;
    r_edptr->python=FLOWCE_PYTHON;
    r_edptr->elements.clear();
    r_edptr->y=0;
    add(r_edptr,s);
    r_edptr->line=0;
    r_edptr->pos=0;
  }
}

bool inputdouble(const char * msg1,double & d){
  std::string s1;
  if (inputline(msg1,"New value?",s1,false)==KEY_CTRL_EXIT)
    return false;
  return !s1.empty() && stringtodouble(s1,d); // (nothing typed: no value. Enter alone set the clock to 00:00)
}

  static string print_INT_(int i) {
    char c[sizeof("-8388608")];
    boot_sprintf(c, "%d", i);
    return c;
  }

  static string hexa_print_INT_(int i){
    char c[sizeof("0xffffff")];
    boot_sprintf(c, "0x%x", i);
    return c;
  }
  int chartab(){
    // display table
    drawRectangle(0,18,LCD_WIDTH_PX,LCD_HEIGHT_PX-18,_WHITE);
    // os_draw_string(0,0,_BLACK,_WHITE,"Select char");
    Printxy(0,0, "Select char (zoom)",TEXT_MODE_NORMAL);
    constexpr const int dy=16;
    for (int r=0;r<6;++r){
      for (int c=0;c<16;++c){
        const int currc=32+16*r+c;
        const char buf[8]={(char)(currc==127?'X':currc),32,0};
        Printxy(1+14*c,dy+16*r,buf,0);
      }
    }
    static int row=0,col=0;
    for (;;){
      col &= 0xf;
      if (row<0) row=5; else if (row>5) row=0;
      const int currc=32+16*row+col;
      const char buf[8]={(char)(currc==127?'X':currc),32,0};
      Printxy(1+14*col,dy+16*row,buf,1); // draw char selected
      char s[sizeof("Current # 127 0x7f  ")];
      boot_sprintf(s, "Current %c %d 0x%x  ", (char)currc, currc, currc);
      Printxy(0,16*10,s,TEXT_MODE_NORMAL);
      // interaction
      int key; ck_getkey(&key);
      Printxy(1+14*col,dy+16*row,buf,0); // undo draw char selected
      if (key==KEY_CTRL_EXIT){
	drawRectangle(0,18,LCD_WIDTH_PX,LCD_HEIGHT_PX-18,_WHITE);
	return -1;
      }
      if (key==KEY_CTRL_EXE){
	drawRectangle(0,18,LCD_WIDTH_PX,LCD_HEIGHT_PX-18,_WHITE);
	return currc;
      }
      if (key==KEY_CTRL_LEFT)
	--col;
      if (key==KEY_CTRL_RIGHT)
	++col;
      if (key==KEY_CTRL_UP)
	--row;
      if (key==KEY_CTRL_DOWN)
	++row;
    }
  }


  // the keys that type text (the keys that open a screen are the console's: a form or a value prompt ignores them)
  const char * keytostring(int key,int keyflag,bool py){
    switch (key){
    case KEY_CHAR_PLUS:
      return "+";
    case KEY_CHAR_MINUS:
      return "-";
    case KEY_CHAR_PMINUS: // TI's (-): a minus sign (KhiCAS: _, the unit prefix of 5_m)
      return "-";
    case KEY_CHAR_MULT:
      return "*";
    case KEY_CHAR_DIV:
      return "/";
    case KEY_CHAR_POW:
      return "^";
    case KEY_CHAR_ROOT:
      return "sqrt(";
    case KEY_CHAR_SQUARE:
      return py?"**2":"^2";
    case KEY_CHAR_RECIP:
      return py?"**-1":"^-1";
    case KEY_CTRL_XTT:
      return xthetat?"t":"x";
      //return "x";
    case KEY_CHAR_LN: // ln( reads as the natural log; log( would read as base 10
      return "ln(";
    case KEY_CHAR_LOG:
      return "log10(";
    case KEY_CHAR_EXPN10:
      return "10^(";
    case KEY_CHAR_EXPN:
      return "exp(";
    case KEY_CHAR_EXP:
      return "e";
    case KEY_CHAR_SIN:
      return "sin(";
    case KEY_CHAR_COS:
      return "cos(";
    case KEY_CHAR_TAN:
      return "tan(";
    case KEY_CHAR_ASIN:
      return "asin(";
    case KEY_CHAR_ACOS:
      return "acos(";
    case KEY_CHAR_ATAN:
      return "atan(";
    case KEY_CHAR_STORE:
      // if (keyflag==1) return "inf";
      return "=>";
    case KEY_CHAR_IMGNRY:
      return "i";
    case KEY_CHAR_PI:
      return "pi";
    case KEY_CHAR_ANS:
      return "ans()";
    case KEY_CHAR_COMMA:
      // if (keyflag==1) return "solve(";
      return ",";
    case KEY_CHAR_LPAR:
      return "(";
    case KEY_CHAR_RPAR:
      return ")";
    case KEY_CHAR_LBRCKT:
      return "[";
    case KEY_CHAR_RBRCKT:
      return "]";
    case KEY_CHAR_LBRACE:
      return "{";
    case KEY_CHAR_RBRACE:
      return "}";
    case KEY_CHAR_EQUAL:
      return "=";
    case KEY_CTRL_PASTE:
      return paste_clipboard();
    }
    return nullptr;
  }

  // 2D: a command chosen as name( goes in as its template, a box per required argument (irem(,)),
  // the caret in the first one; name() if the catalog has no signature for it
  static int console_apply_action(const char * text,bool menu);
  static int console_input_call(const char * s,bool take=true){
    char buf[64];
    const int l=strlen(s);
    int c=l,n=focus_call_template(s,buf,sizeof(buf),&c);
    if (!n){
      if (l>60)
        return Console_Input((const Char *)s);
      strcpy(buf,s);
      strcpy(buf+l,")");
      n=l+1;
      c=l;
    }
    if (take && console_apply_action(buf,true)) return CONSOLE_SUCCEEDED; // (what is typed goes in it)
    const int r=Console_Input((const Char *)buf);
    for (int b=n-c;b>0;--b)
      Console_MoveCursor(CURSOR_LEFT);
    return r;
  }

  // Focus: the command search (focus_catalog.cc) opened with query q. Its choice goes to the edit
  // line, replacing the back chars before the caret (the word that was the query); in 2D a
  // name( is inserted as its template, as the function keys do. The caller redraws
  // (Console_Disp(1)).
  static bool console_search(const char * q,int back){
    const int back0=back;
    char out[64];
    if (!focus_catalog(q,out,sizeof(out)-1) || !out[0])
      return false;
    to_edit_line();
    for (;back>0 && Current_Col>0;--back){ // Console_Backspace would redraw at each char
      Console_DelStr(Edit_Line,Current_Col,1);
      Line[Current_Line].disp_len=Console_GetDispLen(Edit_Line);
      Console_MoveCursor(CURSOR_LEFT);
    }
    const int l=strlen(out);
    if (console_input2d() && l>1 && out[l-1]=='(')
      console_input_call(out,back0==0); // (a name typed after something and completed: it stays there)
    else
      Console_Input((const Char *)out);
    return true;
  }

  bool console_help_insert(bool warn=true){
    if (!Edit_Line)
      return false;
    char buf[strlen((char *)Edit_Line)+1];
    strcpy(buf,(char *)Edit_Line);
    buf[Line[Current_Line].start_col+Cursor.x]=0;
    // the command search; the name being typed before the caret as query
    int e=strlen(buf),w,p=0;
    if (e && buf[e-1]=='('){ // sin(: the name and its (
      p=1;
      --e;
    }
    for (w=e;w>0 && (is_alphanum(buf[w-1]) || buf[w-1]=='_');--w) ;
    while (w<e && buf[w]>='0' && buf[w]<='9') // 2sin: the name starts at its first letter
      ++w;
    if (e-w<2) // a number or a variable (x): nothing to complete, an empty search
      return console_search("",0);
    buf[e]=0;
    return console_search(buf+w,e-w+p);
  }

string adjust(const char * s,int L=12){
  const int l=strlen(s);
  string res(s);
  if (l>L)
    res=res.substr(0,L);
  else {
    for (int i=0;i<L-l;++i)
      res += ' ';
  }
  return res;
}

void set_xcas_status(){
  statuslinemsg(session_filename);
  statusline(0);
}

void console_disp_status(int keyflag){
  focus_bar(keyflag);
  set_xcas_status();
}

// keys that insert a value or a function name (pi, x, ans(), sin(, sqrt(...): after a value they
// mean a product on a TI, so an explicit '*' is inserted first (plain letter/digit keys are not
// concerned, typing a command name letter by letter must keep working)
static bool ti_value_key(int key){
  switch (key){
  case KEY_CHAR_PI: case KEY_CTRL_XTT: case KEY_CHAR_ANS: case KEY_CHAR_EXP: case KEY_CHAR_IMGNRY:
  case KEY_CHAR_SIN: case KEY_CHAR_COS: case KEY_CHAR_TAN: case KEY_CHAR_ASIN: case KEY_CHAR_ACOS: case KEY_CHAR_ATAN:
  case KEY_CHAR_ROOT: case KEY_CHAR_LN: case KEY_CHAR_LOG: case KEY_CHAR_EXPN: case KEY_CHAR_EXPN10:
    return true;
  }
  return false;
}

// is the char before the cursor the end of a value (digit, letter, closing bracket, factorial)?
// letter: only a letter (a name's end: what comes next would join it, pi sin -> pisin)
static bool console_prev_is_value(bool letter=false){
  if (Line[Current_Line].readonly)
    return false;
  int pos=Console_GetActualPos(Edit_Line,Current_Col);
  if (pos<=0)
    return false;
  const char c=Edit_Line[pos-1];
  if ((c>='a' && c<='z') || (c>='A' && c<='Z'))
    return true;
  return !letter && ((c>='0' && c<='9') || c==')' || c==']' || c=='!');
}

// Close brackets left open on the input line, as TI-OS does on ENTER: "sin(x" -> "sin(x)".
// Lines with strings left open, a // comment or a mismatched closer are left untouched.
static __attribute__((noinline)) void console_autoclose(Char * s){
  char stack[64];
  int n=0,l=strlen(s);
  bool str=false;
  for (int i=0;i<l;++i){
    const char c=s[i];
    if (str){
      if (c=='\\')
        ++i;
      else if (c=='"')
        str=false;
      continue;
    }
    if (c=='"'){ str=true; continue; }
    if (c=='/' && s[i+1]=='/')
      return;
    if (c=='(' || c=='[' || c=='{'){
      if (n==int(sizeof(stack)))
        return;
      stack[n++]=c;
    }
    else if (c==')' || c==']' || c=='}'){
      if (!n || stack[--n]!=(c==')'?'(':c==']'?'[':'{'))
        return;
    }
  }
  if (str || !n || l+n>=EDIT_LINE_MAX)
    return;
  while (n){
    const char o=stack[--n];
    s[l++]=(o=='('?')':o=='['?']':'}');
  }
  s[l]=0;
}

// called when the input line is committed with EXE, before it goes to history and evaluation
// An empty slot left in the line (a template's box: integrate(,x), sqrt(), ()/(), limit(f,x,),
// or an operator at the end: 2+): its position, or -1. ENTER then moves there instead of
// evaluating, like an online calculator that points at the missing box.
// the call around position i is an application (area(...)): its empty boxes may stay empty (the
// bounds left out: where the curves meet; answer.cc drops them)
static __attribute__((noinline)) bool app_call_at(const char * s,int i){
  int d=0;
  for (int k=i-1;k>=0;--k){
    if (s[k]==')' || s[k]==']' || s[k]=='}') ++d;
    else if (s[k]=='(' || s[k]=='[' || s[k]=='{'){
      if (d){ --d; continue; }
      int b=k;
      while (b>0 && s[b-1]>='a' && s[b-1]<='z') --b;
      static const char * const names[]={"area","volume","arclength","surfacearea","average","cases"};
      for (unsigned j=0;j<sizeof(names)/sizeof(*names)-(s[i]!=')');++j) // (cases: its last condition only, otherwise)
        if ((int)strlen(names[j])==k-b && !strncmp(s+b,names[j],k-b)) return true;
      return false;
    }
  }
  return false;
}
static __attribute__((noinline)) int console_empty_slot(const char * s){
  const int n=strlen(s);
  int row=0; // the open [ since the last parenthesis
  bool str=false;
  for (int i=0;i<n;++i){
    const char c=s[i];
    if (c=='"' && (i==0 || s[i-1]!='\\'))
      str=!str;
    if (str)
      continue;
    if ((c=='=' || c=='<' || c=='>') && i+1<n && (s[i+1]==')' || s[i+1]==',')) // x=2's value
      return i+1;
    if (c=='(' && i+1<n && (s[i+1]=='<' || s[i+1]=='>')) // the algebra menu's solve(>,x)
      return i+1;
    if (c=='(' || c==')') row=0;
    if ((c=='[' && row) || (c==',' && s[i+1]==']')) // a matrix's empty cell: [[, or ,]
      if (i+1<n && (s[i+1]==']' || (c=='[' && s[i+1]==',')))
        return i+1;
    if (c=='[') ++row;
    if (c==']') --row;
    if ((c=='(' || c==',') && i+1<n && (s[i+1]==',' || (c==',' && s[i+1]==')')))
      if (!app_call_at(s,i+1))
      return i+1;
    if (c=='(' && i+1<n && s[i+1]==')'){
      int b=i;
      while (b>0 && ((s[b-1]>='a' && s[b-1]<='z') || (s[b-1]>='0' && s[b-1]<='9')))
        --b;
      if (b==i)
        return i+1; // ()/(): an empty group
      // a template's function with nothing inside: " name " in this list
      const char * p=" sqrt abs surd integrate int diff sum limit exp ln log log10 sin cos tan ";
      for (;(p=strchr(p,' '))!=0 && p[1];++p){
        if (!strncmp(p+1,s+b,i-b) && p[1+i-b]==' ')
          return i+1;
      }
    }
  }
  int e=n;
  while (e>0 && s[e-1]==' ')
    --e;
  if (e>1 && (s[e-1]=='*' || s[e-1]=='+') && s[e-2]=='>' && (e<3 || s[e-3]=='=')) // (DeltaCE) x^4-1=>* factors, =>+: partial fractions
    return -1;
  if (e>0 && !str && strchr("+-*/^(",s[e-1])) // x^2+ and x^2+( (unclosed: evaluated to undef)
    return e;
  return -1;
}

static void console_prepare_input(){
  if (!Edit_Line || !Edit_Line[0])
    return;
  console_autoclose(Edit_Line); // the pre-pass (khicas_implicit_mult) runs in do_run, so the
  Line[Current_Line].disp_len=Console_GetDispLen(Edit_Line); // history keeps what was typed
}

// a menu's template: inserted with the cursor in its first slot (back: cursor moves left after insertion)
struct quick_item { const char * label; const char * text; signed char back; };
static int console_insert_template(const quick_item & q){
  const int r=Console_Input((const Char *)q.text);
  for (int b=q.back;b>0;--b)
    Console_MoveCursor(CURSOR_LEFT);
  return r;
}

// A function chosen in a menu or in the search acts on what is typed when the caret ends the line:
// x^2-1 then Factor gives factor(x^2-1), x^2 then Antiderivative integrate(x^2,x), x^2-4=0 then
// Solve in C csolve(x^2-4=0): console_apply_action. The first ones (solve to analyze), on an
// empty line, act on the last answer: factor(Ans), as a TI's menus paste Ans>Frac. ENTER evaluates
// as usual. A slot left empty gets the caret: integrate(x^2,x,|,), limit(1/x,x,|). The caret ends the
// line also before brackets that closed themselves (sin(x|) is sin(x) typed). Elsewhere (the
// caret inside the line, nothing to act on) the template goes in, after a * when a letter is
// before the caret (x then integrate( would read xintegrate). 1 if done.
// the line is one expression an action can take: no top-level = (eq: an equation is fine),
// :=, => or comma (list: fine), and not ending with an operator. f(x)=1+x then the integral:
// f(x)=1+x*integral (the user's f(x)=1+x*int(f(t^2),t,-1,1)), not integrate((f(x)=1+x),x)
static __attribute__((noinline)) bool console_wrappable(const char * e,bool eq,bool list){
  int d=0;
  char last=0;
  for (const char * p=e;*p;++p){
    const char c=*p;
    if (c=='(' || c=='[' || c=='{') ++d;
    else if (c==')' || c==']' || c=='}') --d;
    else if (!d && c==',' && !list) return false;
    else if (!d && c=='=' && p[1]!='=' && (p==e || !strchr("=<>!:",p[-1]))){
      if (!eq || p[1]=='>') return false;
    }
    else if (!d && c==':' && p[1]=='=') return false;
    if (c!=' ') last=c;
  }
  return last && !strchr("+-*/^=,(<>",last);
}
// where the line's top-level relation c is (= : the equation's, not of <= or !=), else -1
static int top_sign(const char * e,char c){
  for (int i=0,d=0;e[i];++i){
    if (strchr("([{",e[i])) ++d;
    else if (strchr(")]}",e[i])) --d;
    else if (!d && e[i]==c && (c!='=' || !i || !strchr("<>!:=",e[i-1]))) return i;
  }
  return -1;
}
static bool has_letter(const char * e,char c){ // as a name of its own
  for (const char * p=e;(p=strchr(p,c))!=0;++p)
    if ((p==e || (!isalpha((unsigned char)p[-1]) && p[-1]!='_')) && !isalnum((unsigned char)p[1]) && p[1]!='_') return true;
  return false;
}

// (DeltaCE) the variable an action (solve, diff, integrate, limit, series, subst) works in on
// expr: x, or the one letter expr has when it has no x (3b+2=11: b; 2t^2+5t: t; ans(): the last
// answer's), read from its text: names before ( are functions, _km units, e pi i oo constants; a
// name of several letters other than a Greek one (ab: a*b) leaves x. (Calling giac to parse it
// from here reset the calculator: the popover's memory state.)
static int greek_name(const char * s,int n){
  static const char * const g[]={"alpha","beta","gamma","delta","theta","lambda","mu","phi","omega","rho","sigma","tau",0};
  for (int i=0;g[i];++i) if ((int)strlen(g[i])==n && !strncmp(s,g[i],n)) return 1;
  return 0;
}
static void console_action_var(const char * expr,char * var,int cap){
  strcpy(var,"x");
  const char * s=expr;
  if (!strcmp(expr,"ans()")){
    const int l=focus_result_line();
    if (l<0 || !Line[l].str) return;
    s=(const char *)Line[l].str;
  }
  const char * found=0;
  int flen=0,many=0;
  for (int i=0;s[i];){
    const char c=s[i];
    if (c=='"'){ // a string
      for (++i;s[i] && s[i]!='"';++i) if (s[i]=='\\' && s[i+1]) ++i;
      if (s[i]) ++i;
      continue;
    }
    if ((c>='0' && c<='9') || c=='.'){ // a number (2e-3; 2t is 2 then t)
      while ((s[i]>='0' && s[i]<='9') || s[i]=='.') ++i;
      if (s[i]=='e' && ((s[i+1]>='0' && s[i+1]<='9') || ((s[i+1]=='-' || s[i+1]=='+') && s[i+2]>='0' && s[i+2]<='9')))
        for (i+=2;s[i]>='0' && s[i]<='9';) ++i;
      continue;
    }
    if (isalpha((unsigned char)c) || c=='_'){
      int j=i;
      while (isalnum((unsigned char)s[j]) || s[j]=='_') ++j;
      int k=j;
      while (s[k]==' ') ++k;
      const int n=j-i;
      const bool skip=s[k]=='(' || c=='_' || (n==1 && (c=='e' || c=='i')) || (n==2 && !strncmp(s+i,"pi",2)) ||
        (n==2 && !strncmp(s+i,"oo",2)) || (n==3 && !strncmp(s+i,"inf",3)) || (n==8 && !strncmp(s+i,"infinity",8));
      if (!skip){
        if (n==1 && c=='x') return; // x is there
        if (n>1 && !greek_name(s+i,n)) many=1; // ab: a*b
        else if (!found){ found=s+i; flen=n; }
        else if (flen!=n || strncmp(found,s+i,n)) many=1;
      }
      i=j;
      continue;
    }
    ++i;
  }
  if (found && !many && flen<cap){ memcpy(var,found,flen); var[flen]=0; }
}
// the call text is with the expression e in its first slot; at: the caret to set, -1: its first empty slot
static __attribute__((noinline)) std::string action_call(const char * text,const char * e,int & at){
  const char * open=strchr(text,'(')+1;
  std::string s(text,open-text); // factor(
  at=-1;
  if (!strncmp(open,"[,]",3)){ // a system: the line is its first equation
    s+="["; s+=e;
    if (top_sign(e,',')<0) s+=",";
    at=s.size();
    s+=open+2;
    return s;
  }
  const bool ineq=*open=='>',dq=!strncmp(text,"desolve(",8),sum=!strncmp(text,"sum(",4) || !strncmp(text,"product(",8);
  const int q=top_sign(e,'=');
  if (dq && q<0) s+="diff(y,x)=";
  if (ineq && q>=0){ s+=std::string(e,q); s+=">"; s+=e+q+1; } // (x^2-4=0: x^2-4>0)
  else {
    s+=e;
    if (ineq && top_sign(e,'<')<0 && top_sign(e,'>')<0) s+=">";
  }
  if (ineq) at=s.size();
  char rest[64]; // ) or ,x) or ,x,,) or ,x=)
  const char * t=dq?strstr(open,"=,")+1:open+ineq;
  if (strlen(t)>40) return s;
  strcpy(rest,t);
  // (DeltaCE) in the expression's own letter when it has no x: 3b+2=11 solved for b, 5t^2 in t
  if (rest[0]==',' && (rest[1]=='x' || (sum && rest[1]=='k') || strstr(text,"laplace(")) && rest[1] && rest[2] && strchr(",)=",rest[2]) && !dq){
    char v[16];
    console_action_var(e,v,sizeof(v));
    if (sum && (has_letter(e,'k') || has_letter(e,'n'))) strcpy(v,has_letter(e,'k')?"k":"n");
    else if (!strcmp(v,"x") && !has_letter(e,'x')) v[0]=rest[1]; // (no letter: the template's)
    const int l=strlen(v);
    memmove(rest+1+l,rest+2,strlen(rest+2)+1);
    memcpy(rest+1,v,l);
  }
  s+=rest;
  return s;
}
// menu: from KhiCAS' own menus or the search (abs is the modulus there; in the symbols |x| goes where the caret is)
static int console_apply_action(const char * text,bool menu){
  static const char * const acts[]={"solve(","factor(","expand(","simplify(","partfrac(","integrate(","diff(","limit(","series(","subst(","analyze(",
    "sum(","product(","desolve(","abs(","plot(","cases("}; // (the first 11 on the last answer too; the others besides the functions with a name, focus.cc)
  const char * open=strchr(text,'(');
  if (!open || !open[1] || !console_input2d() || !Edit_Line)
    return 0;
  int act=-1;
  for (unsigned i=0;i<sizeof(acts)/sizeof(acts[0]) && act<0;++i)
    if (open-text+1==(int)strlen(acts[i]) && !strncmp(text,acts[i],open-text+1)) act=i;
  if (act==14 && !menu) return 0;
  const int named=focus_fn_named(text);
  if (act<0 && !named) return 0;
  const char * e=(const char *)Edit_Line;
  const int len=strlen(e),caret=console_caret();
  int off=0,n=len;
  const int sys=focus_fn_arg(e,&off,&n); // (a line shown by its function's name: the function is changed, what is shown stays)
  if (sys==2 && !strncmp(open,"([,]",4)) return 1; // (a system already)
  bool at_end=len && caret>=0;
  if (!sys || caret<off+n)
    for (int i=caret;at_end && i<len;++i)
      at_end=e[i]==')';
  if (at_end && caret>0 && caret<len && e[caret-1]=='(') at_end=false;
  // solve, factor, analyze...: the whole line wherever the caret is, but in a place left to fill (2*, an empty box)
  const bool whole=len && caret>=0 && (named==2 || act==8 || act==15) && !(caret>0 && strchr("+-*/^=(,<>",e[caret-1]) && strchr("+*/^=),<>",e[caret]));
  if (whole) at_end=true;
  const bool eq=!strncmp(text,"solve(",6) || !strncmp(text,"csolve(",7) || !strncmp(text,"fsolve(",7) || !strncmp(text,"implicitdiff(",13) || !strncmp(text,"desolve(",8) ||
    (!(isalpha((unsigned char)e[off]) && e[off+1]=='(') && (!strncmp(text,"factor(",7) || !strncmp(text,"expand(",7) || !strncmp(text,"simplify(",9) || !strncmp(text,"cfactor(",8))); // (both sides; not of a definition, f(x)=...)
  std::string expr;
  { std::string t(e+off,n); if (at_end && console_wrappable(t.c_str(),eq,!strncmp(open,"([,]",4))) expr=t; }
  if (expr.empty() && (sys==2 || (at_end && named && top_sign(e+off,'=')>=0 && console_wrappable(e+off,true,true)))){ // (nothing sensible to put after it either)
    focus_status_keep(sys==2?"Not for a system":act==0 && top_sign(e+off,',')>=0?"Use Solve a system":"Not for an equation");
    return 1;
  }
  if (expr.empty() && whole){ focus_status_keep("Not for this line"); return 1; }
  if (expr.empty()){
    if (!len && act>=0 && act<11 && focus_result_line()>=0
#ifdef FLOWCE_SERIES // (not after a definition or an equation, a_n=(2n+1)/(3n): lim Ans a_n was typed)
           && !strchr((const char *)Line[focus_result_line()].str,'=') && !strstr((const char *)Line[focus_result_line()].str,"defined")
#endif
           )
      expr="ans()";
    else {
      if (caret>0 && (isalpha((unsigned char)e[caret-1]) || e[caret-1]=='_'))
        Console_Input((const Char *)"*");
      return 0;
    }
  }
  int at;
  const std::string s=action_call(text,expr.c_str(),at);
  Console_Clear_EditLine();
  Console_Input((const Char *)s.c_str());
  if (at<0){
    const char * p=s.c_str(),* c=p+(open-text)+1+expr.size(); // (what follows the expression)
    for (;*c && c[1] && at<0;++c)
      if ((c[0]==',' && (c[1]==',' || c[1]==')')) || (c[0]=='=' && c[1]==')')) at=c+1-p; // the first empty slot
  }
  if (at<0) at=focus_fn_end((const char *)Edit_Line); // (where it was typed: the call is not shown)
  if (at>=0) console_set_caret(at);
  return 1;
}

// DeltaCE: analyze(f) typed or from the calculus menu: the analysis of f (focus_steps.cc), ans()
// as the answer it stands for; false if f is empty
static bool console_analyze(const char * line){
  const char * a=line+8, * end=a+strlen(a);
  while (end>a && end[-1]==' ') --end;
  if (end>a && end[-1]==')') --end; // (its closing parenthesis)
  if (end==a) return false;
  const int rl=focus_result_line();
  const char * ans=rl>=0 && Line[rl].str?(const char *)Line[rl].str:"0";
  int na=0;
  for (const char * p=a;(p=strstr(p,"ans()")) && p<end;p+=5) ++na;
  const int n=end-a,cap=n+((int)strlen(ans)+2)*na+1;
  char * buf=(char *)malloc(cap);
  if (!buf) return false;
  int k=0;
  for (const char * p=a;p<end;){
    if (!strncmp(p,"ans()",5)){ buf[k++]='('; strcpy(buf+k,ans); k+=strlen(ans); buf[k++]=')'; p+=5; }
    else buf[k++]=*p++;
  }
  buf[k]=0;
  focus_analyze(buf);
  free(buf);
  return true;
}
// (DeltaCE) right arrow on an answer shown large (an expression in a letter): what to do next with
// it, done at once (Value at: its box to fill). -1: not such an answer (the key does what it did)
// the answer shown or selected if the actions apply to it (an expression in its letter, v), else 0
static const char * console_action_answer(char * v,int cap){
  const int rl=focus_result_line();
  if (rl<0 || !Line[rl].str) return 0;
  const char * a=(const char *)Line[rl].str;
  if (strchr(a,'=') || strchr(a,'[') || strchr(a,'"') || strchr(a,'<') || strchr(a,'>')) return 0; // (solutions, lists, text)
  console_action_var("ans()",v,cap);
  const int vn=strlen(v);
  bool has=false; // the letter in the answer (2x: x; exp(x): x; not a number)
  for (const char * p=a;(p=strstr(p,v))!=0;p+=vn)
    if ((p==a || (!isalpha((unsigned char)p[-1]) && p[-1]!='_')) && !isalnum((unsigned char)p[vn]) && p[vn]!='(' && p[vn]!='_') has=true;
  return has?a:0;
}
static const char * const answer_labels[]={"Factor","Expand","Simplify","Solve = 0","Derivative","Integral","Value at","Graph","Analyze"};
// (DeltaCE) the row under an answer shown large (focus.cc): its likeliest actions, their number
// (0: none). A function (sin, ln, sqrt): Derivative, Integral, Graph; else Factor (Expand for a
// product or a power of a sum), Solve = 0, Graph.
int console_answer_row(const char ** lab,signed char * idx){
  char v[16];
  const char * a=console_action_answer(v,sizeof(v));
  if (!a) return 0;
  bool fn=false;
  for (const char * p=a;*p && !fn;++p) fn=isalpha((unsigned char)p[0]) && p[1]=='(';
  static const signed char calc[3]={4,5,7},alg[3]={0,3,7}; // (indexes in answer_labels)
  for (int i=0;i<3;++i) idx[i]=fn?calc[i]:alg[i];
  if (!fn && (strstr(a,")*") || strstr(a,"*(") || strstr(a,")^"))) idx[0]=1;
  for (int i=0;i<3;++i) lab[i]=answer_labels[(int)idx[i]];
  return 3;
}
// the actions on the answer: pick (an index in answer_labels), or the list of all (pick < 0)
static int console_answer_actions(int pick){
  char v[16];
  const char * a=console_action_answer(v,sizeof(v));
  if (!a) return -1;
  const int vn=strlen(v);
  const char * const * labels=answer_labels;
  static const char * const how[]={"factor(ans())","expand(ans())","simplify(ans())","solve(ans()=0,@)","diff(ans(),@)","integrate(ans(),@)","","",""};
  const int c=pick>=0?pick:focus_list("Use this answer",labels,9,0,0,0);
  if (c<0){ Console_Disp(1); return CONSOLE_SUCCEEDED; }
  if (c==6) // Value at: subst(Ans, x=[]) with the caret in the box
    return console_apply_action("subst(,x=)",false)?CONSOLE_SUCCEEDED:-1;
  if (c==8){ console_analyze("analyze(ans())"); Console_Disp(1); return CONSOLE_SUCCEEDED; }
  char buf[64];
  int k=0;
  if (c==7){ strcpy(buf,"plot("); k=5; } // (the answer's text: the graph is not a calculation of Ans)
  const char * src=c==7?a:how[c];
  for (;*src && k<(int)sizeof(buf)-20;++src){
    if (*src=='@'){ strcpy(buf+k,v); k+=vn; }
    else buf[k++]=*src;
  }
  if (c==7){ if (*src) return -1; buf[k++]=')'; } // (too long to graph from here)
  buf[k]=0;
  Console_Clear_EditLine();
  Console_Input((const Char *)buf);
  console_prepare_input();
  return Console_NewLine(LINE_TYPE_INPUT,1);
}
extern volatile char oom_soft; // allocator_custom.c
void answer_prepass(char * buf,int cap,bool focus); // answer.cc
// (DeltaCE) a calculation that failed, by its message (syntax error, Out of memory, The sizes do not match): enter
// brings its line back
bool console_error_text(const char * s){
  return !strcmp(s,"syntax error") || !strcmp(s,"could not be solved") || !strncmp(s,"\"//",3)
    || (s[0]>='A' && s[0]<='Z' && ((s[1]>='a' && s[1]<='z') || s[1]=='\'') && strcmp(s,"Graph") && !strpbrk(s,"*/^=["));
}
static const char * console_input_of(int l){ // what was typed for the answer at line l
  while (l>=0 && Line[l].type!=LINE_TYPE_INPUT) --l;
  return l>=0 && Line[l].str?(const char *)Line[l].str:"";
}
static void console_put_line(const char * s){ // s on the empty edit line, the caret at its end
  Console_Input((const Char *)s);
  const int q=focus_fn_end((const char *)Edit_Line);
  if (q>=0) console_set_caret(q);
  Console_Disp(1);
}
static char * line_cleared; // the line clear erased: up right after it brings it back
static __attribute__((noinline)) void console_keep_cleared(){
  const int n=strlen((const char *)Edit_Line);
  if (n<3) return;
  oom_soft=1; line_cleared=(char *)malloc(n+1); oom_soft=0;
  if (!line_cleared) return;
  strcpy(line_cleared,(const char *)Edit_Line);
  focus_status_keep("up: undo");
}
static __attribute__((noinline)) bool graph_again(const char * in){ // a graph of the history, open again
  if (strncmp(in,"plot",4) || strstr(in,"ans()")) return false;
  const int cap=2*strlen(in)+256;
  oom_soft=1; char * buf=(char *)malloc(cap); oom_soft=0;
  if (!buf) return false;
  strcpy(buf,in);
  answer_prepass(buf,cap,true);
  focus_graph_input(buf);
  free(buf);
  return true;
}
int Console_GetKey(){
  unsigned int key, move_line, move_col;
  Char tmp_str[3];
  Char *tmp;
  int oldkeyflag=-1;
  for (;;){
    int keyflag = (Char)Setup_GetEntry(0x14);
    bool alph=keyflag==4||keyflag==0x84||keyflag==8||keyflag==0x88;
    if (oldkeyflag!=keyflag){
      console_disp_status(keyflag);
      if (focus_msg_next)
        focus_status_msg(focus_msg_next);
    }
    oldkeyflag=keyflag;
    getkey_console=1; // (idle here: focus_warm lays out the menus ahead)
    ck_getkey((int *)&key);
    getkey_console=0;
    if (key==KEY_CTRL_QUIT
        )
      return -2;
    if (key==KEY_CTRL_SHIFT || key==KEY_CTRL_ALPHA)
      continue;
    focus_status_keep(0); // (a message stays until the next key)
    if (line_cleared){
      char * const s=line_cleared;
      line_cleared=0;
      const bool back=key==KEY_CTRL_UP && Current_Line==Last_Line && Edit_Line && !Edit_Line[0];
      if (back) console_put_line(s);
      free(s);
      if (back) continue;
    }
    // (DeltaCE) the action row under an answer has the keys once the right arrow selected an
    // action: left and right move (left of the first: out), enter does it ("more": the list of
    // all); any other key leaves the row, then does what it does (clear: only that)
    if (focus_act()>=0){
      const int sel=focus_act();
      const char * lab[3];
      signed char idx[3];
      const int n=Current_Line==Last_Line && Edit_Line && !Edit_Line[0]?console_answer_row(lab,idx):0;
      if (n && key==KEY_CTRL_RIGHT){ if (sel<n) focus_act_select(sel+1); continue; }
      if (n && key==KEY_CTRL_LEFT){ focus_act_select(sel-1); continue; }
      focus_act_select(-1);
      if (n && key==KEY_CTRL_EXE){
        const int r=console_answer_actions(sel<n?idx[sel]:-1);
        if (r!=-1) return r;
        continue;
      }
      if (key==KEY_CTRL_EXIT || key==KEY_CTRL_AC) continue;
    }
    // Focus: F1-F3, F5 and the math key open popovers (focus_menu.cc); F4 cycles the forms of a
    // result (selected, or shown large), else opens the symbols
    if (key==KEY_CTRL_F4 && Current_Line==Last_Line && focus_result_line()>=0){
      console_cycle_form(focus_result_line());
      Console_Disp(1);
      continue;
    }
    if ((key==KEY_CTRL_F1 || key==KEY_CTRL_F2 || key==KEY_CTRL_F3 || key==KEY_CTRL_F5 || key==KEY_CTRL_SYMB
                     || (key==KEY_CTRL_F4 && focus_result_line()<0))){
      const char * text=0; int back=0;
      focus_form_line=Current_Line==Last_Line && Edit_Line?(const char *)Edit_Line:0;
      int a=focus_popover(key,&text,&back);
      focus_form_line=0;
      if (a==FA_RUN){ // an application's form: its call on the edit line, run
        to_edit_line();
        Console_Clear_EditLine();
        Console_Input((const Char *)text);
        console_prepare_input();
        return Console_NewLine(LINE_TYPE_INPUT,1);
      }
      if (a==FA_INSERT){
        to_edit_line(); // a template goes there
        if (console_apply_action(text,false)) // factor(x^2-1), factor(Ans)
          return CONSOLE_SUCCEEDED;
        quick_item q={0,text,(signed char)back};
        return console_insert_template(q);
      }
      if (a==FA_CATALOG){ // "All commands": the command search (Console_GetLine redraws)
        console_search("",0);
        return CONSOLE_SUCCEEDED;
      }
      if (a==FA_PLOT)
        return Console_FMenu(KEY_CTRL_F3);
      if (a==FA_MATRIX) return Console_FMenu(KEY_CTRL_F10);
      if (a==FA_QUIT) // ("more"'s Quit: as 2nd mode)
        return -2;
      if (a==FA_STATS || a==FA_PROB){ // (DeltaCE) statistics, probability (focus_stats.cc)
#ifdef WITH_STATS // (the statistics pack)
        if (a==FA_STATS) focus_stats(); else focus_prob();
#endif
        Console_Disp(1);
        continue;
      }
      if (a==FA_GRAPH){ // graph the line, else the selected or shown answer: plot(...) not typed
        string g;
        if (Current_Line==Last_Line && Edit_Line && Edit_Line[0])
          g=(const char *)Edit_Line;
        else {
          int l=Current_Line<Last_Line?Current_Line:focus_result_line();
          if (l<0 && Current_Line==Last_Line) l=Last_Line-1; // (the last answer, its page closed)
          if (l>0 && Line[l].str && !strcmp((const char *)Line[l].str,"Graph")) // (a graph's: its input again)
            while (--l>0 && Line[l].type!=LINE_TYPE_INPUT);
          if (l>=0 && Line[l].str)
            g=(const char *)Line[l].str;
          if (g.size()>5 && g.compare(0,5,"list[")==0) // solve's answers: plot the values
            g=g.substr(4,g.size()-4); // (uSTL: substr(pos) without a length is broken for pos>0)
        }
        if (g.compare(0,2,"y=")==0) // y=x^2: its right side
          g=g.substr(2,g.size()-2);
        // nothing, or not something to draw: a definition, a test (DeltaCE: equations in x and y are,
        // x^2+y^2=25 a circle; x=2 a vertical line; y<2x and more after a comma, the region)
        if (g.empty() || g.find(":=")!=string::npos || (g.find("cases(")==string::npos && (g.find("==")!=string::npos || g.find("=>")!=string::npos || g.find("!=")!=string::npos))){
          focus_status_msg(g.empty()?"Type a function of x first":"Not a function of x");
          continue;
        }
        to_edit_line();
        Console_Clear_EditLine();
        int dep=0; // x^2, 2x+1: both, plot([x^2, 2x+1])
        bool list=false;
        for (unsigned k=0;k<g.size();++k){
          const char c=g[k];
          if (c=='(' || c=='[' || c=='{') ++dep;
          else if (c==')' || c==']' || c=='}') --dep;
          else if (c==',' && !dep) list=true;
        }
        string p=list?"plot([":"plot(";
        p+=g; p+=list?"])":")";
        if (g.compare(0,4,"plot")==0) p=g;
        Console_Input((const Char *)p.c_str());
        console_prepare_input();
        return Console_NewLine(LINE_TYPE_INPUT,1);
      }
      if (a==FA_CLEAR){
        chk_clearscreen();
        continue;
      }
      if (a!=FA_FILE){
        Console_Disp(1);
        continue;
      }
      key=KEY_CTRL_F5; // File: KhiCAS's menu, below
    }
    // the CATALOG key (2nd 0): the command search. Handled here rather than in keytostring,
    // which the script editor and inputline share (their screens are not Focus ones)
    if (key==KEY_CTRL_CATALOG){
      console_search("",0);
      return CONSOLE_SUCCEEDED;
    }
    if (key==KEY_CTRL_SOLVE){ // (a TI-83 Premium CE's resol key: the solve commands, in the search)
      console_search("solve",0);
      return CONSOLE_SUCCEEDED;
    }
    //if (1){ char buf1[32],buf2[32]; sprint_double(buf1,key),sprint_double(buf2,KEY_CTRL_F7); confirm(buf1,buf2); }
    if (key==KEY_CHAR_MAT) key=KEY_CTRL_F10;
#ifdef WITH_STATS
    if (key==KEY_CTRL_STATS){ focus_stats(); Console_Disp(1); continue; }
#endif
    if (key==KEY_CHAR_LIST)
      return Console_FMenu(KEY_CTRL_F12);
    if (key>=KEY_LIST1 && key<=KEY_LIST9){
      tmp_str[0] = 'Y';
      tmp_str[1] = key-KEY_LIST1+'1';
      tmp_str[2] = '\0';
      Console_Input(tmp_str);
      Console_Disp(0);
      continue;
    }
    // 2D input: keys that respect the drawn structure (mathedit.cc). / makes a fraction of the
    // term left of the caret, the caret in its denominator; ( [ { wrap the rest of the slot; )
    // steps out of a group or wraps what is left of it, ] } step over theirs; , = < > leave a
    // denominator or an exponent first; x² and x⁻¹ insert ^(2) and ^(-1) (an exponent that can
    // be extended).
    if (key=='\t') // the TI-84 CE's x^-1 key (the French model's exact/decimal key: a tab)
      key=KEY_CHAR_RECIP;
    if (key==KEY_CHAR_NDFRAC || (key>=' ' && key<=126) || keytostring(key,0,false)) // (typing, an entry of the history selected)
      to_edit_line();
    // TI: an operator first on an empty line works on the last answer (*2: Ans*2; the (-) key is
    // a minus sign)
    if (Current_Line==Last_Line && Edit_Line && !Edit_Line[0] && focus_result_line()>=0 &&
        (key==KEY_CHAR_PLUS || key==KEY_CHAR_MINUS || key==KEY_CHAR_MULT || key==KEY_CHAR_DIV || key==KEY_CHAR_POW ||
         key==KEY_CHAR_SQUARE || key==KEY_CHAR_RECIP || key==KEY_CHAR_STORE))
      Console_Input((const Char *)"ans()");
    if (console_input2d()){
      int mk=0;
      if (key==KEY_CHAR_DIV || key==KEY_CHAR_LPAR || key==KEY_CHAR_RPAR || key==KEY_CHAR_COMMA ||
          key==KEY_CHAR_EQUAL || key=='<' || key=='>' || key==KEY_CHAR_PLUS || key==KEY_CHAR_MINUS ||
          key==KEY_CHAR_LBRCKT || key==KEY_CHAR_RBRCKT || key==KEY_CHAR_LBRACE || key==KEY_CHAR_RBRACE)
        mk=key;
      else if (key==KEY_CHAR_SQUARE)
        mk=ME_SQUARE;
      else if (key==KEY_CHAR_RECIP)
        mk=ME_RECIP;
      if (mk){
        char * s=(char *)Edit_Line;
        int p=Current_Col;
        const int done=((mk==',' || mk==')' || mk==']' || mk=='}') && focus_fn_key(s,EDIT_LINE_MAX,&p,mk)) || me_key(s,EDIT_LINE_MAX,&p,mk); // EDIT_LINE_MAX: Console_Input's limit
        console_set_caret(p); // on 0 the caret may have left a denominator or an exponent
        if (done){
          Line[Current_Line].disp_len=Console_GetDispLen(Edit_Line);
          console_changed=1;
          Console_Disp(0);
          continue;
        } // not handled (in a string literal; , = < > elsewhere): inserted as before
      }
    }
    if (
        // key >= '.' && key <= '9'
        key>=' ' && key<=126
        ){
      tmp_str[0] = key;
      tmp_str[1] = '\0';
      Console_Input(tmp_str);
      Console_Disp(0);
      continue;
    }
    //if (key==KEY_CTRL_F5){      handle_f5();      Console_Disp();      continue;    }
    if (key==KEY_CTRL_PASTE)
      return Console_Input((const Char*) paste_clipboard());
    if (key==KEY_CTRL_VARS){
      if (const char * key_string = select_var())
        return Console_Input((const Char *)key_string);
    }
    if (Current_Line<Last_Line && (key==KEY_CTRL_UP || key==KEY_CTRL_DOWN || key==KEY_CTRL_LEFT || key==KEY_CTRL_RIGHT)){
      // history by calculations (focus.cc): up/down one entry, left/right its input or result
      if (key==KEY_CTRL_RIGHT && Line[Current_Line].type==LINE_TYPE_OUTPUT){ // right again on an answer: its steps
        const char * sa=0, * st=focus_steps_at(Current_Line,&sa);
        if (st){ focus_steps(st,sa); Console_Disp(1); }
        else focus_status_keep("No steps for this one");
        continue;
      }
      const int t=focus_hist_line(key==KEY_CTRL_UP?0:key==KEY_CTRL_DOWN?1:key==KEY_CTRL_LEFT?2:3);
      for (int g=0;Current_Line>t && g<4000;++g)
        Console_MoveCursor(CURSOR_UP);
      for (int g=0;Current_Line<t && g<4000;++g)
        Console_MoveCursor(CURSOR_DOWN);
      Console_Disp(1);
      continue;
    }
    if (key == KEY_CTRL_F4 && Current_Line<Last_Line && Line[Current_Line].type==LINE_TYPE_OUTPUT){
      console_cycle_form(Current_Line); // a result selected in the history: its next form (KhiCAS: chartab)
      Console_Disp(1);
      continue;
    }
    if (key==KEY_EQW_TEMPLATE) // the old equation editor: Focus edits in 2D inline
      continue;
    if (key==KEY_CHAR_NDFRAC){ // a TI-83 Premium CE's frac key: a fraction, the caret in its numerator
      if (Current_Line==Last_Line && Edit_Line && !Line[Last_Line].readonly){
        Console_Input((const Char *)"()/()");
        for (int k=0;k<4;++k)
          Console_MoveCursor(CURSOR_LEFT);
        Console_Disp(0);
      }
      continue;
    }
    if (key==KEY_CTRL_F5){
      Menu smallmenu;
      smallmenu.numitems=16;
      MenuItem smallmenuitems[smallmenu.numitems];

      smallmenu.items=smallmenuitems;
      smallmenu.height=12;
      smallmenu.scrollbar=1;
      smallmenu.scrollout=1;
      smallmenu.title = (char*)"File";
      smallmenuitems[0].text = (char *) "Save session ";
      smallmenuitems[1].text = (char *) "Save session as";
      smallmenuitems[2].text = (char*) "Load session";
      smallmenuitems[3].text = (char*)"New session";
      smallmenuitems[4].text = (char*)"Run session";
      smallmenuitems[5].text = (char*)"Script editor";
      smallmenuitems[6].text = (char*)"Open script";
      smallmenuitems[7].text = (char*)"Run script (->)";
      smallmenuitems[8].text = (char*)"Clear history";
      smallmenuitems[9].text = (char*)"Clear script";
      smallmenuitems[10].text = (char*)"Expression Y0-Y9 [X,T...]";
      smallmenuitems[11].text = (char*)"Matrices [A]-[I] [matr]";
      smallmenuitems[12].text = (char*)"Config [mode]";
      smallmenuitems[13].text = (char *) "Shortcuts";
      smallmenuitems[14].text = (char*) "About";
      smallmenuitems[smallmenu.numitems-1].text = (char*) "Quit";
      // the entries by their number in the full list (sel); DeltaCE has no script editor (2026-10-17,
      // 17 KB): Script editor, Open script and Clear script are not shown
      const int nall=smallmenu.numitems;
      const char * full[18];
      unsigned char sel_of[18];
      int nshown=0;
      for (int i=0;i<nall;++i){
        full[i]=smallmenuitems[i].text;
        if (i==5 || i==6 || i==9) continue;
        smallmenuitems[nshown]=smallmenuitems[i];
        sel_of[nshown++]=i+1;
      }
      smallmenu.numitems=nshown;
      // smallmenuitems[2].text = (char*)(isRecording ? "Stop Recording" : "Record Script");
      while(1) {
        int sres = doMenu(&smallmenu);
        if(sres == MENU_RETURN_SELECTION) {
          const char * ptr=nullptr;
          int sel=sel_of[smallmenu.selection-1];
          if (sel==1){
            if (strcmp(session_filename,"session")==0)
              sel=2;
            else {
              save(session_filename);
              break;
            }
          }
          if (sel==2){
            char buf[270];
            if (get_filename(buf,".xw")){
              save(buf);
              string fname(remove_path(remove_extension(buf)));
              strcpy(session_filename,fname.c_str());
              if (edptr)
                edptr->filename="\\\\fls0\\"+fname+".py";
            }
            break;
          }
          if (sel==3){
            char filename[MAX_FILENAME_SIZE+1];
            if (fileBrowser(filename, (char*)"*.xw", (char *)"Sessions")){
              if (console_changed==0 || strcmp(session_filename,"session")==0 || confirm("Current session will be lost","F1: cancel, F5: ok")==KEY_CTRL_F5){
                restore_session(filename);
                strcpy(session_filename,remove_path(remove_extension(filename)).c_str());
                // reload_edptr(session_filename,edptr);
              }
            }
            break;
          }
          if (sel==4) {
            char filename[MAX_FILENAME_SIZE+1];
            if (get_filename(filename,".xw","New session")){
              if (console_changed==0 || strcmp(session_filename,"session")==0 || confirm("Current session will be lost","F1: cancel, F5: ok")==KEY_CTRL_F5){
                Console_Init();
                Console_Clear_EditLine();
                std::string s(remove_path(remove_extension(filename)));
                strcpy(session_filename,s.c_str());
                reload_edptr(session_filename,edptr);
              }
            }
            break;
          }
          if (sel==5) {
            run_session();
            break;
          }
          if (sel==8) {
            select_script_and_run();
            break;
          }
          if(sel == 9) {
            chk_restart();
            Console_Init();
            Console_Clear_EditLine();
            break;
          }
          if (sel==12){
            print_msg12("Import matrix [A]-[I]:","Type key A to I");
            lock_alpha();
            int key;
            ck_getkey(&key);
            reset_kbd();
            if (key>='a' && key<='i') {
              string mats=get_timatrix(key-'a');
              if (mats.size()){
                mats += "=>";
                mats += char(key);
                return Console_Input(mats.c_str());
              }
            }
            Console_Disp(1); // (the card)
            continue;
          }
          if (sel == 11){
            print_msg12("Import expression Y0-Y9:","Type key 0 to 9");
            reset_kbd();
            int key;
            ck_getkey(&key);
            if (key>='0' && key<='9') {
              char buf[3]={0x5e,0,0};
              buf[1]=(key=='0')?0x19:(0x10+(key-'1'));
              string val=get_tivar(buf);
              if (val.size()){
                val += "=>y";
                val += char(key);
                return Console_Input(val.c_str());
              }
            }
            Console_Disp(1); // (the card)
            continue;
          }
          if (sel == 13){
            menu_setup();
            continue;
          }
          if (sel == nall){
            return -2;
          }
          if (sel >= 14){ // Shortcuts, About
            focus_text(full[sel-1],sel==14?shortcuts_string:apropos_string);
            Console_Disp(1);
            continue;
          }
        }
        break;
      } // end while(1)
      Console_Disp(1);
      return CONSOLE_SUCCEEDED;
    }
    if ( (key >= KEY_CTRL_F1 && key <= KEY_CTRL_F6) ||
	 (key >= KEY_CTRL_F7 && key <= KEY_CTRL_F20)
	 ){
      return Console_FMenu(key);
    }
    if (key == KEY_SHIFT_ANS){
      select_script_and_run();
      Console_Disp(1);
      continue;
    }
    if (key==KEY_CTRL_PAGEUP){
      for (int i=0;i<8;++i){
        if (Console_MoveCursor(CURSOR_UP)==CONSOLE_MEM_ERR)
          return CONSOLE_MEM_ERR;
      }
      Console_Disp(1);
      continue;
    }
    if (key==KEY_CTRL_PAGEDOWN){
      for (int i=0;i<8;++i){
        if (Console_MoveCursor(CURSOR_DOWN)==CONSOLE_MEM_ERR)
          return CONSOLE_MEM_ERR;
      }
      Console_Disp(1);
      continue;
    }
    if (key==KEY_CTRL_RIGHT && Current_Line==Last_Line && Edit_Line && !Edit_Line[0]){
      if (focus_act_select(0)) continue; // (DeltaCE) on an answer: its action row (above)
      const int r=console_answer_actions(-1); // (no row on screen: the list)
      if (r!=-1) return r;
    }
    if (console_input2d() && (key==KEY_CTRL_LEFT || key==KEY_CTRL_RIGHT || key==KEY_CTRL_UP || key==KEY_CTRL_DOWN)
        ){
      const char * s=(const char *)Edit_Line;
      const int dir=key==KEY_CTRL_LEFT?0:key==KEY_CTRL_RIGHT?1:key==KEY_CTRL_UP?2:3;
      const int p=focus_move(s,Current_Col,dir);
      if (p>=0){ // inside the 2D input; -1: up/down leave it (history, completion)
        console_set_caret(p);
        Console_Disp(0);
        continue;
      }
    }
    if (key==KEY_CTRL_UP && Current_Line==Last_Line){ // into the history: the last calculation (KhiCAS: its last line)
      const int t=focus_hist_line(0);
      for (int g=0;Current_Line>t && g<4000;++g)
        Console_MoveCursor(CURSOR_UP);
      Console_Disp(1);
      continue;
    }
    if ( (key == KEY_CTRL_DOWN || key=='\t' || key==KEY_CTRL_F10
	  || key==KEY_CHAR_FRAC || key==KEY_CTRL_MIXEDFRAC
	  ) && Current_Line==Last_Line && !Line[Current_Line].readonly) { // Focus: down on an empty line opens the search too
      // find cmdname
      console_help_insert(false);
      Console_Disp(1); oldkeyflag=-1;
      continue;
      // keytooltip=Console_tooltip(contextptr);
    }
    if (key == KEY_CTRL_LEFT){
      Console_MoveCursor(CURSOR_LEFT);
      Console_Disp(0);
      continue;
    }
    if (key == KEY_CTRL_RIGHT){
      Console_MoveCursor(CURSOR_RIGHT);
      Console_Disp(0);
      continue;
    }
    if (key == KEY_SHIFT_LEFT || key == KEY_SHIFT_RIGHT){ // a call shown by its name: its input's ends, not the call's
      const int q=Current_Line==Last_Line && Edit_Line ? focus_fn_end((const char *)Edit_Line,key==KEY_SHIFT_LEFT):-1;
      if (q>=0){ console_set_caret(q); Console_Disp(0); continue; }
    }
    if (key == KEY_SHIFT_LEFT)	return Console_MoveCursor(CURSOR_SHIFT_LEFT);
    if (key == KEY_SHIFT_RIGHT)	return Console_MoveCursor(CURSOR_SHIFT_RIGHT);
    if (key == KEY_CTRL_EXIT){
      if (Last_Line==Current_Line){
        if (strlen(Edit_Line)){
          console_keep_cleared();
          Console_Clear_EditLine();
        }
        else if (focus_clear_hero()) // (DeltaCE) an answer shown large: first it goes up into the history
          ;
        else
          chk_clearscreen();
      }
      else {
        move_line = Last_Line - Current_Line;
        for (int i = 0; i <= move_line; i++) Console_MoveCursor(CURSOR_DOWN);
      }
      return CONSOLE_SUCCEEDED;
    }
    if (key == KEY_CTRL_AC){
      if (Line[Current_Line].readonly){
        move_line = Last_Line - Current_Line;
        for (int i = 0; i <= move_line; i++) Console_MoveCursor(CURSOR_DOWN);
        return CONSOLE_SUCCEEDED;
      }
      if (Edit_Line[0]=='\0'){
        //return Console_Input((const Char *)"restart");
        if (focus_clear_hero()) // first the large result goes up into the history
          continue;
        chk_clearscreen();
        continue;
      }
      console_keep_cleared();
      Edit_Line[0] = '\0';
      Line[Current_Line].start_col = 0;
      Line[Current_Line].type = LINE_TYPE_INPUT;
      Line[Current_Line].disp_len = 0;
      Cursor.x = 0;
      return CONSOLE_SUCCEEDED;
    }
    if (key == KEY_CTRL_SETUP) {
      menu_setup();
      Console_Disp(1);
      continue;
    }

    if (key == KEY_CTRL_EXE){
      if (Current_Line == Last_Line){
        if (Edit_Line && !strncmp((const char *)Edit_Line,"analyze(",8) && console_analyze((const char *)Edit_Line)){
          Console_Disp(1); // (DeltaCE: the analysis screen; the line stays, to edit or open again)
          continue;
        }
        const int rl=Edit_Line && !Edit_Line[0]?focus_result_line():-1;
        if (rl>=0 && console_error_text((const char *)Line[rl].str)){ // enter after an error: its line, to mend
          console_put_line(console_input_of(rl));
          continue;
        }
        if (rl>=0 && !strcmp((const char *)Line[rl].str,"Graph") && graph_again(console_input_of(rl))){ Console_Disp(1); continue; }
        const char * sa=0, * st=Edit_Line && !Edit_Line[0]?focus_steps_input(&sa):0;
        if (st){ // Enter after a derivative or an integral shown large: its steps (focus_steps.cc)
          focus_steps(st,sa);
          Console_Disp(1);
          continue;
        }
        if (Edit_Line && !Edit_Line[0] && focus_result_line()>=0){ // after an answer with no steps: said, as when
          focus_status_msg("No steps for this one");                         // they fail (it did nothing: 6 people wrote
          continue;                                                          // "enter does nothing", 2026-11)
        }
        const int slot=Edit_Line?console_empty_slot((const char *)Edit_Line):-1;
        if (slot>=0 && !console_python_mode()){
          const int sc=slot>COL_DISP_MAX-1?slot-(COL_DISP_MAX-1):0;
          Line[Current_Line].start_col=sc;
          Cursor.x=slot-sc;
          Console_Disp(1);
          console_disp_status(0); // F-key bar
          statuslinemsg("fill in the empty box",COLOR_RED);
          continue;
        }
        console_prepare_input();
        return Console_NewLine(LINE_TYPE_INPUT, 1);
      }
      tmp = Line[Current_Line].str;
      if (Line[Current_Line].type==LINE_TYPE_OUTPUT && tmp){
        const char * const in=console_input_of(Current_Line);
        if (!strcmp((const char *)tmp,"Graph") && graph_again(in)){ Console_Disp(1); continue; }
        if (focus_is_text((const char *)tmp) || !strcmp((const char *)tmp,"Graph")) tmp=(Char *)in; // ("syntax error" is nothing to use again)
      }

      int x=editline_cursor;
      move_line = Last_Line - Current_Line;
      for (int i = 0; i <= move_line; i++) Console_MoveCursor(CURSOR_DOWN);
      Cursor.x=x;
      if (Cursor.x>COL_DISP_MAX)
        Line[Last_Line].start_col=Cursor.x-COL_DISP_MAX;
      const bool empty=!*(const char *)Edit_Line;
      const int ret=Console_Input(tmp);
      const int q=empty?focus_fn_end((const char *)Edit_Line):-1; // (its argument is shown, the caret at its end)
      if (q>=0) console_set_caret(q);
      return ret;
    }

    if (key == KEY_CTRL_DEL && console_input2d()){
      char * s=(char *)Edit_Line;
      int p=Current_Col;
      if (p>=5 && !strncmp(s+p-5,"ans()",5)){ // Ans goes as a whole
        memmove(s+p-5,s+p,strlen(s+p)+1);
        Line[Current_Line].disp_len=Console_GetDispLen(Edit_Line);
        console_changed=1;
        console_set_caret(p-5);
        Console_Disp(0);
        continue;
      }
      const char cl=p>0?s[p-1]:0,op=cl==')'?'(':cl==']'?'[':0;
      int depth=0;
      for (int i=0;op && i<p-1;++i)
        depth+=s[i]==op?1:s[i]==cl?-1:0;
      if (depth>0){ // sin(x)| -> sin(x|), [1,2]| -> [1,2|] (DeltaCE): into the group, as into an exponent
        console_set_caret(p-1);           // (deleting the ) left sin(x unclosed, the ] a list); a stray ) goes
        Console_Disp(0);
        continue;
      }
      if (p>0 && s[p-1]==','){ // after a comma of an empty 2D template (the log base's box, logb(,|)): it goes
        int from,to;           // as a whole, as from its first box (me_backspace moved the caret into the other)
        const int q=mi_backspace(s,strlen(s),p,from,to,edit_metrics());
        if (to-from>1 && from<p-1){
          memmove(s+from,s+to,strlen(s)-to+1);
          Line[Current_Line].disp_len=Console_GetDispLen(Edit_Line);
          console_changed=1;
          console_set_caret(q);
          Console_Disp(0);
          continue;
        }
      }
      if (focus_fn_del(s,&p) || me_backspace(s,&p)){ // at the start of a slot: unwraps a call, a fraction, an exponent
        if (!strcmp(s,",")) // (the group of a lone comma: it goes too, DEL could not reach it)
          *s=p=0;
        Line[Current_Line].disp_len=Console_GetDispLen(Edit_Line);
        console_changed=1;
        console_set_caret(p);
        Console_Disp(0);
        continue;
      }
      const int len=strlen(s);
      int from,to;
      const bool name=p>=2 && ((s[p-2]>='a' && s[p-2]<='z') || (s[p-2]>='A' && s[p-2]<='Z') || (s[p-2]>='0' && s[p-2]<='9'));
      if (p>=2 && p<len && (s[p-2]=='/' || s[p-2]=='^') && s[p-1]=='(' && s[p]==')'){
        from=p-2; // x/(|) or x^(|): the fraction or power goes, x stays (as Symbolab)
        to=p+1;
        p=from;
      }
      else if (p>=1 && s[p-1]=='/'){ // a fraction bar typed with the / key: deleted like a char
        from=p-1;
        to=p;
        p=from;
      }
      else if (p>=1 && p<len && s[p-1]=='(' && s[p]==')' && !name){
        from=p-1; // an empty () group
        to=p+1;
        p=from;
      }
      else
        p=mi_backspace(s,len,p,from,to,edit_metrics());
      if (to>from){ // structure-aware: a glyph, or an empty template as a whole
        memmove(s+from,s+to,len-to+1);
        if (!strcmp(s,",")) // (as above)
          *s=p=0;
        Line[Current_Line].disp_len=Console_GetDispLen(Edit_Line);
        console_changed=1;
      }
      console_set_caret(p);
      Console_Disp(0);
      continue;
    }
    if (key == KEY_CTRL_DEL){
      int ret=Console_Backspace();
      //if (ret!=CONSOLE_SUCCEEDED) return ret;
      continue;
    }
    if (key==KEY_CHAR_CR){
      // TI's ENTRY (2nd enter): the last input on the edit line, the one before at the next
      // press (KhiCAS ran the whole session again)
      static int entry=-1; // the input line copied last
      int l=Last_Line-1;
      if (entry>=0 && entry<Last_Line && Line[entry].type==LINE_TYPE_INPUT && Edit_Line && !strcmp((const char *)Line[entry].str,(const char *)Edit_Line))
        l=entry-1;
      while (l>=0 && Line[l].type!=LINE_TYPE_INPUT)
        --l;
      if (l>=0 && Line[l].str){
        entry=l;
        to_edit_line();
        Console_Clear_EditLine();
        Console_Input(Line[l].str);
        const int q=focus_fn_end((const char *)Edit_Line); // (as for enter on it)
        if (q>=0) console_set_caret(q);
        Console_Disp(1);
      }
      continue;
    }
    if (key == KEY_CTRL_CLIP){
      copy_clipboard((const char *)Line[Current_Line].str);
    }
    if (const char * ptr=keytostring(key,keyflag,false)){
      if (ptr){
        if (ti_value_key(key) && (console_python_mode() ? console_prev_is_value() : key!=KEY_CTRL_XTT && console_prev_is_value(true)))
          Console_Input((const Char *)"*"); // Python: 2[pi] -> 2*pi; CAS: after a name only (pi sin -> pi*sin,
                                            // not the name pisin; a sin: a*sin, not asin), but not x: names
                                            // typed letter by letter take it (exp, max); the pre-pass in do_run
                                            // does the rest and the input keeps reading 2pi
#ifdef FLOWCE_SERIES
        if (key==KEY_CHAR_PMINUS && !Line[Current_Line].readonly){ // (-) right after one letter: a subscript's _ (a_n, s_n, a_(n+1): a sequence, answer.cc); after x: a minus
          const int pos=Console_GetActualPos(Edit_Line,Current_Col);
          if (pos>0 && Edit_Line[pos-1] && strchr("abcsuST",Edit_Line[pos-1]) && (pos<2 || (!isalpha(Edit_Line[pos-2]) && Edit_Line[pos-2]!='_'))) // (2a_n too)
            ptr="_";
        }
#endif
        const int pl=strlen(ptr);
        if (console_input2d() && pl<60 && (!strcmp(ptr,"^") || !strcmp(ptr,"_") || (pl>1 && ptr[pl-1]=='('))){
          char buf[64]; // 2D: ^ -> ^(), sin( -> sin(), a subscript _ -> _() (a_(n+1) typed a, (-), n+1), the caret inside
          strcpy(buf,ptr);
          strcat(buf,ptr[pl-1]=='('?")":"()");
          Console_Input((const Char *)buf);
          Console_MoveCursor(CURSOR_LEFT);
        }
        else
	  Console_Input((const Char *)ptr);
        if (key==KEY_CTRL_CATALOG || key==KEY_CTRL_SOLVE)
          Console_Disp(1);
        else
          Console_Disp(0);
        continue;
      }
    }
    return CONSOLE_NO_EVENT;
  }
}

Char* original_cfg=nullptr;

int Console_FMenu(int key){
  const char * s=console_menu(key,original_cfg,0);
  if (!s){
    //cout << "console " << unsigned(s) << endl;
    return CONSOLE_NO_EVENT;
  }
  to_edit_line(); // (the 2D forms below are the edit line's)
  const int l=strlen(s);
  if (console_input2d() && !strcmp(s,"matrix(")){ // its size, then a grid of empty cells, the caret in the first
    s=focus_matrix_new();
    if (!s) return CONSOLE_NO_EVENT;
    const int r=Console_Input((const Char *)s);
    for (int k=strlen(s)-2;k>0;--k)
      Console_MoveCursor(CURSOR_LEFT);
    return r;
  }
  if (console_input2d() && l>1 && l<60 && s[l-1]=='(') // 2D: irem( goes in as irem(|,□)
    return console_input_call(s);
  if (console_input2d() && !strcmp(s,"()/()")){ // the misc menu's fraction (ALPHA Y= then ENTER,
    const int r=Console_Input((const Char *)s);  // as n/d on a TI): the caret in the numerator
    for (int k=0;k<4;++k)
      Console_MoveCursor(CURSOR_LEFT);
    return r;
  }
  return Console_Input((const Char *)s);
}

const char * console_menu(int key,int active_app){
  return console_menu(key,original_cfg,active_app);
}

const char * console_menu(int key,Char* cfg_,int active_app){
  Char * cfg=cfg_;
  if (key>=KEY_CTRL_F7 && key<=KEY_CTRL_F20){ key += 6+KEY_CTRL_F1-KEY_CTRL_F7; }
  // if (1){ char buf1[32],buf2[32]; sprint_double(buf1,key),sprint_double(buf2,KEY_CTRL_F1); confirm(buf1,buf2); }
  int i, matched = 0;
  constexpr const int maxentry_size=64;
  static char console_buf[maxentry_size];
  char temp[maxentry_size],menu1[maxentry_size],menu2[maxentry_size],menu3[maxentry_size],menu4[maxentry_size],menu5[maxentry_size],menu6[maxentry_size],menu7[maxentry_size],menu8[maxentry_size],menu9[maxentry_size];
  char * tabmenu[]={menu1,menu2,menu3,menu4,menu5,menu6,menu7,menu8,menu9};
  struct FMenu entry = {nullptr,tabmenu,0};
  // char* cfg = (char *)memory_load((char *)"\\\\fls0\\FMENU.cfg");

  while (*cfg) {
    //Get each line
    for(i=0; i<maxentry_size-1 && *cfg && *cfg!='\r' && *cfg!='\n'; i++, cfg++) {
      temp[i] = *cfg;
    }
    temp[i]=0;
    //If starting by 'F' followed by the right number, start filling the structure.
    if (temp[0] == 'F' && temp[1]==(key-KEY_CTRL_F1)+'1'){
      matched = 1;
      continue;
    }
    if (temp[0] == 'F' && temp[1]!=(key-KEY_CTRL_F1)+'0'){
      if (matched) break; // (its entries read: the rest of the text is other keys' menus)
      matched = 0;
      continue;
    }
    //Fill the structure
    if (matched && temp[0] && entry.count<9) {
      strcpy(tabmenu[int(entry.count)], temp);
      entry.count++;
    }
    if (*cfg) // not past the end of the last line (it read the next string: [A]..[H] then %.4g)
      cfg++;
  }
  if(entry.count > 0) {
    const char * ret=nullptr;
    ret = Console_Draw_FMenu(key, &entry,cfg_,active_app); // cfg_ = start of the config (cfg is at its end here)
    // cout << "console0 " << (uintptr_t) ret << endl;
    if (!ret) return ret;
    strcpy(console_buf,ret);
    return console_buf;
  }
  return nullptr;
}

//Draws and runs the asked for menu.
const char * Console_Draw_FMenu(int key, struct FMenu* menu,Char * cfg,int active_app)
{
  int i, nb_entries = 0, selector = 0, ret, longest = 0;
  unsigned int input_key;
  char quick[] = "*: ";
  constexpr const int quick_len = 2;
  DISPBOX box,box3;
  int position_number = (key - KEY_CTRL_F1) % 5;

  if (position_number<0 || position_number>5)
    position_number=4;

  char ** entries = menu->str;
  nb_entries = menu->count;
  if (((active_app==0 && focus_screen()) || (active_app==2 && focus_view))){ // the console or the program editor: a Focus card of the entries
    const int r=focus_fmenu(key-KEY_CTRL_F1,(const char * const *)entries,nb_entries);
    if (r>=0)
      return entries[r];
    if (r<=-2){ // another menu's F-key
      const int j=-2-r;
      return console_menu(j<6?KEY_CTRL_F1+j:KEY_CTRL_F7+(j-6),cfg,active_app);
    }
    return nullptr;
  }
  //dbg_printf("fmenu key=%i position_number=%i menu=%s\n",key,position_number,menu->str);

  for(i=0; i<nb_entries; i++)
    if(strlen(entries[i]) > longest) longest = strlen(entries[i]);

  // screen resolution Graph90 384x(216-24), Graph35 128x64
  // factor 3x3
  int position_x = 21 * position_number;
  if(position_x + longest*4 + quick_len*4 > 115) position_x = 115 - longest*4 - quick_len*4;
  if (position_x<=2)
    position_x=2;

  box.left = position_x;
  box.right = position_x + longest*3 + quick_len*3  + 6;
  box.bottom = 69;
  box.top = 69-nb_entries*7;
  box3.left=3*box.left;
  box3.right=3*position_x + longest*8 + quick_len*9  + 12;//3*box.right;
  box3.bottom=3*box.bottom+STATUS_AREA_PX;
  box3.top=3*box.top+STATUS_AREA_PX;

  drawRectangle(box3.left,box3.top,box3.right-box3.left,box3.bottom-box3.top,COLOR_WHITE);
  draw_line(box3.left, box3.top, box3.right, box3.top,COLOR_BLACK);
  draw_line(box3.left, box3.bottom, box3.left, box3.top,COLOR_BLACK);
  draw_line(box3.right, box3.bottom, box3.right, box3.top,COLOR_BLACK);
  for (;;){
    for(i=0; i<nb_entries; i++) {
      quick[0] = '0'+(i+1);
      PrintMini(3+position_x, box.bottom-7*(i+1)+2, quick, 0);
      PrintMini(3+position_x+quick_len*4, box.bottom-7*(i+1)+2, entries[i], 0);
    }
    PrintMini(3+position_x+quick_len*4,box.bottom-7*(selector+1)+2, entries[selector], 4);
    ck_getkey((int *)&input_key);
    if (input_key == KEY_CTRL_EXIT || input_key==KEY_CTRL_AC) return nullptr;
    if (input_key == KEY_CTRL_UP && selector < nb_entries-1) selector++;
    if (input_key == KEY_CTRL_DOWN && selector > 0) selector--;

    if (input_key == KEY_CTRL_EXE) return entries[selector];

    if (input_key >= KEY_CHAR_1 && input_key < KEY_CHAR_1 + nb_entries) return entries[input_key-KEY_CHAR_1];

    input_key=translate_fkey(input_key);

    if ( active_app==0 &&
	 ((input_key >= KEY_CTRL_F1 && input_key <= KEY_CTRL_F6) ||
	  (input_key >= KEY_CTRL_F7 && input_key <= KEY_CTRL_F12) )
	 ){
      Console_Disp(1);
      key=input_key;
      return console_menu(key,cfg,active_app);
    }
  } // end while input_key!=EXE/EXIT

  return nullptr; // never reached
}

int Console_Init()
{
  console_changed=1;
  int i;
  if (!Line){
    Line=new line[LINE_MAX];
    for (i = 0; i < LINE_MAX; i++){
      Line[i].str=nullptr;
    }
  }

  if (Edit_Line && Line[Last_Line].str!=Edit_Line) // (an entry selected: the edit line's text is a copy there)
    free(Edit_Line);
  Start_Line = 0;
  Last_Line = 0;

  for (i = 0; i < LINE_MAX; i++)
    {
      if(Line[i].str){
	free(Line[i].str);
	Line[i].str=nullptr;
      }
      Line[i].readonly = 0;
      Line[i].type = LINE_TYPE_INPUT;
      Line[i].start_col = 0;
      Line[i].disp_len = 0;
    }

  if ((Edit_Line = (Char *)malloc(EDIT_LINE_MAX + 1)) == nullptr) return CONSOLE_MEM_ERR;
  Edit_Line[0]=0;
  Line[0].str = Edit_Line;

  Cursor.x = 0;
  Cursor.y = 0;

  Case = LOWER_CASE;

  /*for(i = 0; i < 6; i++) {
    FMenu_entries[i].name = NULL;
    FMenu_entries[i].count = 0;
    }*/

  Console_FMenu_Init();

  return CONSOLE_SUCCEEDED;
}

  constexpr const char conf_standard[] = "F1 algebra\nsimplify(\nfactor(\npartfrac(\ntcollect(\ntexpand(\nsum(\noo\nproduct(\nF2 calculus\n'\ndiff(\nintegrate(\nlimit(\nseries(\nsolve(\ndesolve(\n=\nF3  plot  \nplot(\nplotparam(\nplotpolar(\nplotfield(\nplotode(\nF5 menu\nreserved\nF6  integers \n mod \nirem(\nifactor(\ngcd(\nisprime(\nnextprime(\npowmod(\niegcd(\nF7  numbers\nexact(\napprox(\nfloor(\nceil(\nround(\nsign(\nmax(\nmin(\nF8 complexes\nabs(\narg(\nre(\nim(\nconj(\ncsolve(\ncfactor(\ncpartfrac(\nF9   polynomials\nproot(\npcoeff(\nquo(\nrem(\ngcd(\negcd(\nresultant(\nF:   matrices\nmatrix(\ndet(\nmatpow(\nranm(\nrref(\ntran(\negvl(\negv(\ninv(\nF;  misc\n()/()\n!\nrand()\nrandint(\nbinomial(\n and \n or \nF?   colors\nred\ngreen\nblue\nmagenta\ncyan\nyellow\nwhite\nfilled\nF<   lists\nmakelist(\nrange(\nseq(\nlen(\nappend(\nranv(\nsort(\napply(\n\nF=   program\n:\nhex(\nbin(\nf(x):=\nF@ mat\n[A]\n[B]\n[C]\n[D]\n[E]\n[F]\n[G]\n[H]";

// constexpr const char conf_standard[] = "F1 arit\ngcd(\nlcm(\niegcd(\npowmod(\nisprime(\nnextprime(\nifactor(\nfrom arit import *\nF2 math\nfloor(\nceil(\nround(\nmin(\nmax(\nabs(\ndef f(x): return \nfrom math import *\nF3 char\nchar table\n:\n;\n_\n<\n>\n%\nimport \nF4 menu\nreserved\nF5 A<>a\nreserved\nF6 none\nF7 arit\ngcd(\nlcm(\niegcd(\npowmod(\nisprime(\nnextprime(\nifactor(\nfrom arit import *\nF8 math\nfloor(\nceil(\nround(\nmin(\nmax(\nabs(\ndef f(x): return \nfrom math import *\nF9 cmath\n.real\n.imag\nphase(\nfrom cmath import *;i=1j\nrandint(\nrandom()\nchoice(\nfrom random import *\nF: plot\naxis(\nplot(\ntext(\narrow(\nscatter(\nboxplot(\nshow()\nfrom matplotl import *\nF; draw\nclear_screen();\ndraw_pixel(\ndraw_line(\ndraw_rectangle(\ndraw_arc(\ndraw_circle(\ndraw_string(\nfrom graphic import *\nF< logo\nforward(\nbackward(\nleft(\nright(\npencolor(\ncircle(\nreset()\nfrom turtle import *\nF= numpy\narray(\nreshape(\narange(\nlinspace(\nsolve(\neig(\ninv(\nfrom numpy import *;i=1j\nF> linalg\nmatrix(\nadd(\nsub(\nmul(\ninv(\nrref(\ntranspose(\nfrom linalg import *\nF? char\nchar table\n:\n;\n_\n<\n>\n%\nimport \nF@ fill\ndraw_filled_rectangle\ndraw_filled_circle(\ndraw_filled_polygon(\ndraw_filled_arc\nfrom graphic import *\nFA color\nred\nblue\nmagenta\ncyan\ngreen\nyellow\nwhite\nblack\nFB prog\nprint(\ninput(\nhex(\nbin(\ngetkey()\nsleep()\nmonotonic()\nfrom ion import *\nFC list\nlist(\nrange(\nlen(\nappend(\nzip(\nsorted(\nmap(\nreversed(\n";

// Loads the FMenus' data into memory, from a cfg file
void update_fmenu(const Char * cfg){
  int i, number=0;
  Char temp[64] = {'\0'};
  while (*cfg){
    //Get each line
    for (i=0 ; i+1<sizeof(temp)/sizeof(char) && (*cfg && *cfg!='\r' && *cfg!='\n'); i++,cfg++){
      temp[i] = *cfg;
    }
    temp[i]=0;
    //If starting by 'F', adjust the number and eventually set the name of the menu
    if(temp[0] == 'F' && temp[1]>='1' && temp[1]<=('0'+18)) {
      number = temp[1]-'0' - 1;
      if(temp[3]) {
	strncpy(FMenu_entries_name[number], (char*)temp+3,maxfmenusize);
	//FMenu_entries[number].name[4] = '\0';
      }
    }

    memset(temp, '\0', 20);
    cfg++;
  }
  //free(original_cfg);
}

#ifndef FX

static int cur_print_x=0,cur_print_y=0,vfontsize=15,hfontsize=8;

void print(int &X,int&Y,const char * buf,int color,bool revert,bool fake,bool minimini){
  if(minimini)
    X=os_draw_string_small(X,Y,color,revert?COLOR_SELECTED:COLOR_WHITE,buf,fake);
  else
    X=os_draw_string_medium(X,Y+1,color,revert?COLOR_SELECTED:COLOR_WHITE,buf,fake);
}

// The edit box has at least 3 rows (NumWorks-like input field, the expression vertically
// centered): fractions, powers, roots, integrals with bounds fit, so typing them does not
// change its height. A height change redraws the whole history, which is slow enough to lose
// keys typed meanwhile (os_GetCSC keeps no key typed during a redraw).
static const int INPUT2D_MIN_ROWS=3;

static bool console_input2d(){
  return Edit_Line && Current_Line==Last_Line && !Line[Last_Line].readonly && !console_python_mode();
}
// for focus.cc: label of F-key k (0-4) in layer 0 (plain), 1 (2nd) or 2 (alpha), unpadded
const char * console_fkey_label(int layer,int k){
  char * const t[15]={menu_f1,menu_f2,menu_f3,menu_f4,menu_f5,menu_f6,menu_f7,menu_f8,menu_f9,menu_f10,
                      menu_f11,menu_f12,menu_f13,menu_f14,menu_f15}; // not static (see LOG: startup hang)
  if (layer==0 && k==3) return (Current_Line<Last_Line && Line[Current_Line].type==LINE_TYPE_OUTPUT)?"forms":"chartab";
  if (layer==0 && k==4) return "File";
  return t[(layer<0?0:layer>2?2:layer)*5+(k<0?0:k>4?4:k)];
}
// for focus.cc: the edit line is math (not Python); the caret in it (-1: the cursor is in the history)
bool console_edit2d(){
  return Edit_Line && !console_python_mode();
}
int console_caret(){ return Edit_Line && Current_Line==Last_Line && !Line[Last_Line].readonly ? Current_Col : -1; }
// metrics of the edit line as drawn: the caret moves in 2D on the drawn geometry
static const mi_metrics & edit_metrics(){ return focus_metrics(); }

static void console_set_caret(int p){
  if (Edit_Line){ // ans() is one piece (drawn Ans, its () hidden): the caret steps
    const char * s=(const char *)Edit_Line; // over it, in the direction it moves
    for (const char * q=strstr(s,"ans()");q;q=strstr(q+5,"ans()"))
      if (p>q-s && p<q-s+5){ // to its start only from just after it
        p=p<Current_Col && Current_Col==q-s+5?q-s:q-s+5;
        break;
      }
  }
  const int sc=p>COL_DISP_MAX-1?p-(COL_DISP_MAX-1):0;
  Line[Current_Line].start_col=sc;
  Cursor.x=p-sc;
}

// redraw_mode bit0=1 means redraw all
int Console_Disp(int redraw_mode){
  focus_disp(redraw_mode);
  return CONSOLE_SUCCEEDED;
}

#endif

void Console_FMenu_Init()
{
  int i, number=0, key, handle;
  Char* tmp_realloc = nullptr;
  Char temp[20] = {'\0'};
  original_cfg = (Char *)conf_standard;
  const Char* cfg=original_cfg;
  update_fmenu(cfg);
}

void dConsoleRedraw(){
  Console_Disp(1);
}

/*
  ÒÔÏÂº¯ÊýÓÃÓÚÊäÈëÐÐ£¬³É¹¦ºó½«·µ»Ø¸ÃÐÐµÄ×Ö·û´®¡£
*/

// the line just entered has a factorial or a power of 2 digits and up: whole numbers so large that giac
// may work for seconds without looking at the ON key, focus_busy_tick never called
static int big_integers(){
  int l=Current_Line-1;
  while (l>0 && Line[l].type==LINE_TYPE_CONT)
    --l;
  const char * p=(const char *)Line[l].str;
  if (p && !strncmp(p,"plot",4)) return 1; // (the graph's own waiting screen comes over it)
  int digits=0; // isprime(170141183460469231731687303715884105727)
  for (;p && *p;++p){
    if (*p=='!') return 1;
    digits=*p>='0' && *p<='9'?digits+1:0;
    if (digits==10) return 1;
    if (*p!='^') continue;
    const char * q=p+1;
    while (*q=='(') ++q;
    if (q[0]>='0' && q[0]<='9' && q[1]>='0' && q[1]<='9') return 1;
  }
  return 0;
}

const Char *Console_GetLine()
{
  int return_val;
	
  do
    {
      return_val = Console_GetKey();
      if (return_val == CONSOLE_NEW_LINE_SET && !big_integers()) focus_disp_later(); // (main1 shows it with its answer)
      else {
        Console_Disp(1);
        if (return_val == CONSOLE_NEW_LINE_SET) focus_status_msg("ON or clear: stop"); // (focus_busy_tick, which says it, may never run)
      }
      if (return_val == CONSOLE_MEM_ERR) return nullptr;
      if (return_val == -2) return "kill";
    } while (return_val != CONSOLE_NEW_LINE_SET);

  int l=Current_Line-1;
  while (l>0 && Line[l].type==LINE_TYPE_CONT) // rows of the input drawn in 2D
    --l;
  return Line[l].str;
}

/*
  Simple accessor to the Edit_Line buffer.
*/
Char* Console_GetEditLine()
{
  return Edit_Line;
}
