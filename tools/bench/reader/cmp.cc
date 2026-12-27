// cmp.cc: the old reader (flex, from git) and the new one (kreader.cc) side by side, token by token: code, value, what is left in the value, state, position, text.
// stdin: lines (\x01 = newline), or arguments: "all <n>" every string of up to n pieces, "rand <count> <seed>". Built by reader/build.sh.
#include "giacPCH.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "input_lexer.h"
#define YYSTYPE gen
#define YY_EXTRA_TYPE context const *
using namespace giac;
#include "lexer.h"
namespace giac { YY_BUFFER_STATE old_set_lexer_string(const std::string &,yyscan_t &,GIAC_CONTEXT,int maxsize=0); int old_delete_lexer_string(YY_BUFFER_STATE &,yyscan_t &); }
int old_yylex(gen *,yyscan_t); char * old_yyget_text(yyscan_t); char old_yy_next(yyscan_t);
giac::context * contextptr=0,* A,* B; double hg_now_ms(){ return 0; }
typedef std::vector<char> buf;
static char out[2][400000]; static int len; static char * o;
#define P(...) len+=snprintf(o+len,len<390000?9000:0,__VA_ARGS__)
static void T(const gen & g){
  P("%d.%d",g.type,g.type==_DOUBLE_?0:(int)(signed char)g.subtype); // (a double's subtype is never set)
  switch (g.type){
  case _INT_: P(":%d",g.val); break;
  case _DOUBLE_: P(":%a",g._DOUBLE_val); break;
  case _IDNT: P(":%s",g._IDNTptr->id_name); break;
  case _STRNG: P(":%d\"",(int)g._STRNGptr->size()); for (unsigned i=0;i<g._STRNGptr->size();++i) P("%c",(*g._STRNGptr)[i]?(*g._STRNGptr)[i]:'\x02'); break;
  case _FUNC: P(":%s",g._FUNCptr->ptr()->s); break;
  case _SYMB: P(":%s{",g._SYMBptr->sommet.ptr()->s); T(g._SYMBptr->feuille); P("}"); break;
  case _VECT: P("["); for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it){ T(*it); P(","); } P("]"); break;
  default: P(":?%s",g.print(context0).c_str());
  }
}
static int mode=0; // bits: brackets not closed, i is a name, a quote is open
// signs and words left out on purpose (docs/pruning.md): what comes before them must still be the same
static const char * const gone[]={"+=","++","-/-","--","-=","**=","*=","^=","^*","/%=","/%","/=","===","=%","=<","<<=","<<",">>=",">>","::","|=","%%%%(","%%%%)","%%%[","%%%]","%%%(","%%%)","%%[","%%]","%%(","%%)","%/=","%/","%_(","%_)","%[","%]","%$","%=","&*","&^","&=","'+'","'-'","'*'","'args'","@@","@","#",".",
 "augmente_de","diminue_de","est_divise_par","est_eleve_puissance","est_multiplie_par","feuille","logo[","rpn_func[","curve[","halfline[","matrix[","args","ou","label","throw","xcas_mode","\xa1","\xc2\xa7","\xc3\xa2\xc2\xa6\xc2\x83","\xc3\xa2\xc2\xa6\xc2\x84","\xce\xaf","\xe5Q","\xe6\xb9","\xe6\xbb","\xe6\xbc","\xef\x80\xaf",0};
