#include "calc.h"
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "menuGUI.h"
#include "textGUI.h"
#include "console.h"
#include "file.h"
#include "main.h"
#include "focus.h"
#include <sys/lcd.h>
#if !defined std
#define std ustl
#endif
using namespace std;

//typedef scrollbar TScrollbar;
textArea * edptr=nullptr;
void displaylogo();
#define C24 24 // 24 on 90
#define C22 22
#define C19 19
#define C154 154
#define C6 6 // 6
#define C7 21

void swapint(int &a,int &b){
  const int t=a;
  a=b;
  b=t;
}

bool is_alphanum(char c){  return isalpha(c) || (c>='0' && c<='9');}

char tolower(char c)
{
  if (c >= 'A' && c <= 'Z')
    c += 32;
  return c;
}
char toupper(char c)
{
  if (c >= 'a' && c <= 'z')
    c -= 32;
  return c;
}

/* copy over the next token from an input string, WITHOUT
   skipping leading blanks. The token is terminated by the
   first appearance of tokchar, or by the end of the source
   string.

   The caller must supply sufficient space in token to
   receive any token, Otherwise tokens will be truncated.

   Returns: a pointer past the terminating tokchar.

   This will happily return an infinity of empty tokens if
   called with src pointing to the end of a string. Tokens
   will never include a copy of tokchar.

   A better name would be "strtkn", except that is reserved
   for the system namespace. Change to that at your risk.

   released to Public Domain, by C.B. Falconer.
   Published 2006-02-20. Attribution appreciated.
   Modified by gbl08ma not to skip blanks at the beginning.
*/

 /* toksplit */

void fix_newlines(textArea * r_edptr){
  //dbg_printf("fix newlines %i %x %x\n",r_edptr->elements.size(),&r_edptr->elements[0],&r_edptr->elements[1]);
  r_edptr->elements[0].newLine=0;
  for (size_t i=1;i<r_edptr->elements.size();++i)
    r_edptr->elements[i].newLine=1;
  for (size_t i=0;i<r_edptr->elements.size();++i){
    string S=r_edptr->elements[i].s;
    if (S.size()>120)
      r_edptr->minimini=1;
    constexpr const int cut=240;
    if (r_edptr->longlinescut && S.size()>cut){
      // string too long, cut it, set font to minimini
      int j;
      for (j=(4*cut)/5;j>=(2*cut)/5;--j){
        if (!isalphanum(S[j]))
          break;
      }
      textElement elem; elem.newLine=1; elem.s=S.substr(j,S.size()-j);
      r_edptr->elements[i].s=S.substr(0,j);
      r_edptr->elements.insert(r_edptr->elements.begin()+i+1,elem);
    }
  }
  
}

void add(textArea *r_edptr,const std::string & s){
  //dbg_printf("add %s\n",s.c_str());
  int r=1;
  for (size_t i=0;i<s.size();++i){
    if (s[i]=='\n' || s[i]==char(0x9c))
      ++r;
  }  
  //dbg_printf("before add %i %i\n",r_edptr->elements.size(),r);
  r_edptr->elements.reserve(r_edptr->elements.size()+r);
  //dbg_printf("after add\n");
  textElement cur;
  cur.lineSpacing=0;
  for (size_t i=0;i<s.size();++i){
    char c=s[i];
    if (c==char(0x9c))
      c='\n';
    if (c!='\n'){
      if (c!=char(0x0d))
        cur.s += c;
      continue;
    }
    string tmp=string(cur.s.begin(),cur.s.end());
    cur.s.swap(tmp);
    //dbg_printf("add %i %s\n",r_edptr->elements.size(),cur.s.c_str());
    r_edptr->elements.push_back(cur);
    //dbg_printf("added %i %x\n",r_edptr->elements.size(),&r_edptr->elements[i]);
    ++r_edptr->line;
    cur.s="";
  }
  if (cur.s.size()){
    //dbg_printf("add %i %s\n",r_edptr->elements.size(),cur.s.c_str());
    r_edptr->elements.push_back(cur);
    //dbg_printf("added %i %x\n",r_edptr->elements.size(),&r_edptr->elements.back());
    ++r_edptr->line;
  }
  //dbg_printf("added %i\n",r_edptr->elements.size());
  fix_newlines(r_edptr);
}

std::string merge_area(const std::vector<textElement> & v){
  std::string s;
  for (size_t i=0;i<v.size();++i){
    s += v[i].s;
    s += '\n';
  }
  return s;
}

int check_leave(textArea * text){
  if (text->editable && text->filename.size()){
    if (text->changed){
      // save or cancel?
      std::string tmp=text->filename;
      if (strcmp(tmp.c_str(),"session.py")==0){
        if (
            0 //confirm("Changes will be lost","F1: cancel, F5: confirm")==KEY_CTRL_F1
            )
          return 2;
        else
          return 0;
      }
      tmp += " was modified!";
      if (confirm(tmp.c_str(),"F1: save, F5: discard changes")==KEY_CTRL_F1){
        save_script(text->filename.c_str(),merge_area(text->elements));
        text->changed=false;
        return 1;
      }
      return 0;
    }
    return 1;
  }
  return 0;
}

void do_restart(){
  python_free();
}

void chk_restart(){
  drawRectangle(0, 18, LCD_WIDTH_PX, LCD_HEIGHT_PX-18, _WHITE);
  if (confirm("Keep variables?","F1: keep,   F5: erase")==KEY_CTRL_F5)
    do_restart();
}

