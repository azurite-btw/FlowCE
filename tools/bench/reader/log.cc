// log.cc: every text given to the line reader, appended to $READLOG (newlines as \1). Linked in by --wrap.
#include "giacPCH.h"
#include <stdio.h>
#include <stdlib.h>
typedef struct yy_buffer_state * B; typedef void * V;
extern "C" B __real__ZN4giac16set_lexer_stringERKN4ustl6stringERPvPKNS_7contextEi(const ustl::string &,V &,const giac::context *,int);
extern "C" B __wrap__ZN4giac16set_lexer_stringERKN4ustl6stringERPvPKNS_7contextEi(const ustl::string & s,V & c,const giac::context * x,int m){
  static FILE * f=getenv("READLOG")?fopen(getenv("READLOG"),"a"):0;
  if (f){ ustl::string t(s); for (unsigned i=0;i<t.size();++i) if (t[i]=='\n') t[i]=1; fprintf(f,"%s\n",t.c_str()); fflush(f); }
  return __real__ZN4giac16set_lexer_stringERKN4ustl6stringERPvPKNS_7contextEi(s,c,x,m);
}
