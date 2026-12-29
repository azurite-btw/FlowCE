// The first math on a real Evo: a few problems as FlowCE's console answers them, each with its time and checked against the PC
// build's answer (problems.h, written by build.sh). No keys but the one that ends it.
// shortcut: running out of memory isn't handled, the problems here need far less; before anything typed is evaluated

#include "giacPCH.h"
#include <stdio.h>
#include <string.h>
#include "evo_runtime.h"
#define PROB_CALLS // prob_call, which answer.cc uses (as in the driver)
#include "../../src/prob_math.h"
#include "problems.h"
giac::context * contextptr;
std::string khicas_do_run(const char * s);
extern "C" int clock_gettime(clockid_t,struct timespec * t){ const u32 ms=evo_api()->ticks(); t->tv_sec=ms/1000; t->tv_nsec=ms%1000*1000000L; return 0; }
extern "C" int main(){
  AppAPI * api=evo_api();
  char t[64], c;
  contextptr=new giac::context; // (as the driver and main.cc)
  giac::epsilon(contextptr)=1e-5;
  giac::angle_radian(1,contextptr);
  giac::stack_floor=(size_t)&c-(STACK-8192);
  api->clear(0);
  snprintf(t,sizeof t,"FLOWCE SPEED TEST   HEAP %u",(unsigned)evo_heap_free());
  api->draw_text(8,6,t,0xFFFF,1); api->present();
  int y=16,bad=0; u32 total=0;
  for (const problem & p:problems){
    api->draw_text(8,y+=16,p.in,0x8410,1); api->present();
    const u32 t0=api->ticks();
    const std::string r=khicas_do_run(p.in);
    const u32 ms=api->ticks()-t0;
    const bool ok=!strcmp(r.c_str(),p.out);
    total+=ms; bad+=!ok;
    snprintf(t,sizeof t,"%u MS %s",(unsigned)ms,ok?"OK":"WRONG");
    api->draw_text(212,y,t,ok?0x07E0:0xF800,1); api->present();
  }
  snprintf(t,sizeof t,"TOTAL %u MS",(unsigned)total);
  api->draw_text(8,y+=24,t,0xFFFF,1);
  api->draw_text(8,y+20,bad?"SOME ANSWERS WRONG":"ALL ANSWERS OK",bad?0xF800:0x07E0,2);
  api->present();
  api->wait_key();
  return 0;
}
