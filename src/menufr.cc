#include <string>
#include <giac/giacPCH.h>
#include <giac/input_lexer.h>
#include "calc.h"

#include <cstring>
#include <ctype.h>

#include "menuGUI.h"
#include "textGUI.h"
#include "console.h"
#include "focus.h"
#if !defined std
#define std ustl
#endif
using namespace std;

#define MB_ElementCount strlen

int doMenu(Menu* menu, MenuItemIcon* icontable) { // returns code telling what user did. selection is on menu->selection. menu->selection starts at 1!
  if ((focus_screen() || focus_view) && menu->numitems>0 && menu->numitems<=40 &&
      (menu->type==MENUTYPE_NORMAL || menu->type==MENUTYPE_NO_NUMBER)){ // over the console or a view: a Focus card
    const char * lab[40], * hint[40];
    int i=0;
    for (;i<menu->numitems && (menu->items[i].type==MENUITEM_NORMAL || menu->items[i].type==MENUITEM_CHECKBOX) && menu->items[i].text;++i){
      lab[i]=menu->items[i].text;
      hint[i]=menu->items[i].type==MENUITEM_CHECKBOX?(menu->items[i].value?"on":"off"):0; // graph: Show axes
    }
    if (i==menu->numitems){
      const int r=focus_list(menu->title,lab,i,menu->selection-1,hint);
      if (r<0)
        return MENU_RETURN_EXIT;
      menu->selection=r+1;
      return MENU_RETURN_SELECTION;
    }
  }
  int itemsStartY=menu->startY; // char Y where to start drawing the menu items. Having a title increases this by one
  int itemsHeight=menu->height;
  const bool showtitle = (menu->title != nullptr);
  int fontwidth=8;
  if (showtitle) {
    itemsStartY++;
    itemsHeight--;
  }
  char keyword[5];
  keyword[0]=0;
  if(menu->selection > menu->scroll+(menu->numitems>itemsHeight ? itemsHeight : menu->numitems))
    menu->scroll = menu->selection -(menu->numitems>itemsHeight ? itemsHeight : menu->numitems);
  if(menu->selection-1 < menu->scroll)
    menu->scroll = menu->selection -1;

  while(1) {
    if (menu->selection <=1)
      menu->selection=1;
    if (menu->selection > menu->scroll+(menu->numitems>itemsHeight ? itemsHeight : menu->numitems))
      menu->scroll = menu->selection -(menu->numitems>itemsHeight ? itemsHeight : menu->numitems);
    if (menu->selection-1 < menu->scroll)
      menu->scroll = menu->selection -1;
    //if(menu->statusText != NULL) DefineStatusMessage(menu->statusText, 1, 0, 0);
    // Clear the area of the screen we are going to draw on
    if (0 == menu->pBaRtR){
      const int x=fontwidth*(menu->startX-2), y=C10*(menu->miniMiniTitle ? itemsStartY:menu->startY)+STATUS_AREA_PX, w=fontwidth*(menu->width+2)+((menu->scrollbar && menu->scrollout)?C6:0), h=C10*menu->height-(menu->miniMiniTitle ? C10:0);
      //dbg_printf("menu clear area x=%i y=%i w=%i h=%i\n",x,y,w,h);
      int ybot=y+h;
      const bool recadre=ybot>LCD_HEIGHT_PX-8;
      drawRectangle(x,giacmax(y,STATUS_AREA_PX),w,recadre?h-(ybot-(LCD_HEIGHT_PX-8)):h, _WHITE);
      draw_line(x,y,x+w,y,_BLACK);
      if (recadre)
        ybot=LCD_HEIGHT_PX-8;
      else
        draw_line(x,ybot,x+w,ybot,_BLACK);
      draw_line(x,y,x,ybot,_BLACK);
      draw_line(x+w,y,x+w,ybot,_BLACK);
    }
    if (menu->numitems>0) {
      for(int curitem=0; curitem < menu->numitems; curitem++) {
        // print the menu item only when appropriate
        if (menu->scroll < curitem+1 && menu->scroll > curitem-itemsHeight) {
          char menuitem[256] = "";
          if (menu->numitems>=100 || menu->type == MENUTYPE_MULTISELECT){
            strcpy(menuitem, "  "); //allow for the folder and selection icons on MULTISELECT menus (e.g. file browser)
            strcpy(menuitem+2,menu->items[curitem].text);
          }
          else {
            int cur=curitem+1;
            if (menu->numitems<10){
              menuitem[0]='0'+cur;
              menuitem[1]=' ';
              menuitem[2]=0;
              strcpy(menuitem+2,menu->items[curitem].text);
            }
            else {
              menuitem[0]=cur>=10?('0'+(cur/10)):' ';
              menuitem[1]='0'+(cur%10);
              menuitem[2]=' ';
              menuitem[3]=0;
              strcpy(menuitem+3,menu->items[curitem].text);
            }
          }
          //strncat(menuitem, menu->items[curitem].text, 68);
          if (menu->items[curitem].type != MENUITEM_SEPARATOR) {
            //make sure we have a string big enough to have background when item is selected:
            // MB_ElementCount is used instead of strlen because multibyte chars count as two with strlen, while graphically they are just one char, making fillerRequired become wrong
            const int fillerRequired = menu->width - MB_ElementCount(menu->items[curitem].text) - (menu->type == MENUTYPE_MULTISELECT ? 2 : 3);
            for(int i = 0; i < fillerRequired; i++)
              strcat(menuitem, " ");
            Printxy(C6*menu->startX+1,C10*(curitem+itemsStartY-menu->scroll)+1,menuitem, (menu->selection == curitem+1 ? TEXT_MODE_INVERT : TEXT_MODE_NORMAL));
          } else {
            /*int textX = (menu->startX-1) * fontwidth;
            int textY = curitem*C10+itemsStartY*C10-menu->scroll*C10-C10+C6;
            clearLine(menu->startX, curitem+itemsStartY-menu->scroll, (menu->selection == curitem+1 ? textColorToFullColor(menu->items[curitem].color) : _WHITE));
            drawLine(textX, textY+C10-4, LCD_WIDTH_PX-2, textY+C10-4, COLOR_GRAY);
            Printmini(&textX, &textY, (unsigned char*)menuitem, 0, 0xFFFFFFFF, 0, 0, (menu->selection == curitem+1 ? _WHITE : textColorToFullColor(menu->items[curitem].color)), (menu->selection == curitem+1 ? textColorToFullColor(menu->items[curitem].color) : _WHITE), 1, 0);*/
          }
          // deal with menu items of type MENUITEM_CHECKBOX
          if(menu->items[curitem].type == MENUITEM_CHECKBOX) {
            Printxy(C6*(menu->startX+menu->width-1)+1,C10*(curitem+itemsStartY-menu->scroll)+1,
              (menu->items[curitem].value == MENUITEM_VALUE_CHECKED ? "x" : "-"),
              (menu->selection == curitem+1 ? TEXT_MODE_INVERT : (menu->pBaRtR == 1? TEXT_MODE_NORMAL : TEXT_MODE_NORMAL)));
          }
          // deal with multiselect menus
          if(menu->type == MENUTYPE_MULTISELECT) {
            if (menu->items[curitem].isselected) {
              if (menu->selection == curitem+1) {
                Printxy(C6*menu->startX+1,C10*(curitem+itemsStartY-menu->scroll)+1,"+", TEXT_MODE_NORMAL);
              } else {
                Printxy(C6*menu->startX+1,C10*(curitem+itemsStartY-menu->scroll)+1,"-", TEXT_MODE_NORMAL);
              }
            }
          }
        }
      }
      if (menu->scrollbar) {
      }
      //if(menu->type==MENUTYPE_MULTISELECT && menu->fkeypage == 0) drawFkeyLabels(0x0037); // SELECT (white)
    } else {
      printCentered(menu->nodatamsg, (itemsStartY*C10)+(itemsHeight*C10)/2-12);
    }
    if (showtitle){
      const int textX = fontwidth*menu->startX, textY=(menu->startY-1)*C10;
      if (menu->miniMiniTitle){
        Printmini( textX+1, textY+1, menu->title, 0 );
      } else
        Printxy(C6*menu->startX+1, C10*menu->startY+1, menu->title, TEXT_MODE_NORMAL);
      if (menu->subtitle != nullptr){
        const int subtitleX = (MB_ElementCount(menu->title)+menu->startX-1)*fontwidth+C10;
        const int subtitleY = C6;
        Printmini(subtitleX + 1, subtitleY + 1, menu->subtitle, 0);
      }
      const int x=fontwidth*(menu->startX+menu->width-6);
      Printxy(x, textY+C10+1, "____", 0);
      Printxy(x, textY+C10+1, keyword, 0);
    }
    /*if(menu->darken) {
      DrawFrame(_BLACK);
      VRAMInvertArea(menu->startX*fontwidth-fontwidth, menu->startY*C10, menu->width*fontwidth-(menu->scrollout || !menu->scrollbar ? 0 : 5), menu->height*C10);
    }*/
    if(menu->type == MENUTYPE_NO_KEY_HANDLING) return MENU_RETURN_INSTANT; // we don't want to handle keys
    int key;
    ck_getkey(&key);
    while (key==KEY_CTRL_SHIFT || key==KEY_CTRL_ALPHA)
      ck_getkey(&key);
    //fix_f(key);
    if (key<256 && isalpha(key)){
      key=tolower(key);
      int pos=strlen(keyword);
      if (pos>=4)
	pos=0;
      keyword[pos]=key;
      keyword[pos+1]=0;
      int cur=0;
      for (;cur<menu->numitems;++cur){
	if (strcmp(menu->items[cur].text,keyword)>=0)
	  break;
      }
      if (cur<menu->numitems){
	menu->selection=cur+1;
	if(menu->selection > menu->scroll+(menu->numitems>itemsHeight ? itemsHeight : menu->numitems))
	  menu->scroll = menu->selection -(menu->numitems>itemsHeight ? itemsHeight : menu->numitems);
	if(menu->selection-1 < menu->scroll)
	  menu->scroll = menu->selection -1;
      }
      continue;
    }
    if (key==KEY_CTRL_SOLVE) key=KEY_CHAR_COS;
    if (key==KEY_EQW_TEMPLATE || key==KEY_CHAR_NDFRAC) key=KEY_CHAR_TAN;
    switch(key) {
    case KEY_CTRL_PAGEDOWN:
      menu->selection+=6;
      if (menu->selection >= menu->numitems)
	menu->selection=menu->numitems;
      if(menu->selection > menu->scroll+(menu->numitems>itemsHeight ? itemsHeight : menu->numitems))
	menu->scroll = menu->selection -(menu->numitems>itemsHeight ? itemsHeight : menu->numitems);
      break;
    case KEY_CTRL_DOWN:
      if(menu->selection == menu->numitems)
	{
          if(menu->returnOnInfiniteScrolling) {
            return MENU_RETURN_SCROLLING;
          } else {
            menu->selection = 1;
            menu->scroll = 0;
          }
        }
      else
        {
	  menu->selection++;
          if(menu->selection > menu->scroll+(menu->numitems>itemsHeight ? itemsHeight : menu->numitems))
            menu->scroll = menu->selection -(menu->numitems>itemsHeight ? itemsHeight : menu->numitems);
        }
      if(menu->pBaRtR==1) return MENU_RETURN_INSTANT;
      break;
    case KEY_CTRL_PAGEUP:
      menu->selection-=6;
      if (menu->selection <=1)
	menu->selection=1;
      if(menu->selection-1 < menu->scroll)
	menu->scroll = menu->selection -1;
      break;
    case KEY_CTRL_UP:
      if(menu->selection == 1)
	{
	  if(menu->returnOnInfiniteScrolling) {
	    return MENU_RETURN_SCROLLING;
	  } else {
	    menu->selection = menu->numitems;
	    menu->scroll = menu->selection-(menu->numitems>itemsHeight ? itemsHeight : menu->numitems);
	  }
	}
      else
	{
	  menu->selection--;
	  if(menu->selection-1 < menu->scroll)
	    menu->scroll = menu->selection -1;
	}
      if(menu->pBaRtR==1) return MENU_RETURN_INSTANT;
      break;
    case KEY_CTRL_F1:
      if(menu->type==MENUTYPE_MULTISELECT && menu->fkeypage == 0 && menu->numitems > 0) {
          /*if(menu->items[menu->selection-1].isselected) {
            menu->items[menu->selection-1].isselected=0;
            menu->numselitems = menu->numselitems-1;
	    } else {
            menu->items[menu->selection-1].isselected=1;
            menu->numselitems = menu->numselitems+1;
	    }
	    return key; //return on F1 too so that parent subroutines have a chance to e.g. redraw fkeys*/
      } else if (menu->type == MENUTYPE_FKEYS) {
	return key;
      }
      break;
    case KEY_CTRL_F2:
    case KEY_CTRL_F3:
    case KEY_CTRL_F4:
    case KEY_CTRL_F5:
    case KEY_CTRL_F6:
    case KEY_CTRL_F7:
    case KEY_CTRL_F8:
    case KEY_CTRL_F9:
    case KEY_CTRL_F10:
    case KEY_CTRL_F11:
    case KEY_CTRL_F12:
    case KEY_CTRL_F13:
    case KEY_CTRL_F14:
    case KEY_CTRL_F15:
      //dbg_printf("doMenu key=%i (F1=%i)\n",key,KEY_CTRL_F1);
      if (menu->type == MENUTYPE_FKEYS || menu->type==MENUTYPE_MULTISELECT) return key; // MULTISELECT also returns on Fkeys
      break;
    case KEY_CTRL_PASTE:
      if (menu->type==MENUTYPE_MULTISELECT) return key; // MULTISELECT also returns on paste
    case KEY_CTRL_OPTN:
      if (menu->type==MENUTYPE_FKEYS || menu->type==MENUTYPE_MULTISELECT) return key;
      break;
    case KEY_CTRL_FORMAT:
      if (menu->type==MENUTYPE_FKEYS) return key; // return on the Format key so that event lists can prompt to change event category
      break;
    case KEY_CTRL_RIGHT:
      if(menu->type != MENUTYPE_MULTISELECT) break;
      // else fallthrough
    case KEY_CTRL_EXE:
      if(menu->numitems>0) return MENU_RETURN_SELECTION;
      break;
    case KEY_CTRL_LEFT:
      if(menu->type != MENUTYPE_MULTISELECT) break;
      // else fallthrough
    case KEY_CTRL_DEL:
      if (strlen(keyword))
	keyword[strlen(keyword)-1]=0;
      else {
	if (strncmp(menu->title,"VARS",4)==0)
	  return key;
      }
      break;
    case KEY_CTRL_AC:
      if (strlen(keyword)){
	keyword[0]=0;
	lock_alpha(); //
	//DisplayStatusArea();
	break;
      }
    case KEY_CTRL_EXIT:
      return MENU_RETURN_EXIT;
      break;
    case KEY_CHAR_1:
    case KEY_CHAR_2:
    case KEY_CHAR_3:
    case KEY_CHAR_4:
    case KEY_CHAR_5:
    case KEY_CHAR_6:
    case KEY_CHAR_7:
    case KEY_CHAR_8:
    case KEY_CHAR_9:
      if(menu->numitems>=(key-0x30)) {
	menu->selection = (key-0x30);
	if (menu->type != MENUTYPE_FKEYS) return MENU_RETURN_SELECTION;
      }
      break;
    case KEY_CHAR_0:
      if(menu->numitems>=10) {
	menu->selection = 10;
	if (menu->type != MENUTYPE_FKEYS)  return MENU_RETURN_SELECTION;
      }
      break;
    case KEY_CTRL_XTT:
      if(menu->numitems>=11) {
	menu->selection = 11;
	if (menu->type != MENUTYPE_FKEYS)  return MENU_RETURN_SELECTION;
      }
      break;
    case KEY_CHAR_LOG: case KEY_CHAR_MAT:
      if(menu->numitems>=12) {
	menu->selection = 12;
	if (menu->type != MENUTYPE_FKEYS)  return MENU_RETURN_SELECTION;
      }
      break;
    case KEY_CHAR_LN: case KEY_CTRL_F16:
      if(menu->numitems>=13) {
	menu->selection = 13;
	if (menu->type != MENUTYPE_FKEYS)  return MENU_RETURN_SELECTION;
      }
      break;
    case KEY_CHAR_SIN:
    case KEY_CHAR_COS:
    case KEY_CHAR_TAN:
      if(menu->numitems>=(key-115)) {
	menu->selection = (key-115);
	if (menu->type != MENUTYPE_FKEYS)  return MENU_RETURN_SELECTION;
      }
      break;
    case KEY_CHAR_FRAC: case KEY_CHAR_POW:
      if(menu->numitems>=17) {
	menu->selection = 17;
	if (menu->type != MENUTYPE_FKEYS)  return MENU_RETURN_SELECTION;
      }
      break;
    case KEY_CTRL_FD:
      if(menu->numitems>=18) {
	menu->selection = 18;
	if (menu->type != MENUTYPE_FKEYS)  return MENU_RETURN_SELECTION;
      }
      break;
    case KEY_CHAR_LPAR:
    case KEY_CHAR_RPAR:
      if(menu->numitems>=(key-21)) {
	menu->selection = (key-21);
	if (menu->type != MENUTYPE_FKEYS)  return MENU_RETURN_SELECTION;
      }
      break;
    case KEY_CHAR_COMMA:
      if(menu->numitems>=21) {
	menu->selection = 21;
	if (menu->type != MENUTYPE_FKEYS)  return MENU_RETURN_SELECTION;
      }
      break;
    case KEY_CHAR_STORE:
      if(menu->numitems>=22) {
	menu->selection = 22;
	if (menu->type != MENUTYPE_FKEYS)  return MENU_RETURN_SELECTION;
      }
      break;
    }
  }
  return MENU_RETURN_EXIT;
}