// what build 43 reads in its own way: ? in names and numbers, degrees, and(a,b) mod(a,b) where a value begins; and a text with ][
static bool rows(const char * s){ for (;(s=strchr(s,']'));) if (*(s+=1+strspn(s+1," "))=='[') return true; return false; }
static bool left_out(const char * t,int code,int before,char next){
  if ((t[1] && strchr(t,'?') && *t!='"' && *t!='`') || strstr(t,"\xc2\xb0")) return true;
  if (!before && (next=='(' || next==' ') && (!strcmp(t,"and") || !strcmp(t,"or") || !strcmp(t,"xor") || !strcmp(t,"mod"))) return true;
  if (code==262 && !t[1] && *t!='"') return true; // an unknown character was a string
  if (*t=='0' && code==259) return true; // @12
  if (*t=='%' && code==259) return true; // %b was a name
  for (const char * const * p=gone;*p;++p) if (!strcmp(*p,t)) return true;
  return false;
}
static int cut; // where the old one read a sign that is left out
static void run(int k,const char * s){
  context * c=k?B:A; o=out[k]; len=0;
  lexer_close_parenthesis(!(mode&1),c); i_sqrt_minus1(!(mode&2),c);
  yyscan_t sc; YY_BUFFER_STATE st=k?set_lexer_string(ustl::string(s),sc,c):old_set_lexer_string(ustl::string(s),sc,c);
  if (strlen(s)<3000) P("text %s\n",currently_scanned(c)); // (longer: the old one leaves it on freed memory)
  if (mode&4) opened_quote(1,c);
  gen v(77); v.subtype=5; if (!k) cut=-1;
  if (!k && rows(s)) cut=0;
  for (int i=0;i<5000 && (k || cut<0);++i){
    int before=index_status(c),t=k?giac_yylex(&v,sc):old_yylex(&v,sc);
    if (!k && (left_out(old_yyget_text(sc),t,before,old_yy_next(sc)) || (t==258 && v.type==_VECT))){ cut=len; break; }
    P("%d <%s> l%d i%d q%d s%d ",t,k?giac_yyget_text(sc):old_yyget_text(sc),lexer_line_number(c),index_status(c),opened_quote(c),spread_formula(c)); T(v); P("\n");
    if (!t || (k && t==2)) break;
  }
  if (k) delete_lexer_string(st,sc); else old_delete_lexer_string(st,sc);
}
static long n=0,bad=0,wrong=0;
static void one(const char * s){
  ++n; 
  static const char * const skip[]={"/*","<<",">>","/%=","%/=","&=","|=","^=","**=",0}; // (no such comments any more; the others end the old program)
  for (const char * const * p=skip;*p;++p) if (strstr(s,*p)){ ++wrong; return; }
  run(1,s); run(0,s);
  { char * w=strstr(out[1],"\n2 <=>"); if (w && (cut<0 || cut>w+1-out[1])) cut=w+1-out[1]; } // (= after another sign)
  if (cut>=0){ ++wrong; out[1][cut]=0; out[0][cut]=0; }
  if (strcmp(out[0],out[1])){
    if (++bad<=(getenv("MAX")?atoi(getenv("MAX")):12)){
      printf("DIFFERENT (mode %d): %s\n",mode,s); char * a=out[0],* b=out[1];
      while (1){ char * x=strchr(a,'\n'),* y=strchr(b,'\n'); if (!x || !y || x-a!=y-b || memcmp(a,b,x-a)){ printf("  old %.*s\n  new %.*s\n",x?(int)(x-a):9,a,y?(int)(y-b):9,b); break; } a=x+1; b=y+1; }
    }
  }
}
static const char * const piece[]={"0","1","7","9","x","e","E","b","o","h","A","_","a","i","\"","`","\\","\n"," ","\t","(",")","[","]","{","}","+","-","*","/","^","%","&","|","!","?","'",",",";",":","=","<",">",".","#","$","@","~","\xc2\xb0","\xc2\xb2","\xe2\x80\xb2","\xe2\x80\xb3","\xe2\x88\x92","\xe2\x88\x91","\xe2\x86\x92","\xe2\x89\xa4","\xcf\x80","\xce\xb8","\xc3\xbf","\xe5","\xe6","\xee","\x7f","\x05","\xef\x80\x80","\xe2\x96\xb6","\xe2\x88\x9a","\xe2\x84\xaf","\xe2",
 // (the rest only in random strings)
 "not","in"," in","or","and","list","seq","set","args","log","pi","inf","mod","poly1","Ans","sin(","%%","%%%","++","--","//","/*","*/","..","]["," :;",";","(NULL","--3","1e5","0x","0b","#x","1.5","\r","\x89","\xe2\x88\x86","\xe2\x88\x8f","\xef\x80\xaf","\xa1","\xe2\x96\xba","\xc2\xa7","xor","@@","->","false","color","error","for","when","sqrt(","3","5","2","y","n","t","r","f","8"};
enum { NP=sizeof(piece)/sizeof(*piece),NA=69 };
int main(int c,char ** v){
  A=new context; B=new context; contextptr=A; epsilon(1e-5,A); epsilon(1e-5,B); static char b[80000];
  FILE * nul=fopen("/dev/null","w"); (void)nul;
  if (c>2 && !strcmp(v[1],"all")){
    int m=atoi(v[2]),from=c>3?atoi(v[3]):0,to=c>4?atoi(v[4]):NA;
    for (int L=1;L<=m;++L){ int d[8]={0}; d[0]=from; while (1){ b[0]=0; for (int i=0;i<L;++i) strcat(b,piece[d[i]]); one(b); int i=L-1; while (i>0 && ++d[i]==NA) d[i--]=0; if (!i && ++d[0]>=to) break; } }
  }
  else if (c>3 && !strcmp(v[1],"rand")){
    srand(atoi(v[3])); for (long k=atol(v[2]);k--;){ b[0]=0; mode=rand()%8; int L=1+rand()%14; for (int i=0;i<L;++i) strcat(b,piece[rand()%NP]); one(b); }
  }
  else while (fgets(b,sizeof b,stdin)){ size_t l=strlen(b); if (l && b[l-1]=='\n') b[--l]=0; for (char * p=b;*p;++p) if (*p==1) *p='\n'; for (mode=0;mode<8;++mode) one(b); }
  printf("%ld texts, %ld different, %ld with a sign left out on purpose\n",n,bad,wrong); return bad!=0;
}
