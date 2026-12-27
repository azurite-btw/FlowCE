// tree.cc: the exact tree giac's line reader makes of each line of stdin (types, subtypes, functions, names, numbers), its error state and messages. Linked with the PC build's objects by reader/build.sh.
#include "giacPCH.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
using namespace giac;
giac::context * contextptr=0;
static void T(const gen & g){
  printf("%d.%d",g.type,(int)(signed char)g.subtype);
  switch (g.type){
  case _INT_: printf(":%d",g.val); break;
  case _DOUBLE_: printf(":%a",g._DOUBLE_val); break;
  case _ZINT: printf(":%s",g.print(context0).c_str()); break;
  case _IDNT: printf(":%s",g._IDNTptr->id_name); break;
  case _STRNG: printf(":\"%s\"",g._STRNGptr->c_str()); break;
  case _FUNC: printf(":%s",g._FUNCptr->ptr()->s); break;
  case _CPLX: printf("("); T(*g._CPLXptr); printf(","); T(*(g._CPLXptr+1)); printf(")"); break;
  case _FRAC: printf("("); T(g._FRACptr->num); printf("/"); T(g._FRACptr->den); printf(")"); break;
  case _SYMB: printf(":%s{",g._SYMBptr->sommet.ptr()->s); T(g._SYMBptr->feuille); printf("}"); break;
  case _VECT: printf("["); for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it){ if (it!=g._VECTptr->begin()) printf(","); T(*it); } printf("]"); break;
  default: printf(":?%s",g.print(context0).c_str());
  }
}
double hg_now_ms(){ return 0; }
int main(){
  contextptr=new context; epsilon(contextptr)=1e-5; angle_radian(1,contextptr); { char c; stack_floor=(size_t)&c-(6<<20); } static char b[70000];
  if (getenv("DEG")) angle_radian(false,contextptr);
  if (getenv("TRYI")) try_parse_i(false,contextptr);
  while (fgets(b,sizeof b,stdin)){
    size_t n=strlen(b); if (n && b[n-1]=='\n') b[--n]=0; for (char * p=b;*p;++p) if (*p==1) *p='\n';
    first_error_line(0,contextptr); gen g(ustl::string(b),contextptr); T(g);
    printf("\t|%d %s\n",first_error_line(contextptr),first_error_line(contextptr)?error_token_name(contextptr).c_str():""); ctrl_c=interrupted=false;
  }
}