void reset_alpha(){
  reset_kbd();
  //DisplayStatusArea();
}

#define XCAS_ONLY 0
// CAT_CATEGORY_*: menuGUI.h

void init_locale(){
}

constexpr const char aide_khicas_string[]="Help";
const char shortcuts_string[]="Keys:\nF1 to F5: algebra, calculus, trig, symbols and more. With 2nd or alpha: more menus (lists, matrices, complex numbers...).\nmath: templates (fraction, root, integrals, limit, sum).\nup: your past calculations (left, right: walk; enter: use it again). down: search every command.\nF4 on an answer: its other forms (simplified, factored, expanded, decimal).\nclear: erase the line; on an empty line, the answer.\n2nd quit: quit (your session is kept).\n\nTyping:\n/ makes a fraction of what is before it. ^ opens an exponent; the right arrow leaves it. A ( right after / or ^ is that box, and ) closes what you opened: 1/(x+1) and x^(1/2) type as they read.\n(-) is a minus sign. del right after ) goes inside the brackets.\n\nGraphs:\nmore, then Graph: graphs the line (or the answer). In the graph: F2 window, zoom and curve study (roots, extrema, area), trace with the arrows, 2nd graph: table of values.\n\nClock:\nmode, then Set time.";
const char apropos_string[]="FlowCE " FLOWCE_VERSION " (2026): computer algebra for the TI-84 Plus CE, made for calculus, with step-by-step solutions. By Tommy Bell.\n\nLicense:\nFlowCE is free software under the GNU General Public License, version 3 or later: its source code is open, and it comes with no warranty.\n\nCredits:\nmath engine Giac (c) Bernard Parisse and contributors (Institut Fourier, Universite Grenoble Alpes). Console interface by G. Maia (gbl08ma.com), Mike Smith, Nemhardy, LePhenixNoir. Thanks to Adrien Bertrand, Xavier Andreani and the TI-83/84 development community, especially Jacob Young, commandblockguy and Matt Waltz.\n\nFonts: Atkinson Hyperlegible, STIX Two (SIL Open Font License).\n\nParts of 2.0 (the algebra steps, the graph screen, analyze, statistics, probability) were adapted from DeltaCE, a fork of FlowCE.";

// (DeltaCE) the English descriptions are packed (tools/catpack.py, src/catalog_text.h: 4 KB less):
// D("...") is a description's packed text, found at compile time; catalog_desc() expands it
#include "catalog_text.h"
static constexpr unsigned long cat_fnv(const char * s, unsigned long h) { return *s ? cat_fnv(s + 1, ((h ^ (unsigned char)*s) * 16777619ul) & 0xFFFFFFFFul) : h; }
static constexpr int cat_at(unsigned long h, int i) { return i == CAT_N ? -1 : cat_keys[i] == h ? i : cat_at(h, i + 1); }
template <int I> struct cat_index { static_assert(I >= 0, "a description is not in src/catalog_text.h: run tools/catpack.py"); enum { v = I }; };
#define D(s) (cat_text + cat_offs[cat_index<cat_at(cat_fnv(s, 2166136261ul), 0)>::v])
static void cat_put(unsigned char c, char *& o, char * end) { // (a loop: a call per pair took 0.15 s a letter in the search)
  unsigned char st[16], n = 0; // the second halves to come (the pairs nest 5 deep)
  for (;;) {
    while (const unsigned char k = cat_code[c]) {
      const auto & p = cat_pair[k - 1];
      if (n == sizeof(st)) return;
      st[n++] = p[1];
      c = p[0];
    }
    if (o < end) *o++ = c;
    if (!n) return;
    c = st[--n];
  }
}
// the search in the packed texts, without expanding them (that took 0.18 s of a letter's 0.27): t[s][c] is how many
// letters of the query are matched after the byte c when s were; a pair's is its halves' one after the other
void catalog_find_set(const char * q, int m, unsigned char (* t)[256]) {
  memset(t, 0, m * 256);
  for (int s = 0; s < m; ++s)
    for (int j = 0; j < m; ++j) { // on the letter q[j]: the longest start of q that ends there
      const unsigned char c = q[j];
      int n = s + 1;
      while (n && (q[n - 1] != (char)c || memcmp(q, q + s + 1 - n, n - 1))) --n;
      t[s][c] = (unsigned char)n;
      if (c >= 'a' && c <= 'z') t[s][c - 32] = (unsigned char)n;
    }
  for (int c = 1; c < 256; ++c) // (a pair's halves are lower codes, or plain bytes)
    if (const unsigned char k = cat_code[c]) {
      const auto & p = cat_pair[k - 1];
      for (int s = 0; s < m; ++s) { const unsigned char n = t[s][p[0]]; t[s][c] = n == m ? n : t[n][p[1]]; }
    }
}
bool catalog_find(const char * p, int m, const unsigned char (* t)[256]) {
  const unsigned char * r = t[0];
  while (const unsigned char c = *p++) {
    const unsigned char n = r[c];
    if (n == m) return true;
    r = t[n];
  }
  return false;
}
const char * catalog_desc(const char * p) {
  static char buf[480];
  if (!p) return p;
  char * o = buf;
  while (*p) cat_put((unsigned char)*p++, o, buf + sizeof(buf) - 1);
  *o = 0;
  return buf;
}
const catalogFunc completeCaten[] = { // list of all functions (including some not in any category)
  {" loop for", "for ", D("Loop a set number of times."), "#\nfor ", nullptr, CAT_CATEGORY_PROG},
  {" loop in list", "for in", D("Loop on all elements of a list."), "#\nfor in", nullptr, CAT_CATEGORY_PROG},
  {" loop while", "while ", D("Loop while a condition is true."), "#\nwhile ", nullptr, CAT_CATEGORY_PROG},
  {" test if", "if ", D("Test"), "#\nif ", nullptr, CAT_CATEGORY_PROG},
  {" test else", "else ", D("Test false case"), nullptr, nullptr, CAT_CATEGORY_PROG},
  {" function def", "f(x):=", D("Definition of function."), "#\nf(x):=", nullptr, CAT_CATEGORY_PROG},
  {" range(a,b)", nullptr, D("In range [a,b) (a included, b excluded)"), "# in range(1,10)", nullptr, CAT_CATEGORY_PROG},
  {" return res", "return ", D("Leaves current function and returns res."), nullptr, nullptr, CAT_CATEGORY_PROG},
  {"!", "!", D("Logical not (prefix) or factorial of n (suffix)."), "#7!", "~!b", CAT_CATEGORY_PROGCMD},
  {"#", "#", D("Python comment (Xcas comment: //)."), nullptr, nullptr, CAT_CATEGORY_PROG},
  {"%", "%", D("a % b means a modulo b"), nullptr, nullptr, CAT_CATEGORY_ARIT | (CAT_CATEGORY_PROGCMD << 8)},
  {"&", "&", D("Logical and or +"), "#1&2", nullptr, CAT_CATEGORY_PROGCMD},
  {"=>", "=>", D("Store (sto key) or convert: 5=>a stores, x^4-1=>* factors, p=>+ partial fractions, sin(x)^2=>cos rewrites with cos."), "#5=>a", "#x^4-1=>*", CAT_CATEGORY_PROGCMD },
  {"a and b", " and ", D("Logical and"), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"a or b", " or ", D("Logical or"), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"abcuv(a,b,c)", nullptr, D("Finds 2 polynomials u,v such that a*u+b*v=c"),"x+1,x^2-2,x", nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"abs(x)", nullptr, D("Absolute value or norm of x"), "-3", "[1,2,3]", CAT_CATEGORY_COMPLEXNUM | (CAT_CATEGORY_REAL<<8)},
  {"acos(x)", nullptr, D("Inverse cosine arccos(x), between 0 and pi."), "1/2", nullptr, CAT_CATEGORY_TRIG},
  {"analyze(f)", nullptr, D("Studies a function: domain, intercepts, symmetry, asymptotes, where it increases and decreases, extrema, concavity. Up and down go through the parts."), "x^3-3x", "(x^2-1)/(x-2)", CAT_CATEGORY_CALCULUS},
  {"append", nullptr, D("Adds an element at the end of a list"),"#l.append(x)", nullptr, CAT_CATEGORY_LIST},
  {"approx(x)", nullptr, D("Decimal value of x."), "pi", nullptr, CAT_CATEGORY_REAL},
  {"arclength(f,a,b)", nullptr, D("Length of the curve y=f(x) from x=a to x=b; also x=g(y), a and b in y, or [x(t),y(t)] for t from a to b. Steps: enter after the answer."), "x^(3/2),0,4", "[cos(t),sin(t)],0,pi", CAT_CATEGORY_CALCULUS},
  {"area(f,g,a,b)", nullptr, D("Area between the curves y=f(x) and y=g(x) from x=a to x=b; a and b left empty: between the points where they meet. area(f,a,b): with the x-axis."), "x^2,x+2", "sin(x),cos(x),0,pi", CAT_CATEGORY_CALCULUS},
  {"arg(z)", nullptr, D("Angle of complex z."), "1+i", nullptr, CAT_CATEGORY_COMPLEXNUM},
  {"asc(string)", nullptr, D("List of ASCII codes of a string"), "\"Hello\"", nullptr, CAT_CATEGORY_ARIT},
  {"asin(x)", nullptr, D("Inverse sine arcsin(x), between -pi/2 and pi/2."), "1/2", nullptr, CAT_CATEGORY_TRIG},
  {"assume(hyp)", nullptr, D("Assumption on variable."), "x>1", "x>-1 and x<1", CAT_CATEGORY_PROGCMD},
  {"atan(x)", nullptr, D("Inverse tangent arctan(x), between -pi/2 and pi/2."), "1", nullptr, CAT_CATEGORY_TRIG},
  {"average(f,a,b)", nullptr, D("Average value of f on [a,b]: its integral divided by b-a."), "x^2,0,3", "sin(x),0,pi", CAT_CATEGORY_CALCULUS},
  {"axes", "axes", D("Axes visible or not axes=1 or 0"), "#axes=0", nullptr, CAT_CATEGORY_PROGCMD << 8},
  //{"binomial(n,p,k)", 0, "binomial(n,p,k) probability to get k success with n trials where p is the probability of success of 1 trial. binomial_cdf(n,p,k) is the probability to get at most k successes. binomial_icdf(n,p,t) returns the smallest k such that binomial_cdf(n,p,k)>=t", "10,.5,4", 0, CAT_CATEGORY_PROBA},
  {"black", "black", D("Display option"), "#display=black", nullptr, CAT_CATEGORY_OPTIONS},
  {"blue", "blue", D("Display option"), "#display=blue", nullptr, CAT_CATEGORY_OPTIONS},
  {"ceil(x)", nullptr, D("Smallest integer not less than x"), "1.2", nullptr, CAT_CATEGORY_REAL},
  {"cfactor(p)", nullptr, D("Factorization over C."), "x^4-1", nullptr, CAT_CATEGORY_ALGEBRA | (CAT_CATEGORY_COMPLEXNUM << 8)},
  {"char(list)", nullptr, D("Converts a list of ASCII codes to a string."), "[97,98,99]", nullptr, CAT_CATEGORY_ARIT},
  {"charpoly(M,x)", nullptr, D("Characteristic polynomial of matrix M in variable x."), "[[1,2],[3,4]],x", nullptr, CAT_CATEGORY_MATRIX},
  {"clearscreen()", "clearscreen()", D("Clear screen."), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"coeff(p,x,n)", nullptr, D("Coefficient of x^n in polynomial p."), nullptr, nullptr, CAT_CATEGORY_POLYNOMIAL},
  //{"comb(n,k)", 0, "Returns nCk", "10,4", 0, CAT_CATEGORY_PROBA},
  {"conj(z)", nullptr, D("Complex conjugate of z."), "1+i", nullptr, CAT_CATEGORY_COMPLEXNUM},
#ifdef WITH_STATS
  {"correlation(X,Y)", nullptr, D("Correlation coefficient r of the points (X[i], Y[i]): from -1 to 1. Statistics (more menu) shows it with a fitted line."), "[1,2,3,4],[2,4,5,9]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"cos(x)", nullptr, D("Cosine."), "pi/3", nullptr, CAT_CATEGORY_TRIG},
  {"cosh(x)", nullptr, D("Hyperbolic cosine (e^x+e^-x)/2."), "0", nullptr, CAT_CATEGORY_TRIG},
  {"cot(x)", nullptr, D("Cotangent 1/tan(x)."), "pi/4", nullptr, CAT_CATEGORY_TRIG},
#ifdef WITH_STATS
  {"covariance(X,Y)", nullptr, D("Covariance of the points (X[i], Y[i])."), "[1,2,3],[2,4,7]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"cpartfrac(p,x)", nullptr, D("Partial fraction decomposition over C."), "1/(x^4-1)", nullptr, CAT_CATEGORY_ALGEBRA | (CAT_CATEGORY_COMPLEXNUM << 8)},
  {"csc(x)", nullptr, D("Cosecant 1/sin(x)."), "pi/6", nullptr, CAT_CATEGORY_TRIG},
  {"csolve(equation,x)", nullptr, D("Solve equation (or polynomial system) in exact mode over the complex numbers."),"x^2+x+1=0", nullptr, CAT_CATEGORY_SOLVE| (CAT_CATEGORY_COMPLEXNUM << 8)},
  {"cyan", "cyan", D("Display option"), "#display=cyan", nullptr, CAT_CATEGORY_OPTIONS},
  {"degree(p,x)", nullptr, D("Degree of polynomial p in x."), "x^4-1", nullptr, CAT_CATEGORY_POLYNOMIAL},
#ifdef WITH_DESOLVE
  {"desolve(equation,t,y)", nullptr, D("Exact differential equation solving."), "desolve([y'+y=exp(x),y(0)=1])", "[y'=[[1,2],[2,1]]*y+[x,x+1],y(0)=[1,2]]", CAT_CATEGORY_SOLVE | (CAT_CATEGORY_CALCULUS << 8)},
#endif
  {"det(A)", nullptr, D("Determinant of matrix A."), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX},
  {"diff(f,var,[n])", nullptr, D("Derivative of expression f with respect to var (order n, n=1 by default), for example diff(sin(x),x) or diff(x^3,x,2). For the derivative in x, f' also works. For the gradient of f, var is the list of variables."), "sin(x),x", "sin(x^2),x,3", CAT_CATEGORY_CALCULUS},
  {"draw_arc(x1,y1,rx,ry,theta1,theta2,c)", nullptr, D("Pixelised arc of ellipse."), "100,100,60,80,0,pi,magenta", nullptr, CAT_CATEGORY_PROGCMD},
  {"draw_circle(x1,y1,r,c)", nullptr, D("Pixelised circle. Option: filled"), "100,100,60,cyan+filled", nullptr, CAT_CATEGORY_PROGCMD},
  {"draw_line(x1,y1,x2,y2,c)", nullptr, D("Pixelised line."), "100,50,300,200,blue", nullptr, CAT_CATEGORY_PROGCMD},
  {"draw_pixel(x,y,color)", nullptr, D("Colors pixel x,y. Run draw_pixel() to synchronise screen."), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"draw_polygon([[x1,y1],...],c)", nullptr, D("Pixelised polygon."), "[[100,50],[30,20],[60,70]],red+filled", nullptr, CAT_CATEGORY_PROGCMD},
  {"draw_rectangle(x,y,w,h,c)", nullptr, D("Rectangle."), "100,50,30,20,red+filled", nullptr, CAT_CATEGORY_PROGCMD},
  {"draw_string(s,x,y,c)", nullptr, D("Draw string s at pixel x,y"), "\"Bonjour\",80,60", nullptr, CAT_CATEGORY_PROGCMD},
  {"egcd(A,B)", nullptr, D("Find polynomials U,V,D such that A*U+B*V=D=gcd(A,B)"),"x^2+3x+1,x^2-5x-1", nullptr, CAT_CATEGORY_POLYNOMIAL},
  //{"elif test", "elif ", D("Test cascade"), 0, 0, CAT_CATEGORY_PROG},
  {"egv(A)", nullptr, D("Eigenvectors of matrix A."), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX},
  {"egvl(A)", nullptr, D("Eigenvalues of matrix A."), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX },
  {"euler(n)",nullptr,D("Euler indicatrix: number of integers < n coprime with n"),"25",nullptr,CAT_CATEGORY_ARIT},
  {"eval(f)", nullptr, D("Evals f."), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"evalc(z)", nullptr, D("Write z=x+i*y."), "1/(1+i*sqrt(3))", nullptr, CAT_CATEGORY_COMPLEXNUM},
  {"exact(x)", nullptr, D("Converts x to an exact fraction."), "1.2", nullptr, CAT_CATEGORY_REAL},
  {"exp(x)", nullptr, D("Exponential e^x."), "1", nullptr, CAT_CATEGORY_REAL},
  {"exp2trig(expr)", nullptr, D("Convert complex exponentials to sin/cos"), "exp(i*x)", nullptr, CAT_CATEGORY_TRIG},
#ifdef WITH_STATS
  {"exponential_regression(X,Y)", nullptr, D("Best fit y = b*a^x through the points (X[i], Y[i]): returns a, b."), "[1,2,3,4],[2,4,9,15]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"extend", nullptr, D("Merge 2 lists. Note that + does not merge lists, it adds vectors"),"#l1.extend(l2)", nullptr, CAT_CATEGORY_LIST},
  {"factor(p,[x])", nullptr, D("Factors polynomial p (run ifactor for an integer). Shortcut: p=>*"), "x^4-1", "x^6+1,sqrt(3)", CAT_CATEGORY_ALGEBRA| (CAT_CATEGORY_POLYNOMIAL << 8)},
  {"filled", "filled", D("Display option"), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"float(x)", nullptr, D("Converts x to a floating point value."), "pi", nullptr, CAT_CATEGORY_REAL},
  {"floor(x)", nullptr, D("Largest integer not greater than x"), "pi", nullptr, CAT_CATEGORY_REAL},
#ifdef WITH_DESOLVE
  {"fourier_an(f,x,T,n,a)", nullptr, D("Cosine Fourier coefficients of f"), "x^2,x,2*pi,n,-pi", nullptr, CAT_CATEGORY_CALCULUS},
  {"fourier_bn(f,x,T,n,a)", nullptr, D("Sine Fourier coefficients of f"), "x^2,x,2*pi,n,-pi", nullptr, CAT_CATEGORY_CALCULUS},
  {"fourier_cn(f,x,T,n,a)", nullptr, D("Exponential Fourier coefficients of f"), "x^2,x,2*pi,n,-pi", nullptr, CAT_CATEGORY_CALCULUS},
#endif
  //{"from math/... import *", "from math import *", D("Access to math or to random functions ([random]) or turtle with English commandnames [turtle]. Math import is not required in KhiCAS"), "#from random import *", "#from turtle import *", CAT_CATEGORY_PROG},
  {"fsolve(equation,x=a..b)", nullptr, D("Approx equation solving in interval a..b."),"cos(x)=x,x=0..1", "cos(x)-x,x=0.0", CAT_CATEGORY_SOLVE},
  // {"function f(x):...", "function f(x) local y;   ffunction:;", D("Function definition."), "#function f(x) local y; y:=x^2; return y; ffunction:;", 0, CAT_CATEGORY_PROG},
  {"gcd(a,b,...)", nullptr, D("Greatest common divisor. See also iegcd and egcd for extended GCD."), "23,13", "x^2-1,x^3-1", CAT_CATEGORY_ARIT | (CAT_CATEGORY_POLYNOMIAL << 8)},
  {"green", "green", D("Display option"), "#display=green", nullptr, CAT_CATEGORY_OPTIONS},
  {"halftan(expr)", nullptr, D("Convert cos, sin, tan with tan(angle/2)."),"cos(x)", nullptr, CAT_CATEGORY_TRIG},
  {"iabcuv(a,b,c)", nullptr, D("Find 2 integers u,v such that a*u+b*v=c"),"23,13,15", nullptr, CAT_CATEGORY_ARIT},
  {"ichinrem([a,m],[b,n])", nullptr,D("Integer chinese remainder of a mod m and b mod n."), "[3,13],[2,7]", nullptr, CAT_CATEGORY_ARIT},
   {"idivis(n)", nullptr, D("Returns the list of divisors of an integer n."), "10", nullptr, CAT_CATEGORY_ARIT},
  {"idn(n)", nullptr, D("Identity matrix of order n"), "4", nullptr, CAT_CATEGORY_MATRIX},
  {"iegcd(a,b)", nullptr, D("Find integers u,v,d such that a*u+b*v=d=gcd(a,b)"),"23,13", nullptr, CAT_CATEGORY_ARIT},
  {"ifactor(n)", nullptr, D("Factorization of an integer (not too large!). Shortcut n=>*"), nullptr, nullptr, CAT_CATEGORY_ARIT},
#if defined WITH_DESOLVE || defined WITH_LAPLACE
  {"ilaplace(f,s,x)", nullptr, D("Inverse Laplace transform of f"), "s/(s^2+1),s,x", nullptr, CAT_CATEGORY_CALCULUS},
#endif
  {"im(z)", nullptr, D("Imaginary part."), "1+i", nullptr, CAT_CATEGORY_COMPLEXNUM},
  {"implicitdiff(eq,x,y)", nullptr, D("dy/dx for y a function of x given by an equation (implicit differentiation). Its steps on the steps screen."), "x^2+y^2=25,x,y", "x^3+y^3=6*x*y,x,y", CAT_CATEGORY_CALCULUS}, // (DeltaCE)
  {"inf", "inf", D("Plus infinity. -inf for minus infinity and infinity for unsigned/complex infinity."), "oo", nullptr, CAT_CATEGORY_CALCULUS},
  {"input()", "input()", D("Read a string from keyboard"), nullptr, nullptr, CAT_CATEGORY_PROG},
  {"integrate(f,x,[a,b])", nullptr, D("Antiderivative of f with respect to x, like integrate(x*sin(x),x). For definite integral enter optional arguments a and b, like integrate(x*sin(x),x,0,pi). For line integral, integrate([field_x,field_y],[x,y],courbe,tmin,tmax), e.g.. ellipse area G:=plotparam([2*cos(t),sin(t)],t):; integrate([0,x],[x,y],G,0,2*pi)."), "x*sin(x),x", "cos(x)/(1+x^4),x,0,inf", CAT_CATEGORY_CALCULUS},
  {"interp(X,Y)", nullptr, D("Lagrange interpolation at points (xi,yi) where X is the list of xi and Y of yi. If interp is passed as 3rd argument, returns the divided differences list."), "[1,2,3,4,5],[0,1,3,4,4]", "[1,2,3,4,5],[0,1,3,4,4],interp", CAT_CATEGORY_POLYNOMIAL},
  {"inv(A)", nullptr, D("Inverse of A."), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX},
  {"iquo(a,b)", nullptr, D("Integer quotient of a and b."), "23,13", nullptr, CAT_CATEGORY_ARIT},
  {"irem(a,b)", nullptr,D("Integer remainder of a and b."), "23,13", nullptr, CAT_CATEGORY_ARIT},
  {"isprime(n)", nullptr, D("Returns 1 if n is prime, 0 otherwise."), "11", "10", CAT_CATEGORY_ARIT},
  //{"jordan(A)", 0, "Jordan normal form of matrix A, returns P and D such that P^-1*A*P=D", "[[1,2],[3,4]]", "[[1,1,-1,2,-1],[2,0,1,-4,-1],[0,1,1,1,1],[0,1,2,0,1],[0,0,-3,3,-1]]", CAT_CATEGORY_MATRIX},
  //{"laguerre(n,a,x)", 0, "n-ieme Laguerre polynomial (default a=0).", "10", 0, CAT_CATEGORY_POLYNOMIAL},
#if defined WITH_DESOLVE || defined WITH_LAPLACE
  {"laplace(f,x,s)", nullptr, D("Laplace transform of f"),"sin(x),x,s", nullptr, CAT_CATEGORY_CALCULUS},
#endif
  {"lcm(a,b,...)", nullptr, D("Least common multiple."), "23,13", "x^2-1,x^3-1", CAT_CATEGORY_ARIT | (CAT_CATEGORY_POLYNOMIAL << 8)},
  {"lcoeff(p,x)", nullptr, D("Leading coefficient of polynomial p in x."), "x^4-1", nullptr, CAT_CATEGORY_POLYNOMIAL},
  //{"legendre(n)", 0, "n-the Legendre polynomial.", "10", "10,t", CAT_CATEGORY_POLYNOMIAL},
  {"len(l)", nullptr, D("Size of a list."), "[3/2,2,1,1/2,3,2,3/2]", nullptr, CAT_CATEGORY_LIST},
  {"limit(f,x=a)", nullptr, D("Limit of f at x = a. Add 1 or -1 for unidirectional limits, e.g. limit(sin(x)/x,x=0) or limit(abs(x)/x,x=0,1)."), "sin(x)/x,x=0", "exp(-1/x),x=0,1", CAT_CATEGORY_CALCULUS},
#ifdef WITH_STATS
  {"linear_regression(X,Y)", nullptr, D("Best line y = a*x + b through the points (X[i], Y[i]): returns a, b. Statistics (more menu) shows it with r and r^2 and graphs it with the points."), "[1,2,3,4],[2,4,5,9]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"linsolve([eq1,eq2,..],[x,y,..])", nullptr, D("Linear system solving. May use the output of lu for O(n^2) solving (see example 2)."),"[x+y=1,x-y=2],[x,y]", "#p,l,u:=lu([[1,2],[3,4]]); linsolve(p,l,u,[5,6])", CAT_CATEGORY_SOLVE | (CAT_CATEGORY_LINALG <<8) | (CAT_CATEGORY_MATRIX << 16)},
  {"ln(x)", nullptr, D("Natural logarithm (base e)."), "e^2", nullptr, CAT_CATEGORY_REAL},
  {"log(x,[b])", nullptr, D("Logarithm in base 10, or in base b: log(8,2) is 3."), "100", "8,2", CAT_CATEGORY_REAL},
#ifdef WITH_STATS
  {"logarithmic_regression(X,Y)", nullptr, D("Best fit y = a*ln(x) + b through the points (X[i], Y[i]): returns a, b."), "[1,2,3,4],[1,3,4,5]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"lu(A)", nullptr, D("LU decomposition LU of matrix A, P*A=L*U"), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX},
  {"magenta", "magenta", D("Display option"), "#display=magenta", nullptr, CAT_CATEGORY_OPTIONS},
  {"map(f,l)", nullptr, D("Maps f on element of list l."),"lambda x:x*x,[1,2,3]", nullptr, CAT_CATEGORY_LIST},
  {"matpow(A,n)", nullptr, D("Returns matrix A^n"), "[[1,2],[3,4]],n","#assume(n>=1);matpow([[0,2],[0,4]],n)",  CAT_CATEGORY_MATRIX},
  {"matrix(r,c,func)", nullptr, D("Matrix from a defining function."), "2,3,(j,k)->j^k", nullptr, CAT_CATEGORY_MATRIX},
#ifdef WITH_STATS
  {"mean(l)", nullptr, D("Mean (average) of the list l, exact when its values are. Statistics (more menu): data in L1 and L2."), "[1,2,3,4]", "L1", CAT_CATEGORY_LIST},
  {"median(l)", nullptr, D("Median of the list l."), "[3,1,4,1,5]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"mult_c_conjugate", nullptr, D("Multiplies by the complex conjugate."), "1+2*i", nullptr,  (CAT_CATEGORY_COMPLEXNUM << 8)},
  {"mult_conjugate", nullptr, D("Multiplies by the conjugate (rationalizes square roots)."), "sqrt(2)-sqrt(3)", nullptr, CAT_CATEGORY_ALGEBRA},
  {"not(x)", nullptr, D("Logical not."), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"numer(x)", nullptr, D("Numerator of x."), "3/4", nullptr, CAT_CATEGORY_POLYNOMIAL},
#ifdef WITH_DESOLVE
  {"odesolve(f(t,y),[t,y],[t0,y0],t1)", nullptr, D("Approx. solution of differential equation y'=f(t,y) and y(t0)=y0, value for t=t1 (add curve to get intermediate values of y)"), "sin(t*y),[t,y],[0,1],2", "0..pi,(t,v)->{[-v[1],v[0]]},[0,1]", CAT_CATEGORY_SOLVE},
#endif
  {"partfrac(p,x)", nullptr, D("Partial fraction expansion. Shortcut p=>+"), "1/(x^4-1)", nullptr, CAT_CATEGORY_ALGEBRA},
  {"plot(expr,x)", nullptr, D("Graph of y = f(x), a list of up to 4, or equations in x and y"), "ln(x),x,0,5", "[x^2+y^2=25,y=x+1]", CAT_CATEGORY_PLOT},
  {"plotfield(f(x,y))", nullptr, D("Slope field of y' = f(x,y); F3 points: solutions through points"), "x-y", "-x/y,[x=-3..3,y=-3..3]", CAT_CATEGORY_PLOT},
  {"plotode(f(x,y),[x0,y0])", nullptr, D("Slope field of y' = f(x,y) and the solution through (x0,y0)"), "x*y,[0,1]", "y-x,[x=-4..4,y],[0,1]", CAT_CATEGORY_PLOT},
  {"plotparam([x,y],t)", nullptr, D("Parametric x(t), y(t), t from 0 to 2pi; or add a,b: t from a to b"), "[cos(3t),sin(2t)],t", "[t^2,t^3],t,-2,2", CAT_CATEGORY_PLOT},
  {"plotpolar(r,theta)", nullptr, D("Polar r(theta), theta from 0 to 2pi; or add a,b: theta from a to b"),"1+cos(theta),theta", "sin(4*theta),theta,0,pi", CAT_CATEGORY_PLOT},
#ifdef WITH_STATS
  {"polynomial_regression(X,Y,n)", nullptr, D("Best polynomial of degree n through the points (X[i], Y[i]): its coefficients, highest power first."), "[1,2,3,4],[1,4,9,17],2", nullptr, CAT_CATEGORY_LIST},
  {"power_regression(X,Y)", nullptr, D("Best fit y = b*x^m through the points (X[i], Y[i]): returns m, b."), "[1,2,3,4],[1,3,8,16]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"powmod(a,n,p)", nullptr, D("Returns a^n mod p."),"123,456,789", nullptr, CAT_CATEGORY_ARIT},
  {"print(expr)", nullptr, D("Print expr in console"), nullptr, nullptr, CAT_CATEGORY_PROG},
  {"proot(p)", nullptr, D("Returns real and complex roots of polynomial p. Example proot([1,2.1,3,4.2]) or proot(x^3+2.1*x^2+3x+4.2)"), "x^3+2.1*x^2+3x+4.2", nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"propfrac(f)", nullptr, D("Long division: quotient plus remainder over the divisor."), "(x^3+1)/(x-2)", nullptr, CAT_CATEGORY_ALGEBRA | (CAT_CATEGORY_POLYNOMIAL << 8)},
  {"purge(x)", nullptr, D("Clears stored variable x."), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  //{"python(f)", 0, "Displays f in Python syntax.", 0, 0, CAT_CATEGORY_PROGCMD},
  //{"python_compat(0|1|2)", 0, "python_compat(0) Xcas syntax, python_compat(1) Python syntax with ^ interpreted as power, python_compat(2) ^ as bit xor", "0", "1", CAT_CATEGORY_PROG},
  {"quo(p,q,x)", nullptr, D("Quotient of synthetic division of polynomials p and q (variable x)."), nullptr, nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"quote(x)", nullptr, D("Returns expression x unevaluated."), nullptr, nullptr, CAT_CATEGORY_ALGEBRA},
  //{"rand()", "rand()", D("Random real between 0 and 1"), 0, 0, CAT_CATEGORY_PROBA},
  //{"randint(a,b)", 0, "Random integer between a and b. With 1 argument in Xcas, random integer between 1 and n.", "5,25", "6", CAT_CATEGORY_PROBA},
  {"ranm(n,m,[loi,parametres])", nullptr, D("Random matrix with integer coefficients or according to a probability law (ranv for a vector). Examples ranm(2,3), ranm(3,2,binomial,20,.3), ranm(4,2,normald,0,1)"), "3,3","4,2,normald,0,1",  CAT_CATEGORY_MATRIX},
  {"ranv(n,[loi,parametres])", nullptr, D("Random vector."), "10","4,normald,0,1", CAT_CATEGORY_LINALG},
  {"ratnormal(x)", nullptr, D("Puts everything over a common denominator."), nullptr, nullptr, CAT_CATEGORY_ALGEBRA},
  {"re(z)", nullptr, D("Real part."), "1+i", nullptr, CAT_CATEGORY_COMPLEXNUM},
  {"red", "red", D("Display option"), "#display=red", nullptr, CAT_CATEGORY_OPTIONS},
  {"rem(p,q,x)", nullptr, D("Remainder of synthetic division of polynomials p and q (variable x)"), nullptr, nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"resultant(p,q,x)", nullptr, D("Resultant in x of polynomials p and q."), "#P:=x^3+p*x+q;resultant(P,P',x);", nullptr, CAT_CATEGORY_POLYNOMIAL},
  //{"rsolve(equation,u(n),[init])", 0, "Solve a recurrence relation.","u(n+1)=2*u(n)+3,u(n),u(0)=1", "([u(n+1)=3*v(n)+u(n),v(n+1)=v(n)+u(n)],[u(n),v(n)],[u(0)=1,v(0)=2]", CAT_CATEGORY_SOLVE},
  {"sec(x)", nullptr, D("Secant 1/cos(x)."), "pi/3", nullptr, CAT_CATEGORY_TRIG},
  {"seq(expr,var,a,b)", nullptr, D("Generates a list from an expression."),"j^2,j,1,10", nullptr, CAT_CATEGORY_PROGCMD},
  //{"si", "si  alors  sinon  fsi;", D("Test."), "#f(x):=si x>0 alors x; sinon -x; fsi;// valeur absolue", 0, CAT_CATEGORY_PROG},
  {"sign(x)", nullptr, D("Returns -1 if x is negative, 0 if x is zero and 1 if x is positive."), nullptr, nullptr, CAT_CATEGORY_REAL},
  {"simplify(expr)", nullptr, D("Returns expr in a simpler form. Shortcut expr=>/"), "sin(3x)/sin(x)", nullptr, CAT_CATEGORY_ALGEBRA},
  {"sin(x)", nullptr, D("Sine."), "pi/6", nullptr, CAT_CATEGORY_TRIG},
  {"sinh(x)", nullptr, D("Hyperbolic sine (e^x-e^-x)/2."), "0", nullptr, CAT_CATEGORY_TRIG},
  {"solve(equation,x)", nullptr, D("Exact solving of equation for x (or of a polynomial system). Run csolve for complex solutions, linsolve for a linear system."), "x^2-x-1=0,x", "[x^2-y^2=0,x^2-z^2=0],[x,y,z]", CAT_CATEGORY_SOLVE},
  {"sorted(l)", nullptr, D("Sorts a list."),"[3/2,2,1,1/2,3,2,3/2]", "[[1,2],[2,3],[4,3]],(x,y)->when(x[1]==y[1],x[0]>y[0],x[1]>y[1]", CAT_CATEGORY_LIST},
  {"sqrt(x)", nullptr, D("Square root."), "8", nullptr, CAT_CATEGORY_REAL},
#ifdef WITH_STATS
  {"stdDev(l)", nullptr, D("Sample standard deviation of the list l (divides by n-1). stddev(l): the population one."), "[2,4,4,4,5,5,7,9]", nullptr, CAT_CATEGORY_LIST},
  {"stddev(l)", nullptr, D("Population standard deviation of the list l (divides by n). stdDev(l): the sample one."), "[2,4,4,4,5,5,7,9]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"subst(a,b=c)", nullptr, D("Replaces b with c in a. Shortcut a(b=c)."), "x^2,x=3", nullptr, CAT_CATEGORY_ALGEBRA},
  {"sum(f,k,m,M)", nullptr, D("Summation of expression f for k from m to M. Example sum(k^2,k,1,n)=>*."), "k,k,1,n", nullptr, CAT_CATEGORY_CALCULUS},
  {"surfacearea(f,a,b,axis)", nullptr, D("Area of the surface made by turning y=f(x), a<=x<=b, around the axis y=c or x=c (y=0: the x-axis)."), "sqrt(x),1,4,y=0", "x^2,0,1,x=0", CAT_CATEGORY_CALCULUS},
  {"tabvar(f,[x=a..b])", nullptr, D("Table of variations of expression f, optional arguments variable x in interval a..b"), "sqrt(x^2+x+1)",  "[cos(t),sin(3t)],t", CAT_CATEGORY_CALCULUS},
  //{"tantque", "tantque  faire   ftantque;", D("While loop."), "#j:=13; tantque j!=1 faire j:=when(even(j),j/2,3j+1); print(j); ftantque;", 0, CAT_CATEGORY_PROG},
  {"tan(x)", nullptr, D("Tangent."), "pi/4", nullptr, CAT_CATEGORY_TRIG},
  {"tanh(x)", nullptr, D("Hyperbolic tangent."), "0", nullptr, CAT_CATEGORY_TRIG},
  {"taylor(f,x=a,n,[polynom])", nullptr, D("Taylor expansion of f of x at a order n, add parameter polynom to remove remainder term."),"sin(x),x=0,5", "sin(x),x=0,5,polynom", CAT_CATEGORY_CALCULUS},
  {"tchebyshev1(n)", nullptr, D("Tchebyshev polynomial 1st kind: cos(n*x)=T_n(cos(x))"), "10", nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"tchebyshev2(n)", nullptr, D("Tchebyshev polynomial 2nd kind: sin((n+1)*x)=sin(x)*U_n(cos(x))"), "10", nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"tcollect(expr)", nullptr, D("Linearize and collect trig functions."),"sin(x)+cos(x)", nullptr, CAT_CATEGORY_TRIG},
  {"texpand(expr)", nullptr, D("Expand trigonometric, exp and ln functions."),"sin(3x)", nullptr, CAT_CATEGORY_TRIG},
  {"time(cmd)", nullptr, D("Time to run a command or set the clock"),"int(1/(x^4+1),x)","8,0", CAT_CATEGORY_PROG},
  {"tlin(expr)", nullptr, D("Trigonometric linearization of expr."),"sin(x)^3", nullptr, CAT_CATEGORY_TRIG},
  {"trace(A)", nullptr, D("Trace of the matrix A."), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX},
  {"tran(A)", nullptr, D("Transposes matrix A. Transconjugate command is trn(A) or A^*."), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX},
  {"trig2exp(expr)", nullptr, D("Convert trigonometric functions to complex exponentials"),"cos(x)^3", nullptr, CAT_CATEGORY_TRIG},
  {"trigcos(expr)", nullptr, D("Convert sin^2 and tan^2 to cos^2."),"sin(x)^4", nullptr, CAT_CATEGORY_TRIG},
  {"trigsin(expr)", nullptr, D("Convert cos^2 and tan^2 to sin^2."),"cos(x)^4", nullptr, CAT_CATEGORY_TRIG},
  {"trigtan(expr)", nullptr, D("Convert cos^2 and sin^2 to tan^2."),"cos(x)^4", nullptr, CAT_CATEGORY_TRIG},
  {"tstep",nullptr, D("Parametric graph step"), "tstep=0.2", nullptr, CAT_CATEGORY_OPTIONS},
#ifdef WITH_STATS
  {"variance(l)", nullptr, D("Population variance of the list l (the square of stddev)."), "[2,4,4,4,5,5,7,9]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"volume(f,g,a,b,axis)", nullptr, D("Volume of the solid made by turning the region between the curves around the axis y=c or x=c (washers or shells, by the axis). a and b left empty: where the curves meet. One curve: volume(f,a,b,axis)."), "x,x^2,y=0", "sqrt(x),0,4,y=0", CAT_CATEGORY_CALCULUS},
  {"xstep",nullptr, D("Funciton graph step"), "xstep=0.2", nullptr, CAT_CATEGORY_OPTIONS},
  //{"version", "version()", D("Khicas 1.5.0, (c) B. Parisse et al. www-fourier.ujf-grenoble.fr/~parisse\nLicense GPL version 2. Interface adapted from Eigenmath for Casio, G. Maia, http://gbl08ma.com. Do not use if CAS calculators are forbidden."), 0, 0, CAT_CATEGORY_PROGCMD},
  {"yellow", "yellow", D("Display option"), "#display=yellow", nullptr, CAT_CATEGORY_OPTIONS},
  {"|", "|", D("Logical or"), "#1|2", nullptr, CAT_CATEGORY_PROGCMD},
  {"~", "~", D("Complement"), "#~7", nullptr, CAT_CATEGORY_PROGCMD},
};

constexpr const int CAT_COMPLETE_COUNT=sizeof(completeCaten)/sizeof(catalogFunc);

const catalogFunc * catalog_entries(int & n){
  n=CAT_COMPLETE_COUNT;
  return completeCaten;
}

std::string insert_string(int index){
  std::string s;
  const catalogFunc * completeCat=completeCaten;
  if (completeCat[index].insert)
    s=completeCat[index].insert;
  else {
    s=completeCat[index].name;
    const int pos=s.find('(');
    if (pos>=0 && pos<s.size())
      s=s.substr(0,pos+1);
  }
  return s;//s+' ';
}

int showCatalog(char* insertText,int preselect,int menupos) {
  // returns 0 on failure (user exit) and 1 on success (user chose a option)
  MenuItem menuitems[CAT_CATEGORY_SOLVE+1];
  menuitems[CAT_CATEGORY_ALL].text = (char*)"All";
  menuitems[CAT_CATEGORY_ALGEBRA].text = (char*)"Algebra";
  menuitems[CAT_CATEGORY_LINALG].text = (char*)"Linear algebra";
  menuitems[CAT_CATEGORY_CALCULUS].text = (char*)"Calculus";
  menuitems[CAT_CATEGORY_ARIT].text = (char*)"Arithmetic, crypto";
  menuitems[CAT_CATEGORY_COMPLEXNUM].text = (char*)"Complexes";
  menuitems[CAT_CATEGORY_POLYNOMIAL].text = (char*)"Polynomials";
  menuitems[CAT_CATEGORY_PROG].text = (char*)"Programs";
  menuitems[CAT_CATEGORY_PROGCMD].text = (char*)"Programmes cmds";
  menuitems[CAT_CATEGORY_REAL].text = (char*)"Reals (0)";
  menuitems[CAT_CATEGORY_OPTIONS].text = (char*)"Options (X,T..)";
  menuitems[CAT_CATEGORY_MATRIX].text = (char*)"Matrices (matrix)";
  menuitems[CAT_CATEGORY_LIST].text = (char*)"Lists";
  menuitems[CAT_CATEGORY_TRIG].text = (char*)"Trigonometry";
  menuitems[CAT_CATEGORY_SOLVE].text = (char*)"Solve";

  Menu menu;
  menu.items=menuitems;
  menu.numitems=sizeof(menuitems)/sizeof(MenuItem);
  menu.scrollout=1;
  menu.title = (char*)"List of commands";
  menu.height=12;
  //puts("catalog 1");
  while(1) {
    if (preselect)
      menu.selection=preselect;
    else {
      if (menupos>0)
	menu.selection=menupos;
      //drawRectangle(0,18,LCD_WIDTH_PX,LCD_HEIGHT_PX-18,_WHITE);
      const int sres = doMenu(&menu);
      if (sres != MENU_RETURN_SELECTION)
	return 0;
    }
    // puts("catalog 3");
    if(doCatalogMenu(insertText, menuitems[menu.selection-1].text, menu.selection-1)) {
      const char * ptr=nullptr;
      if (strcmp("matrix ",insertText)==0 && (ptr=input_matrix(false)) )
	return 0;
      if (strcmp("list ",insertText)==0 && (ptr=input_matrix(true)) )
	return 0;
      return 1;
    }
    if (preselect)
      return 0;
  }
  return 0;
}

// 0 on exit, 1 on success
int doCatalogMenu(char* insertText, const char* title, int category,const char * cmdname) {
  const catalogFunc * completeCat=completeCaten;
  for (;;){
    int allcmds=giac::builtin_lexer_functions_end()-giac::builtin_lexer_functions_begin(); // CAT_COMPLETE_COUNT;;
    // dbg_printf("catalog #nfunc=%i #sizeof=%i",giac::builtin_lexer_functions_end()-giac::builtin_lexer_functions_begin(),sizeof(MenuItem));
    bool isall=category==CAT_CATEGORY_ALL;
    bool isopt=false;//category==CAT_CATEGORY_OPTIONS;
    int nitems = isall? allcmds:(CAT_COMPLETE_COUNT);//CAT_COMPLETE_COUNT;
    vector<MenuItem> menuitems_v(nitems); // (no variable-length array: the CE toolchain v15 frame bias miscompiles them)
    MenuItem * menuitems=&menuitems_v.front();
    int cur = 0,curmi = 0,i=0,menusel=-1,cmdl=cmdname?strlen(cmdname):0;
    while(cur<nitems) {
      if (!isall && menusel<0 && cmdname && !strncmp(cmdname,completeCat[cur].name,cmdl))
        menusel=curmi;
      menuitems[curmi].type = MENUITEM_NORMAL;
      menuitems[curmi].color = _BLACK;
      int cat=completeCat[cur].category;
      if ( isall ||
           (cat & 0xff) == category ||
           (cat & 0xff00) == (category<<8) ||
           (cat & 0xff0000) == (category <<16)
           ){
        const char * text=isall?(giac::builtin_lexer_functions_begin()+cur)->first:isopt?(giac::lexer_tab_int_values_begin+curmi)->keyword:completeCat[cur].name;
        menuitems[curmi].isfolder = isall?allcmds:cur; // little hack: store index of the command in the full list in the isfolder property (unused by the menu system in this case)
        for (;i<CAT_COMPLETE_COUNT;++i){
          const char * catname=completeCat[i].name;
          int tmp=strcmp(catname,text);
          if (tmp>=0){
            size_t st=strlen(text),j=tmp?0:st;
            for (;j<st;++j){
              if (catname[j]!=text[j])
                break;
            }
            if (j==st && (!isalphanum(catname[j]))){
              menuitems[curmi].isfolder = i;
              ++i;
            }
            break;
          }
        }
        menuitems[curmi].text = (char *) text;
        if (menusel<0 && cmdname && !strncmp(cmdname,text,cmdl))
          menusel=curmi;
        curmi++;
      }
      cur++;
    }

    Menu menu;
    if (menusel>=0)
      menu.selection=menusel+1;
    menu.items=menuitems;
    menu.numitems=curmi;
    if (isopt){ menu.selection=5; menu.scroll=4; }
    if (curmi>=100)
      lock_alpha(); // SetSetupSetting( (unsigned int)0x14, 0x88);
    // DisplayStatusArea();
    menu.scrollout=1;
    menu.title = (char *) title;
    menu.type = MENUTYPE_FKEYS;
    menu.height = 12;
    while(1) {
      //drawRectangle(0,18,LCD_WIDTH_PX,LCD_HEIGHT_PX-18,_WHITE);
      Printmini(0,C58,(
                       category==CAT_CATEGORY_ALL?("   input   |  example1  |  example2  |           |   cmd help    "):("   input   | example1 | example2 |    cmds    |  cmd help   ")
                       ),MINI_REV);
      int sres = doMenu(&menu);
      if ((sres==KEY_CTRL_F4 || sres==KEY_CTRL_F9 || sres==KEY_CTRL_F14) && category!=CAT_CATEGORY_ALL){
        break;
      }
      if(sres == MENU_RETURN_EXIT){
        reset_alpha();
        return sres;
      }
      int index=menuitems[menu.selection-1].isfolder;
      // the command's help on DeltaCE's text page (the script editor's text area is not built):
      // its name, what it does, its examples (F2, F3 in the list type them)
      if(sres == KEY_CTRL_F5 || sres==KEY_CTRL_F10 || sres==KEY_CTRL_F15) {
	std::string t(index<allcmds?completeCat[index].name:menuitems[menu.selection-1].text);
	t += "\n\n";
	t += index<allcmds?completeCat[index].desc:"Sorry, no help available";
	for (int k=0;k<2 && index<allcmds;++k){
	  const char * ex=k?completeCat[index].example2:completeCat[index].example;
	  if (!ex) break;
	  t += k?"\nF3: ":"\n\nF2: ";
	  if (ex[0]=='#') t += ex+1;
	  else { t += insert_string(index); t += ex; t += ")"; }
	}
	focus_text("Help on command",t.c_str());
	sres=0;
      }
      if (sres == KEY_CTRL_F2 || sres==KEY_CTRL_F3 ||
	  sres == KEY_CTRL_F7 || sres==KEY_CTRL_F8 ||
	  sres == KEY_CTRL_F12 || sres==KEY_CTRL_F13
	  ) {
	reset_alpha();
	if (index<allcmds && completeCat[index].example){
	  std::string s(insert_string(index));
	  const char * example=nullptr;
	  if (sres==KEY_CTRL_F2 || sres == KEY_CTRL_F7 || sres == KEY_CTRL_F12)
	    example=completeCat[index].example;
	  else
	    example=completeCat[index].example2;
	  if (example){
	    if (example[0]=='#')
	      s=example+1;
	    else {
	      s += example;
	      s += ")";
	    }
	  }
	  strcpy(insertText, s.c_str());
	  return 1;
	}
	if (isopt){
	  int token=menuitems[menu.selection-1].token;
    *insertText = '\0';
	  strcat(insertText,menuitems[menu.selection-1].text);
	  return 1;
	}
	sres=KEY_CTRL_F1;
      }
      if(sres == MENU_RETURN_SELECTION || sres == KEY_CTRL_F1 || sres == KEY_CTRL_F6 || sres == KEY_CTRL_F11) {
	reset_alpha();
	strcpy(insertText,index<allcmds?insert_string(index).c_str():menuitems[menu.selection-1].text);
	return 1;
      }
    }
    title="CATALOG";
    category=0;
  } // end endless for
}
