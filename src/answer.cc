// FlowCE's answers (see answer.h): the steps do_run (main.cc) applies around giac's eval. Plain
// giac, no calculator calls: tools/hostgiac's -k option compiles this file too.
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#ifdef HOSTGIAC
#include <time.h> // (before giac: first.h defines a clock macro)
#endif
#include "answer.h"
#include "mathinput.h"
#include <giac/kdisplay.h>

using namespace std;
extern giac::context * contextptr;
const char * gone_command(const char * text); // a command taken out (tlin): what to do instead; 0: none (tiinput_glue.cc)
extern "C" {
  bool khicas_implicit_mult(char * line,int maxlen); // paper notation + TI implicit multiplication (tiinput_glue.cc)
  extern volatile unsigned char focus_phase; // focus.cc: the phase probe (tools/emu)
}
// symbolic(o,makesequence(a,b)) and symbolic(o,a) out of line: inline, each use took ~100 bytes
// of eZ80 code (4.4 KB for the 42 of sym2)
static __attribute__((noinline)) giac::gen sym2(const giac::unary_function_ptr * o,const giac::gen & a,const giac::gen & b){
  return giac::symbolic(o,giac::makesequence(a,b));
}
static __attribute__((noinline)) giac::gen sym1(const giac::unary_function_ptr * o,const giac::gen & a){
  return giac::symbolic(o,a);
}
// eval, normal and ratnormal with the context, out of line (each use pushed the context and called)
#define NI static __attribute__((noinline))
NI giac::gen evl(const giac::gen & g){ return giac::eval(g,1,contextptr); }
NI giac::gen nrm(const giac::gen & g){ return giac::normal(g,contextptr); }
NI giac::gen ratn(const giac::gen & g){ return giac::ratnormal(g,contextptr); }
NI giac::gen sbs(const giac::gen & e,const giac::gen & i,const giac::gen & n){ return giac::subst(e,i,n,false,contextptr); } // (subst without quoting)
NI giac::gen evf(const giac::gen & g){ return giac::evalf(g,1,contextptr); } // (evalf to a decimal)
NI giac::gen dv(const giac::gen & f,const giac::gen & x){ return giac::derive(f,x,contextptr); }
NI bool spos(const giac::gen & g){ return giac::is_strictly_positive(g,contextptr); }
NI bool isneg(const giac::gen & g){ return giac::is_strictly_positive(-g,contextptr); } // (g<0)
// g is u(a,b,...), a list of arguments: n of them (n>0), at least one (n<0), any number (0)
// (g.is_symb_of_sommet(at_pow) && its feuille is a list of 2: isv(g,at_pow,2))
NI bool isv(const giac::gen & g,const giac::unary_function_ptr * u,int n){
  if (!g.is_symb_of_sommet(u) || g._SYMBptr->feuille.type!=giac::_VECT)
    return false;
  const unsigned s=g._SYMBptr->feuille._VECTptr->size();
  return n>0?s==(unsigned)n:n<0?s>0:true;
}
// sym2 with the commonest operators (each use pushed the operator too)
static __attribute__((noinline)) giac::gen spw(const giac::gen & a,const giac::gen & b){ return sym2(giac::at_pow,a,b); }
static __attribute__((noinline)) giac::gen spr(const giac::gen & a,const giac::gen & b){ return sym2(giac::at_prod,a,b); }
static __attribute__((noinline)) giac::gen spl(const giac::gen & a,const giac::gen & b){ return sym2(giac::at_plus,a,b); }
// o(a,b,c) of a list as one term, or the one element alone / always o(...) (a sum or product being built)
static __attribute__((noinline)) giac::gen seq(const giac::vecteur & v,const giac::unary_function_ptr * o){ return sym1(o,giac::gen(v,giac::_SEQ__VECT)); }
static __attribute__((noinline)) giac::gen join(const giac::vecteur & v,const giac::unary_function_ptr * o){ return v.size()==1?v.front():seq(v,o); }
// a result giac could not give: undef or a message string (the answer then stays as it was)
static __attribute__((noinline)) bool bad(const giac::gen & g){ return giac::is_undef(g) || g.type==giac::_STRNG; }
// fn(makesequence(a,b),contextptr) for giac's commands of two arguments (_degree, _integrate, _solve...)
static __attribute__((noinline)) giac::gen ap2(giac::gen (*fn)(const giac::gen &,const giac::context *),const giac::gen & a,const giac::gen & b){ return fn(giac::makesequence(a,b),contextptr); }
// e without x in it: giac's is_constant_wrt differentiates e, slow on the calculator for the tests
// of every factor of an integrand (integrate(asin(x)*x,x) 29.8 s -> 23.2 s without), and calls
// x<=-3 constant
static __attribute__((noinline)) bool free_of(const giac::gen & e,const giac::gen & x){
  return !giac::contains(e,x);
}
#ifdef HOSTGIAC
// ANSWER_TRACE=1 (host only): each step's result and its tree on stderr
#include <stdio.h>
static void tree(const giac::gen & g,std::string & o){
  using namespace giac;
  if (g.type==_SYMB){
    o+=g._SYMBptr->sommet.ptr()->s;
    o+='(';
    tree(g._SYMBptr->feuille,o);
    o+=')';
  }
  else if (g.type==_VECT){
    char b[16];
    sprintf(b,"v%d[",g.subtype);
    o+=b;
    for (unsigned i=0;i<g._VECTptr->size();++i){
      if (i) o+=',';
      tree((*g._VECTptr)[i],o);
    }
    o+=']';
  }
  else
    o+=g.print(contextptr);
}
static double trace_ms(){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec*1e3+t.tv_nsec/1e6; }
static double trace_t0;
static void trace_time(const char * what){
  if (!getenv("ANSWER_TRACE"))
    return;
  const double t=trace_ms();
  fprintf(stderr,"  (%s: %.1f ms)\n",what,t-trace_t0);
  trace_t0=t;
}
static void trace_step(const char * what,const giac::gen & g){
  if (!getenv("ANSWER_TRACE"))
    return;
  std::string t;
  tree(g,t);
  fprintf(stderr,"  [%s] %s\n        %s\n",what,g.print(contextptr).c_str(),t.c_str());
}
#else
#define trace_step(w,g)
#define trace_time(w)
#endif

// Results a normalization may improve: sums, quotients, negative powers, numeric radicals
// other than sqrt(n). Products of plain powers (2^x*3^y, cos(x)*sin(x), sqrt(x)) are left alone.
static bool simplify_candidate(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it){
      if (simplify_candidate(*it))
        return true;
    }
    return false;
  }
  if (g.type!=_SYMB)
    return false;
  const unary_function_ptr & u=g._SYMBptr->sommet;
  const gen & f=g._SYMBptr->feuille;
  if (u==at_plus || u==at_inv || u==at_tan) // (tan: tan(x)*cos(x) is sin(x))
    return true;
  if (u==at_pow && f.type==_VECT && f._VECTptr->size()==2){
    const gen & b=f._VECTptr->front(),e=f._VECTptr->back();
    if ((e.type==_INT_ || e.type==_FRAC) && isneg(e))
      return true;
    if (e.type==_FRAC && (b.type==_FRAC || (b.type==_INT_ && !is_one(e*2))))
      return true;
  }
  return simplify_candidate(f);
}

// a term printed with a leading minus: -x^2, -2*x, -ln(...), -3
static bool neg_term(const giac::gen & t){
  using namespace giac;
  if (t.type==_INT_ || t.type==_ZINT || t.type==_DOUBLE_ || t.type==_FRAC)
    return isneg(t);
  if (t.is_symb_of_sommet(at_neg))
    return true;
  if (isv(t,at_prod,-1))
    return neg_term(t._SYMBptr->feuille._VECTptr->front());
  return false;
}
// the order of a product's factors as textbooks write them: numbers, pi, a variable or its power,
// e^(...), the rest (functions, sums); lists last, in their order (matrices do not commute)
static int factor_rank(const giac::gen & t){
  using namespace giac;
  if (t.type==_INT_ || t.type==_ZINT || t.type==_FRAC || t.type==_DOUBLE_)
    return 0;
  if (t.is_symb_of_sommet(at_inv) && (t._SYMBptr->feuille.type==_INT_ || t._SYMBptr->feuille.type==_ZINT))
    return 0; // 1/2 as inv(2): a number (e^(x^2)*(x^2-1)/2, not e^(x^2)/2*(x^2-1))
  if (t==cst_pi) // 2*pi*x
    return 1;
  if (t.type==_IDNT)
    return 2;
  if (isv(t,at_pow,2)
      && t._SYMBptr->feuille._VECTptr->front().type==_IDNT && !(t._SYMBptr->feuille._VECTptr->front()==cst_pi))
    return 2;
  if (t.is_symb_of_sommet(at_exp)) // e^x*cos(x), not cos(x)*e^x
    return 3;
  return t.type==_VECT?5:4;
}
// n/d with the sign in front: -3/(16(x-1)), not (-3)/(16(x-1)) (a sum then prints "- 3/...")
static giac::gen tb_quotient(const giac::gen & n,const giac::gen & d){
  using namespace giac;
  if ((n.type==_INT_ || n.type==_ZINT) && isneg(n))
    return sym1(at_neg,sym2(at_division,-n,d));
  if (isv(n,at_prod,-1)){
    const gen & c=n._SYMBptr->feuille._VECTptr->front(); // -3*x: -(3x)/d
    if ((c.type==_INT_ || c.type==_ZINT) && isneg(c)){
      vecteur v(*n._SYMBptr->feuille._VECTptr);
      v.front()=-c;
      if (is_one(v.front()))
        v.erase(v.begin());
      const gen m=join(v,at_prod);
      return sym1(at_neg,sym2(at_division,m,d));
    }
  }
  return sym2(at_division,n,d);
}
// the degree of a monomial c*x^k in its variable (v: 0 until the first one is seen), -1 if t is
// not one (another variable, a function...)
static int mono_deg(const giac::gen & t,giac::gen & v){
  using namespace giac;
  if (t.type==_INT_ || t.type==_ZINT || t.type==_FRAC)
    return 0;
  if (t.type==_IDNT){
    if (is_zero(v)) v=t;
    return t==v?1:-1;
  }
  if (t.type!=_SYMB)
    return -1;
  const gen & a=t._SYMBptr->feuille;
  if (t._SYMBptr->sommet==at_neg)
    return mono_deg(a,v);
  if (t._SYMBptr->sommet==at_inv)
    return a.type==_INT_ || a.type==_ZINT?0:-1;
  if (a.type!=_VECT)
    return -1;
  const vecteur & u=*a._VECTptr;
  if (t._SYMBptr->sommet==at_pow && u.size()==2 && u[1].type==_INT_ && u[1].val>0){
    const int d=mono_deg(u[0],v);
    return d==1?u[1].val:-1;
  }
  if (t._SYMBptr->sommet==at_division && u.size()==2 && (u[1].type==_INT_ || u[1].type==_ZINT))
    return mono_deg(u[0],v);
  if (t._SYMBptr->sommet==at_prod){
    int s=0;
    for (unsigned i=0;i<u.size();++i){
      const int d=mono_deg(u[i],v);
      if (d<0) return -1;
      s+=d;
    }
    return s;
  }
  return -1;
}
// a sum whose leading term is negative: the highest power of a polynomial in one variable (2-x^2),
// else most of its terms (-a-b+c)
static __attribute__((noinline)) bool lead_negative(const giac::gen & p){
  using namespace giac;
  if (!isv(p,at_plus,0) || p._SYMBptr->feuille._VECTptr->size()<2)
    return false;
  const vecteur & w=*p._SYMBptr->feuille._VECTptr;
  gen v=0;
  int best=-1,neg=0;
  bool lead=false,poly=true;
  for (unsigned k=0;k<w.size();++k){
    const int d=mono_deg(w[k],v);
    const bool n=neg_term(w[k]);
    neg+=n;
    if (d<0)
      poly=false;
    else if (d>best){
      best=d;
      lead=n;
    }
  }
  return poly?lead:2*neg>(int)w.size();
}
// -p, term by term: -(2-x^2) is -2+x^2
static giac::gen neg_sum(const giac::gen & p){
  using namespace giac;
  vecteur w(*p._SYMBptr->feuille._VECTptr);
  for (unsigned k=0;k<w.size();++k){
    gen & t=w[k];
    if (t.is_symb_of_sommet(at_neg)){
      const gen a=t._SYMBptr->feuille; // (a copy before t is replaced)
      t=a;
    }
    else if (t.type==_INT_ || t.type==_ZINT || t.type==_FRAC || t.type==_DOUBLE_)
      t=-t;
    else if (isv(t,at_prod,-1) && neg_term(t._SYMBptr->feuille._VECTptr->front())){
      vecteur u(*t._SYMBptr->feuille._VECTptr);
      u.front()=-u.front();
      t=is_one(u.front()) && u.size()==2?u.back():seq(u,at_prod);
    }
    else
      t=sym1(at_neg,t);
  }
  return seq(w,at_plus);
}
// t is a variable's power x^e (x: e=1), e rational
static bool var_power(const giac::gen & t,giac::gen & b,giac::gen & e){
  using namespace giac;
  if (t.type==_IDNT && !(t==cst_pi)){
    b=t;
    e=1;
    return true;
  }
  if (isv(t,at_pow,2)){
    const gen & x=t._SYMBptr->feuille._VECTptr->front(),& p=t._SYMBptr->feuille._VECTptr->back();
    if (x.type==_IDNT && !(x==cst_pi) && (p.type==_INT_ || p.type==_FRAC)){
      b=x;
      e=p;
      return true;
    }
  }
  if (t.is_symb_of_sommet(at_inv) && var_power(t._SYMBptr->feuille,b,e)){ // 1/x^(2/9): -2/9
    e=-e;
    return true;
  }
  return false;
}
// t is b^e or (b^f)^n (e=f*n), b a function, e not a number (sin(2x)^x, (sin(2x)^x)^3)
static bool pow_of(const giac::gen & t,giac::gen & b,giac::gen & e){
  using namespace giac;
  if (!isv(t,at_pow,2))
    return false;
  b=t._SYMBptr->feuille._VECTptr->front();
  e=t._SYMBptr->feuille._VECTptr->back();
  if (e.type==_INT_ && isv(b,at_pow,2)){
    e=b._SYMBptr->feuille._VECTptr->back()*e;
    b=b._SYMBptr->feuille._VECTptr->front();
  }
  return b.type==_SYMB && !is_constant_wrt(e,lidnt(b).empty()?zero:lidnt(b).front(),contextptr) && e.type!=_INT_ && e.type!=_FRAC;
}
// the rational content of a sum: the gcd of its terms' numerators over the lcm of their
// denominators, negative when every term is (1/13 for 2sin(3x)/13-3cos(3x)/13, 2 for
// 8x^3-12x^2+12x-6, -1 for -x^2-2x-2); 1 when nothing comes out
// the number factor of a term: 3 for 3x^2, 2/13 for 2sin(3x)/13 (a division positive_first
// built), 1 for sin(x); false for a decimal
static bool num_coef(const giac::gen & t,giac::gen & c){
  using namespace giac;
  c=1;
  if (t.type==_INT_ || t.type==_ZINT || t.type==_FRAC){
    c=t;
    return true;
  }
  if (t.type==_DOUBLE_ || t.type==_CPLX)
    return false;
  if (t.type!=_SYMB)
    return true;
  const gen & f=t._SYMBptr->feuille;
  if (t._SYMBptr->sommet==at_neg)
    return num_coef(f,c);
  if (t._SYMBptr->sommet==at_inv){
    if (f.type==_INT_ || f.type==_ZINT)
      c=inv(f,contextptr);
    return true;
  }
  if ((t._SYMBptr->sommet==at_prod || t._SYMBptr->sommet==at_division) && f.type==_VECT){
    for (unsigned k=0;k<f._VECTptr->size();++k){
      gen d;
      if (!num_coef((*f._VECTptr)[k],d))
        return false;
      c=t._SYMBptr->sommet==at_division && k?c/d:c*d;
    }
  }
  return true;
}
static __attribute__((noinline)) giac::gen sum_content(const giac::gen & p){
  using namespace giac;
  const vecteur & w=*p._SYMBptr->feuille._VECTptr;
  gen nu=0,de=1;
  bool allneg=true;
  for (unsigned k=0;k<w.size();++k){
    gen c;
    allneg=allneg && neg_term(w[k]);
    if (!num_coef(w[k],c))
      return 1;
    c=abs(c,contextptr);
    nu=gcd(nu,_numer(c,contextptr));
    de=lcm(de,_denom(c,contextptr));
  }
  if (is_zero(nu))
    return 1;
  const gen r=nu/de;
  return allneg?-r:r;
}
// a product's order: factor_rank, then polynomials of one variable by degree and constant term:
// (x-2)(x+2)(x^2+4), (x-2)(x-3) (giac's factor gave its factors in an order that changes with the
// session)
static bool poly_key(const giac::gen & t,int & deg,double & c0,giac::gen & v){
  using namespace giac;
  if (!isv(t,at_plus,0))
    return false;
  v=0;
  deg=0;
  c0=0;
  const vecteur & w=*t._SYMBptr->feuille._VECTptr;
  for (unsigned k=0;k<w.size();++k){
    const int d=mono_deg(w[k],v);
    if (d<0)
      return false;
    if (d>deg)
      deg=d;
    if (!d){
      const gen e=evf(w[k]);
      if (e.type!=_DOUBLE_)
        return false;
      c0=e._DOUBLE_val;
    }
  }
  return true;
}
// sin, cos, sec, csc, tan, cot (or a power of one) in that order, as textbooks write them:
// 2sin(x)cos(x), sec(x)tan(x), -csc(x)cot(x) (the calculator's giac gave 2cos(x)sin(x))
static int trig_key(giac::gen t,int & size){
  using namespace giac;
  if (isv(t,at_pow,0))
    t=t._SYMBptr->feuille._VECTptr->front();
  const unary_function_ptr * const fs[]={at_sin,at_cos,at_sec,at_csc,at_tan,at_cot};
  for (int k=0;k<6;++k)
    if (t.is_symb_of_sommet(fs[k])){
      size=taille(t._SYMBptr->feuille,64);
      return k;
    }
  return 6;
}
static __attribute__((noinline)) bool factor_before(const giac::gen & a,const giac::gen & b){
  const int ra=factor_rank(a),rb=factor_rank(b);
  if (ra!=rb)
    return ra<rb;
  int sa,sb;
  const int ta=trig_key(a,sa),tb=trig_key(b,sb);
  if (ta<6 && tb<6) // the simpler argument first: sin(x)cos(x)sin(1+cos(x)^2)
    return sa<sb || (sa==sb && ta<tb);
  if (ra!=4)
    return false;
  int da,db;
  double ca,cb;
  giac::gen va,vb; // (one variable: (x+1)(y-1) stays)
  const bool pa=poly_key(a,da,ca,va),pb=poly_key(b,db,cb,vb);
  if (pa!=pb) // the polynomial first: (x^2-2)sin(x), not sin(x)(x^2-2) (the calculator's order)
    return pa;
  if (!pa || !(va==vb))
    return false;
  const double aa=ca<0?-ca:ca,ab=cb<0?-cb:cb; // (x-2)(x-3), (x-2)(x+2): the smaller constant, minus first
  return da<db || (da==db && (aa<ab || (aa==ab && ca<cb)));
}
// the power of the variable a term has as a factor: 3*x/8 1, x^2*e^x 2, sin(2x)/4 0
static __attribute__((noinline)) int x_power(const giac::gen & t){
  using namespace giac;
  if (isv(t,at_division,0)) // x^3/3
    return x_power(t._SYMBptr->feuille._VECTptr->front());
  if (t.is_symb_of_sommet(at_neg))
    return x_power(t._SYMBptr->feuille);
  // (60 times the exponent: x^(3/2) 90, x 60, sqrt(x) 30, so that 2x^(3/2)-3x+6sqrt(x))
  gen b,e;
  if (!var_power(t,b,e) && isv(t,at_prod,0))
    for (const_iterateur it=t._SYMBptr->feuille._VECTptr->begin();it!=t._SYMBptr->feuille._VECTptr->end() && !var_power(*it,b,e);++it)
      ;
  const gen k=e*60;
  return k.type==_INT_ && k.val>0?k.val:k.type==_FRAC && spos(k)?_floor(k,contextptr).val:0;
}
// positive_first's divisions as giac's products: ratnormal took 16*(x^2/8) for 16 times an unknown
// function (5-16x^2/8); eval rewrote cot as cos/sin
static giac::gen undiv(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    vecteur w(*g._VECTptr);
    for (iterateur it=w.begin();it!=w.end();++it)
      *it=undiv(*it);
    return gen(w,g.subtype);
  }
  if (g.type!=_SYMB)
    return g;
  const gen f=undiv(g._SYMBptr->feuille);
  if (g._SYMBptr->sommet==at_division && f.type==_VECT && f._VECTptr->size()==2)
    return spr(f._VECTptr->front(),symb_inv(f._VECTptr->back()));
  return sym1(&g._SYMBptr->sommet,f);
}
// a sum of two terms starts with the positive one: 4-x^2, ln|x-2|-ln|x+2|, x-ln(e^x+1)
// (giac gives -x^2+4, -ln|x+2|+ln|x-2|, -ln(e^x+1)+x)
// integers and powers of integers only: ifactor's answer (giac multiplies any other such product itself)
static __attribute__((noinline)) bool prime_product(const giac::vecteur & w){
  using namespace giac;
  for (unsigned i=0;i<w.size();++i){
    const gen & b=isv(w[i],at_pow,2)?w[i]._SYMBptr->feuille._VECTptr->front():w[i];
    if (!b.is_integer() || (!(b==w[i]) && !w[i]._SYMBptr->feuille._VECTptr->back().is_integer()))
      return false;
  }
  return true;
}
giac::gen positive_first(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    vecteur w(*g._VECTptr);
    for (iterateur it=w.begin();it!=w.end();++it)
      *it=positive_first(*it);
    return gen(w,g.subtype);
  }
  if (g.type!=_SYMB || g._SYMBptr->sommet==at_program)
    return g;
  gen f=positive_first(g._SYMBptr->feuille);
  if (g._SYMBptr->sommet==at_plus && f.type==_VECT && f._VECTptr->size()>2){
    // a polynomial in one variable: descending powers (giac's ratnormal gave 20x^11+88x^9+...
    // +11x^12/2+...)
    gen v=0;
    vecteur & w=*f._VECTptr;
    int deg[64];
    unsigned k=0;
    for (;k<w.size() && k<64;++k)
      if ((deg[k]=mono_deg(w[k],v))<0) break;
    if (k<w.size() && w.size()<=64) // not a polynomial: terms c*x^k*(functions) by the degree of
      for (k=0;k<w.size();++k)          // their power of x, the others 0
        deg[k]=x_power(w[k]);
    for (unsigned i=1;i<w.size() && w.size()<=64;++i)
      for (unsigned j=i;j>0 && deg[j]>deg[j-1];--j){
        swapgen(w[j],w[j-1]);
        const int t=deg[j]; deg[j]=deg[j-1]; deg[j-1]=t;
      }
  }
  if (g._SYMBptr->sommet==at_plus && f.type==_VECT && f._VECTptr->size()==2 && neg_term(f._VECTptr->front()) && !neg_term(f._VECTptr->back())){
    vecteur & w=*f._VECTptr; // two terms only: -x^3+3*x^2-2 keeps its descending powers
    swapgen(w[0],w[1]);
  }
  if (g._SYMBptr->sommet==at_plus && f.type==_VECT && f._VECTptr->size()==2 && has_i(f._VECTptr->front()) && !has_i(f._VECTptr->back())){
    vecteur & w=*f._VECTptr; // a+bi: 1+i*sqrt(3), -1+i*sqrt(3) (the real part first)
    swapgen(w[0],w[1]);
  }
  if (g._SYMBptr->sommet==at_plus && f.type==_VECT){
    // -(2-x^2)*sin(x) is +(x^2-2)*sin(x): 2x*cos(x)+(x^2-2)*sin(x), not 2x*cos(x)-(2-x^2)*sin(x)
    for (unsigned k=0;k<f._VECTptr->size();++k){
      gen & t=(*f._VECTptr)[k];
      if (!t.is_symb_of_sommet(at_neg))
        continue;
      const gen & a=t._SYMBptr->feuille;
      vecteur fac=isv(a,at_prod,0)?*a._SYMBptr->feuille._VECTptr:vecteur(1,a);
      for (unsigned i=0;i<fac.size();++i){
        if (!lead_negative(fac[i]))
          continue;
        fac[i]=positive_first(neg_sum(fac[i]));
        t=join(fac,at_prod);
        break;
      }
    }
  }
  if (g._SYMBptr->sommet==at_neg){ // -(cos(x)-sin(x))*u: (sin(x)-cos(x))*u (a difference flips)
    vecteur w=isv(f,at_prod,0)?*f._SYMBptr->feuille._VECTptr:vecteur(1,f);
    for (unsigned i=0;i<w.size();++i){
      if (!isv(w[i],at_plus,2))
        continue;
      const vecteur & d=*w[i]._SYMBptr->feuille._VECTptr;
      gen v0=0,v1=0;
      if (neg_term(d[0])==neg_term(d[1]) || (mono_deg(d[0],v0)>=0 && mono_deg(d[1],v1)>=0)) // (not -(x-2)(x-3))
        continue;
      w[i]=positive_first(neg_sum(w[i]));
      return join(w,at_prod);
    }
  }
  if (g._SYMBptr->sommet==at_pow && f.type==_VECT && f._VECTptr->size()==2 && f._VECTptr->back().type==_INT_){
    // (x^(1/3))^2 is x^(2/3); (x^(1/3))^-2 is 1/x^(2/3)
    const gen & b=f._VECTptr->front();
    if (isv(b,at_pow,2)
        && b._SYMBptr->feuille._VECTptr->front().type==_IDNT && b._SYMBptr->feuille._VECTptr->back().type==_FRAC){
      const gen e=(*b._SYMBptr->feuille._VECTptr)[1]*f._VECTptr->back(),x=b._SYMBptr->feuille._VECTptr->front();
      if (isneg(e))
        return symb_inv(is_one(-e)?x:spw(x,-e));
      return is_one(e)?x:spw(x,e);
    }
  }
  if (g._SYMBptr->sommet==at_prod && f.type==_VECT && f._VECTptr->size()>=2){
    vecteur & w=*f._VECTptr;
    if (prime_product(w)) // (ifactor(30): not 30 again)
      return sym1(at_prod,f);
    // a product in the product, one product: 1/2*(2*ln|x|) (normal_args) is ln|x|, not 2ln|x|/2;
    // 1/d built below it is inv(d) again: sin(x)/(2(sin(x)^2-1)), not sin(x)*1/(2(...))
    for (unsigned i=0;i<w.size();++i)
      if (isv(w[i],at_division,0) && is_one(w[i]._SYMBptr->feuille._VECTptr->front()))
        w[i]=symb_inv(w[i]._SYMBptr->feuille._VECTptr->back());
      else if (isv(w[i],at_prod,-1)){
        const vecteur in=*w[i]._SYMBptr->feuille._VECTptr;
        w.erase(w.begin()+i);
        w.insert(w.begin()+i,in.begin(),in.end());
        i+=in.size()-1;
      }
    // b^-q is a denominator: 3x^2/(2sqrt(x^3+1)), not 3x^2/sqrt(x^3+1)/2
    for (unsigned i=0;i<w.size();++i)
      if (isv(w[i],at_pow,2)){
        const gen & e=w[i]._SYMBptr->feuille._VECTptr->back();
        if ((e.type==_FRAC || e.type==_INT_) && isneg(e)){
          const gen & b=w[i]._SYMBptr->feuille._VECTptr->front();
          w[i]=symb_inv(is_one(-e)?b:spw(b,-e));
        }
      }
    // x^2*sign(x) is x*|x| (the integral of |x|: x*|x|/2)
    for (unsigned i=0;i<w.size();++i){
      if (!w[i].is_symb_of_sommet(at_sign) || w[i]._SYMBptr->feuille.type!=_IDNT)
        continue;
      const gen v=w[i]._SYMBptr->feuille; // (a copy: w[i] is replaced below)
      for (unsigned j=0;j<w.size();++j){
        gen b,e;
        if (j==i || !var_power(w[j],b,e) || !(b==v) || e.type!=_INT_ || e.val<1)
          continue;
        w[i]=sym1(at_abs,v);
        w[j]=e.val==1?plus_one:e.val==2?v:spw(v,e-1);
        break;
      }
    }
    // a sum's numbers out: e^(2x)*(2sin(3x)/13-3cos(3x)/13) is e^(2x)(2sin(3x)-3cos(3x))/13,
    // e^(2x)(8x^3-12x^2+12x-6)/16 is e^(2x)(4x^3-6x^2+6x-3)/8, e^(-x)(-x^2-2x-2) is -e^(-x)(x^2+2x+2)
    for (unsigned i=0;i<w.size();++i){
      if (!isv(w[i],at_plus,0))
        continue;
      const gen c=sum_content(w[i]);
      if (is_one(c))
        continue;
      w[i]=positive_first(ratn(undiv(w[i])/c));
      w.insert(w.begin(),c); // (the sum moves to i+1: the loop goes on after it)
      ++i;
    }
    // powers of one function with exponents in x merged: giac keeps sin(2x)^(4x) as
    // sin(2x)^x*(sin(2x)^x)^3 (the derivative of sin(2x)^(4x))
    for (unsigned i=0;i<w.size();++i){
      gen bi,ei;
      if (!pow_of(w[i],bi,ei))
        continue;
      for (unsigned j=i+1;j<w.size();++j){
        gen bj,ej;
        if (!pow_of(w[j],bj,ej) || !(bj==bi))
          continue;
        ei=ratn(ei+ej);
        w.erase(w.begin()+j);
        --j;
        w[i]=spw(bi,ei);
      }
    }
    // the powers of one variable merged: x*x^(1/3) is x^(4/3), 1/(x^(2/9)*x) is 1/x^(11/9)
    for (unsigned i=0;i<w.size();++i){
      gen bi,ei;
      if (!var_power(w[i],bi,ei))
        continue;
      bool merged=false;
      for (unsigned j=i+1;j<w.size();++j){
        gen bj,ej;
        if (!var_power(w[j],bj,ej) || !(bj==bi))
          continue;
        ei=ei+ej;
        w.erase(w.begin()+j);
        --j;
        merged=true;
      }
      if (!merged)
        continue;
      if (is_zero(ei) && w.size()>1){ // x^2/x^2: 1
        w.erase(w.begin()+i);
        --i;
        continue;
      }
      const bool den=isneg(ei);
      const gen p=den?-ei:ei,q=is_zero(p)?plus_one:is_one(p)?bi:spw(bi,p);
      w[i]=den?symb_inv(q):q;
    }
    if (w.size()==1)
      return w[0];
    // factors: numbers, then x and its powers, then the rest (x*cos(x), 3*x^2*e^(3x); giac:
    // cos(x)*x, x^2*3*exp(3*x)); a stable insertion sort
    for (unsigned i=1;i<w.size();++i)
      for (unsigned j=i;j>0 && factor_before(w[j],w[j-1]);--j)
        swapgen(w[j],w[j-1]);
    while (w.size()>=2 && factor_rank(w[0])==0 && factor_rank(w[1])==0){ // 3*2*x: 6*x (diff(f(x),x,2))
      w[0]=evl(w[0]*w[1]); // (3*inv(2): 3/2)
      w.erase(w.begin()+1);
    }
    if (w.size()>=2 && is_one(w[0]))
      w.erase(w.begin());
    if (w.size()==1)
      return w[0];
    // two denominators or more, one fraction: (18*x-7)*inv(9)*inv(x^2+9) is (18x-7)/(9(x^2+9)), not
    // ((18x-7)/9)/(x^2+9) (partfrac)
    // (a fraction coefficient's denominator too: 3x^2/(2sqrt(x^3+1)), not 3/2*x^2/sqrt(x^3+1),
    // printed 3*x^2/sqrt(x^3+1)/2)
    int ninv=0;
    for (unsigned i=0;i<w.size();++i)
      ninv+=w[i].is_symb_of_sommet(at_inv);
    const bool fr0=w[0].type==_FRAC && spos(w[0]._FRACptr->den) && !is_one(w[0]._FRACptr->den);
    if (ninv>=2 || (ninv>=1 && fr0)){
      vecteur nu,de;
      for (unsigned i=0;i<w.size();++i){
        if (!i && fr0){
          if (!is_one(w[0]._FRACptr->num))
            nu.push_back(w[0]._FRACptr->num);
          de.push_back(w[0]._FRACptr->den);
          continue;
        }
        (w[i].is_symb_of_sommet(at_inv)?de:nu).push_back(w[i].is_symb_of_sommet(at_inv)?w[i]._SYMBptr->feuille:w[i]);
      }
      const gen n=nu.empty()?plus_one:join(nu,at_prod);
      return tb_quotient(n,seq(de,at_prod));
    }
    // 1/2*(x+1) -> (x+1)/2, 3/2*u -> 3*u/2: arctan((x+1)/2), not arctan(1/2*(x+1)) (the 1/2: a
    // fraction or inv(2))
    const bool fr=w.size()==2 && w[0].type==_FRAC && spos(w[0]._FRACptr->den);
    const bool iv=w.size()==2 && w[0].is_symb_of_sommet(at_inv) && w[0]._SYMBptr->feuille.type==_INT_ && w[0]._SYMBptr->feuille.val>1;
    if (fr || iv){
      const gen q=iv?w[0]._SYMBptr->feuille:w[0]._FRACptr->den,p=iv?plus_one:w[0]._FRACptr->num;
      if (w[1].is_symb_of_sommet(at_inv)) // 7/9*inv(x^2): 7/(9x^2), not (7/x^2)/9
        return tb_quotient(p,spr(q,w[1]._SYMBptr->feuille));
      const gen num=is_one(p)?w[1]:spr(p,w[1]);
      return tb_quotient(num,q);
    }
    if (w[0]==-1){ // -1*e^(-x)*(x^2+2x+2): -e^(-x)*(x^2+2x+2)
      w.erase(w.begin());
      return sym1(at_neg,w.size()==1?w[0]:sym1(at_prod,f));
    }
  }
  return sym1(&g._SYMBptr->sommet,f);
}

// the answer has tan or a power of sin or cos (sin(x)^2, 1/cos(x)): sin^2+cos^2=1 can shorten
// it; e^x*(cos(x)+sin(x)) cannot (the rewrite cost 0.5 s there for nothing)
static bool trig_power(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
      if (trig_power(*it)) return true;
    return false;
  }
  if (g.type!=_SYMB)
    return false;
  const gen & a=g._SYMBptr->feuille;
  if (g._SYMBptr->sommet==at_tan)
    return true;
  if ((g._SYMBptr->sommet==at_pow && a.type==_VECT && a._VECTptr->size()==2) || g._SYMBptr->sommet==at_inv){
    const gen & b=g._SYMBptr->sommet==at_inv?a:a._VECTptr->front();
    if (b.is_symb_of_sommet(at_sin) || b.is_symb_of_sommet(at_cos))
      return true;
  }
  return trig_power(a);
}

// a polynomial factor: an identifier or a sum of identifiers' monomials (x, x-1, x^2+y), or a
// positive integer power of one ((x^2+1)^2); sum: it is (or is a power of) a sum
static __attribute__((noinline)) bool poly_factor(const giac::gen & f,bool & sum){
  using namespace giac;
  gen b=f;
  if (f.is_symb_of_sommet(at_pow)){
    const gen & e=f._SYMBptr->feuille;
    if (e.type!=_VECT || e._VECTptr->size()!=2 || e._VECTptr->back().type!=_INT_ || e._VECTptr->back().val<1)
      return false;
    b=e._VECTptr->front();
  }
  if (b.type!=_IDNT && !b.is_symb_of_sommet(at_plus))
    return false;
  const vecteur lv=lvar(b);
  for (const_iterateur it=lv.begin();it!=lv.end();++it)
    if (it->type!=_IDNT || *it==cst_pi)
      return false;
  if (b.is_symb_of_sommet(at_plus))
    sum=true;
  return !lv.empty();
}
// An answer already factored stays factored (B. Parisse: autosimplify(1) keeps the structure of a
// factored expression; ratnormal expanded a stored (x-1)*(x+1) to x^2-1): numbers times at least
// two polynomial factors, one of them a sum. Its numbers are multiplied (3*2*x*(x^2+1)^2 is
// 6*x*(x^2+1)^2) and each factor's base normalized; undef if g is not such a product.
static __attribute__((noinline)) giac::gen keep_factored(const giac::gen & g){
  using namespace giac;
  const bool neg=g.is_symb_of_sommet(at_neg);
  const gen & h=neg?g._SYMBptr->feuille:g;
  if (!isv(h,at_prod,0))
    return undef;
  gen c=neg?-1:1;
  vecteur f;
  bool sum=false;
  const vecteur & v=*h._SYMBptr->feuille._VECTptr;
  for (const_iterateur it=v.begin();it!=v.end();++it){
    if (it->type==_INT_ || it->type==_ZINT || it->type==_FRAC)
      c=c*(*it);
    else if (it->is_symb_of_sommet(at_inv) && is_integer(it->_SYMBptr->feuille))
      c=c/it->_SYMBptr->feuille;
    else if (poly_factor(*it,sum))
      f.push_back(it->is_symb_of_sommet(at_pow)?symb_pow(ratn(it->_SYMBptr->feuille._VECTptr->front()),it->_SYMBptr->feuille._VECTptr->back()):ratn(*it));
    else
      return undef;
  }
  if (f.size()<2 || !sum || is_zero(c))
    return undef;
  if (is_minus_one(c))
    return symb_neg(seq(f,at_prod));
  if (!is_one(c))
    f.insert(f.begin(),c);
  return seq(f,at_prod);
}

// Automatic normalization of results. giac's default autosimplify ("regroup") leaves
// (4*sqrt(2)*pi+pi)/2-pi*(-4*sqrt(2)+1)/2, (x^2-1)/(x-1) or 2*x/(2*sqrt(x^2+1)) as is.
// ratnormal fixes those (4*sqrt(2)*pi, x+1, x/sqrt(x^2+1)) quickly: radicals, pi, sin(x)...
// are just symbols to it. simplify() is only used on tiny trig expressions without radicals
// (sin(x)^2+cos(x)^2 -> 1). History: simplify under a time budget (interrupted through
// control_c) exited the app on diff(sqrt(x^2+1),x) and reset the calculator after 80 s on
// cos(pi/12); KhiCAS must never interrupt giac on its own.
// g's numerator and denominator from one fxnd (_numer and _denom are each a fxnd of all of g; of a
// vector, each of its elements)
static void num_den(const giac::gen & g,giac::gen & n,giac::gen & d){
  using namespace giac;
  const gen nd=g.type==_VECT?zero:_fxnd(g,contextptr);
  if (nd.type==_VECT && nd._VECTptr->size()==2){ n=nd._VECTptr->front(); d=nd._VECTptr->back(); }
  else if (g.type==_VECT){ n=_numer(g,contextptr); d=_denom(g,contextptr); }
  else n=d=nd;
}
// A polynomial's tree: whole numbers and fractions, names, under +, *, - and powers to a positive
// integer. Steps that cannot change such an answer are skipped for it (its denominator is a number;
// with a free name, evalf gives no number: 15 ms each, on every answer like x^3-3x).
static bool poly_like(const giac::gen & g){
  using namespace giac;
  if (g.type==_INT_ || g.type==_ZINT || g.type==_IDNT)
    return true;
  if (g.type==_FRAC)
    return (g._FRACptr->num.type==_INT_ || g._FRACptr->num.type==_ZINT) && (g._FRACptr->den.type==_INT_ || g._FRACptr->den.type==_ZINT);
  if (g.type!=_SYMB)
    return false;
  const gen & f=g._SYMBptr->feuille;
  if (g._SYMBptr->sommet==at_neg)
    return poly_like(f);
  if (g._SYMBptr->sommet==at_inv) // (a coefficient: x^3/3 is x^3*inv(3))
    return (f.type==_INT_ || f.type==_ZINT) && !is_zero(f);
  if (g._SYMBptr->sommet==at_pow)
    return f.type==_VECT && f._VECTptr->size()==2 && f._VECTptr->back().type==_INT_ && f._VECTptr->back().val>0 && poly_like(f._VECTptr->front());
  if (g._SYMBptr->sommet!=at_plus && g._SYMBptr->sommet!=at_prod)
    return false;
  if (f.type!=_VECT)
    return poly_like(f);
  for (const_iterateur it=f._VECTptr->begin();it!=f._VECTptr->end();++it)
    if (!poly_like(*it))
      return false;
  return true;
}
// numbers and names under +, *, -, powers and the usual functions (none binds a name, as integrate
// or sum do): with a free name, evalf gives no number (evalf of atan(x) took 0.26 s, for nothing)
static bool fn_tree(const giac::gen & g){
  using namespace giac;
  if (g.type==_INT_ || g.type==_ZINT || g.type==_FRAC || g.type==_DOUBLE_ || g.type==_IDNT)
    return true;
  if (g.type!=_SYMB)
    return false;
  static const unary_function_ptr * const ok[]={at_plus,at_prod,at_neg,at_inv,at_pow,at_exp,at_ln,at_sin,at_cos,at_tan,
    at_asin,at_acos,at_atan,at_sqrt,at_abs,at_sinh,at_cosh,at_tanh};
  unsigned k=0;
  while (k<sizeof(ok)/sizeof(*ok) && !(g._SYMBptr->sommet==ok[k]))
    ++k;
  if (k==sizeof(ok)/sizeof(*ok))
    return false;
  const gen & f=g._SYMBptr->feuille;
  if (f.type!=_VECT)
    return fn_tree(f);
  for (const_iterateur it=f._VECTptr->begin();it!=f._VECTptr->end();++it)
    if (!fn_tree(*it))
      return false;
  return true;
}
// a name in g that has no value (not pi, infinity, undef, euler_gamma)
static bool free_name(const giac::gen & g){
  using namespace giac;
  if (g.type==_IDNT)
    return !(g==cst_pi) && !(g==cst_euler_gamma) && !is_inf(g) && !is_undef(g) && evl(g)==g;
  if (g.type==_SYMB)
    return free_name(g._SYMBptr->feuille);
  if (g.type==_VECT)
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
      if (free_name(*it))
        return true;
  return false;
}
// contains(g,the name n), without parsing n each time (names compare by their text)
static bool has_name(const giac::gen & g,const char * n){
  using namespace giac;
  if (g.type==_IDNT)
    return !strcmp(g._IDNTptr->id_name,n);
  if (g.type==_SYMB)
    return has_name(g._SYMBptr->feuille,n);
  if (g.type==_FRAC)
    return has_name(g._FRACptr->num,n) || has_name(g._FRACptr->den,n);
  if (g.type==_VECT)
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
      if (has_name(*it,n))
        return true;
  return false;
}
// normal() of g when it has one radical, a square root (the trig substitution answers it shortens):
// with several roots (x^(1/6), x^(1/4), sqrt(x)) normal builds an algebraic extension for each
// and took 15 s on the PC (hours on the calculator) for the derivative of x^(1/6)-7x^(1/4)+3sqrt(x),
// to be thrown away; g then
// (radicals: 1 if g's radicals are square roots of one base (or none), -1 if a base has roots of
// different indices (x^(1/9), x^(1/3), sqrt(x)): factor builds the same extensions for those
// (d/dx 7x^(4/9)-2sqrt(x^7)+x^(4/3) never ended on the calculator), 0 otherwise)
static int radicals(const giac::gen & g){
  using namespace giac;
  const vecteur v=lop(g,at_pow);
  vecteur bases,dens;
  for (const_iterateur it=v.begin();it!=v.end();++it){
    const gen & f=it->_SYMBptr->feuille;
    if (f.type!=_VECT || f._VECTptr->size()!=2 || f._VECTptr->back().type!=_FRAC)
      continue;
    const gen & b=f._VECTptr->front(),& d=f._VECTptr->back()._FRACptr->den;
    unsigned i=0;
    while (i<bases.size() && !is_zero(ratn(bases[i]-b)))
      ++i;
    if (i<bases.size() && !(dens[i]==d))
      return -1;
    if (i==bases.size()){
      bases.push_back(b);
      dens.push_back(d);
    }
  }
  return bases.size()>1 || (bases.size()==1 && !(dens.front()==2))?0:1;
}
// answer_after's: the last one normalized and its form (0 outside it). auto_simplify and drop_constants
// ask for the same one, 0.5 s on the calculator for an antiderivative with a root; the form is its own
static giac::gen * normal_in,* normal_out;
static giac::gen safe_normal(const giac::gen & g){
  if (normal_in && (g==*normal_in || g==*normal_out) && g.type==giac::_SYMB)
    return *normal_out;
  if (radicals(g)!=1)
    return g;
  const giac::gen r=nrm(g);
  if (normal_in){ *normal_in=g; *normal_out=r; }
  return r;
}
// a sum's terms rational in its variable, collected: the 4th derivative of ln(x^6)-cos(4x) was
// 360/x^4-720/x^4-...-2016/x^4-256cos(4x)+..., now -36/x^4-256cos(4x)+... (kept if shorter)
static __attribute__((noinline)) giac::gen collect_rational(const giac::gen & g){
  using namespace giac;
  const vecteur ids=lidnt(g);
  if (!isv(g,at_plus,0) || ids.size()!=1)
    return g;
  // a polynomial: auto_simplify left it as ratnormal writes it, or as it was when that was shorter;
  // ratnormal of its terms again is that same form, never shorter (29 ms on x^3-3x, for nothing)
  if (poly_like(g))
    return g;
  gen r=0;
  vecteur rest;
  int n=0;
  for (const_iterateur it=g._SYMBptr->feuille._VECTptr->begin();it!=g._SYMBptr->feuille._VECTptr->end();++it){
    const vecteur lv=lvar(*it);
    if (lv.size()==1 && lv.front()==ids.front()){
      r=r+*it;
      ++n;
    }
    else
      rest.push_back(*it);
  }
  if (n<2)
    return g;
  rest.insert(rest.begin(),ratn(r));
  const gen s=join(rest,at_plus);
  return taille(s,1000)<taille(g,1000)?s:g;
}
// (DeltaCE) the numbers of a sum added up: ratnormal over sqrt(2) leaves x^2+2x-2+1 (the square of
// sqrt(2) comes out after), shown so for (x+sqrt(2)+1)(x-sqrt(2)+1) and x^2+12x+10=>*
static __attribute__((noinline)) giac::gen combine_numbers(const giac::gen & s){
  using namespace giac;
  if (!isv(s,at_plus,0))
    return s;
  vecteur rest;
  gen c=0;
  int n=0;
  for (const_iterateur it=s._SYMBptr->feuille._VECTptr->begin();it!=s._SYMBptr->feuille._VECTptr->end();++it){
    const gen & t=*it;
    if (t.type==_INT_ || t.type==_ZINT || t.type==_FRAC){ c=c+t; ++n; }
    else if (t.is_symb_of_sommet(at_neg) && (t._SYMBptr->feuille.type==_INT_ || t._SYMBptr->feuille.type==_ZINT || t._SYMBptr->feuille.type==_FRAC)){ c=c-t._SYMBptr->feuille; ++n; }
    else rest.push_back(t);
  }
  if (n<2)
    return s;
  if (!is_zero(c))
    rest.push_back(c);
  return rest.empty()?zero:join(rest,at_plus);
}
// a function other than + * ^ in g (asin, atan, ln...)
static bool has_func(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    for (unsigned i=0;i<g._VECTptr->size();++i)
      if (has_func((*g._VECTptr)[i]))
        return true;
    return false;
  }
  if (g.type!=_SYMB)
    return false;
  const unary_function_ptr & u=g._SYMBptr->sommet;
  return !(u==at_plus || u==at_prod || u==at_pow || u==at_neg || u==at_inv) || has_func(g._SYMBptr->feuille);
}
// a power of a sum of functions to an exponent of 8 or more in g ((asin(5x)+atan(4-x))^26), or of
// any sum to an exponent over 40 ((2x+1)^2027, worksheet B): ratnormal expands it into hundreds of
// terms, bigger than g in the end (the calculator ran out of memory and quit). A polynomial's lower
// power stays ratnormal's: the derivative of (4x+1)^3/(x^2-x)^6 was left as a polynomial of degree
// 14 over (x^2-x)^12
static bool big_power(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    for (unsigned i=0;i<g._VECTptr->size();++i)
      if (big_power((*g._VECTptr)[i]))
        return true;
    return false;
  }
  if (g.type!=_SYMB)
    return false;
  const gen & f=g._SYMBptr->feuille;
  if (isv(g,at_pow,2) && f[1].type==_INT_ && (f[1].val>=8 || f[1].val<=-8) && f[0].is_symb_of_sommet(at_plus) && (has_func(f[0]) || f[1].val>40 || f[1].val<-40))
    return true;
  return big_power(f);
}
static __attribute__((noinline)) giac::gen auto_simplify(const giac::gen & g){
  using namespace giac;
  if ((g.type!=_SYMB && g.type!=_VECT) || is_undef(g) || taille(g,100)>=100)
    return g;
  if (g.type==_SYMB && g._SYMBptr->sommet==at_program)
    return g;
  if (!simplify_candidate(g))
    return g;
  const gen kf=keep_factored(g);
  if (!is_undef(kf))
    return kf;
  if (big_power(g))
    return g;
  // giac's simplify took 5.8 s of the 6.4 s of d/dx sin(x)/x (on any small trig answer): trig
  // answers now get ratnormal and the cheap sin^2+cos^2=1 rewrite below
  const bool trig=false;
  focus_phase=100; // (the phases of these steps, for tools/emu: 100-109 here, 110-116 in answer_after)
  gen s=combine_numbers(ratn(g));
  trace_step("ratnormal",s);
  if (!trig && g.type==_SYMB && !poly_like(s) && radicals(s)>=0){ // factored denominator: 1/(x+1)^2, not 1/(x^2+2x+1)
    focus_phase=101;
    gen n,d;
    num_den(s,n,d);
    if (d.type==_SYMB){ // (not sqrfree: giac's drops a factor without the main variable, x*ln(x)^2 was x)
      const gen f=_factor(d,contextptr);
      if (!bad(f))
        s=is_one(n)?symb_inv(f):symb_prod(n,symb_inv(f));
    }
  }
  trace_step("factored denominator",s);
  if (bad(s) || taille(s,1000)>taille(g,1000)) // not if bigger: pi*(x+1) stays;
    s=g;                                                                // same size: 3*x^2*e^(3x), not x^2*3*e^(3x)
  focus_phase=107;
  if (!trig && !xcas::has_radical(g) && (trig_power(g) || trig_power(s))){ // (s: cos(x)*cos(x) is cos(x)^2)
    // trig of a variable: in sin and cos, with sin^2+cos^2=1 (cheap, unlike simplify):
    // d/dx ln(sec(x)+tan(x)) is 1/cos(x), not (1+tan(x)^2+sin(x)/cos(x)^2)/(1/cos(x)+tan(x))
    bool var=false;
    const vecteur ids=lidnt(g);
    for (unsigned k=0;k<ids.size();++k)
      if (!(ids[k]==cst_pi))
        var=true;
    if (var){
      focus_phase=102;
      const gen sc=_tan2sincos(g,contextptr);
      for (int k=0;k<3;++k){ // (k=2 trig combined: cos(2x) for the derivative of sin(x)cos(x))
        focus_phase=103+k;
        const gen t=k==2?_tlin(g,contextptr):ratn(k?_trigcos(sc,contextptr):_trigsin(sc,contextptr));
        if (!bad(t) && taille(t,1000)<taille(s,1000))
          s=t;
      }
    }
  }
  focus_phase=108;
  if (!trig && xcas::has_radical(s) && !lidnt(s).empty()){ // a trig substitution: normal gives
    focus_phase=106;
    const gen n=safe_normal(s);                           // -sqrt(4-x^2)/(4*x) for
    if (!bad(n) && taille(n,1000)<taille(s,1000)) // (x^2+2*sqrt(4-x^2)-4)/(4*(sqrt(4-x^2)-2)*x)
      s=n;
    trace_step("normal",n);
  }
  focus_phase=109;
  if (!trig && xcas::has_radical(s)){ // after a u-substitution: (p/u)*u^(3/2), not p*sqrt(u)
    const gen m=xcas::merge_sqrt(s,contextptr);
    if (!(m==s))
      return m;
  }
  return s;
}

namespace giac { // (kintg.cc's)
  extern vecteur int_failed;
  bool trig_residue(const gen & e,const gen & x,const context * contextptr);
  gen _sqrfree(const gen & args,const context * contextptr);
}
// + - * / powers and roots of numbers and letters, integrals
static bool algebraic(const giac::gen & e){
  using namespace giac;
  if (e.type==_VECT){
    for (const_iterateur it=e._VECTptr->begin();it!=e._VECTptr->end();++it)
      if (!algebraic(*it))
        return false;
    return true;
  }
  if (e.type!=_SYMB)
    return true;
  const unary_function_ptr & u=e._SYMBptr->sommet;
  return (u==at_plus || u==at_prod || u==at_neg || u==at_inv || u==at_pow || u==at_sqrt || u==at_division || u==at_binary_minus
          || u==at_integrate || u==at_int) && algebraic(e._SYMBptr->feuille);
}

// A definite integral over constant bounds whose integrand holds a square root (or another
// fractional power) of something that is not a polynomial of degree <= 2 in the variable almost
// never has an elementary antiderivative: giac then searches until memory runs out (exam day:
// sqrt(1+sin(x)^4*cos(x)^6) from 0 to 2 left the calculator dead; the ellipse perimeter took
// 80 s and exited). Those are integrated numerically: their bounds are made decimal, which makes
// giac integrate numerically. sqrt(1+16x^2) or sqrt(9-x^2) stay exact. KhiCAS cannot stop giac
// on a timer instead (see auto_simplify).
// a radicand (evaluated) of degree <= 2 in x: its third derivative is 0
static bool quadratic_radicand(const giac::gen & b,const giac::gen & x){
  using namespace giac;
  { // not if its third difference is far from 0: no derivatives (a quarter of an arc length's time)
    double d=0,m=0;
    int k=0;
    for (;k<4;++k){
      const gen y=evalf(subst(b,x,gen(0.6+0.5*k),false,contextptr),1,contextptr);
      if (y.type!=_DOUBLE_)
        break;
      const double c=k==0?-1:k==1?3:k==2?-3:1;
      d+=c*y._DOUBLE_val;
      m+=fabs(c*y._DOUBLE_val);
    }
    if (k==4 && fabs(d)>(algebraic(b)?1e-3:2e-4)*m) // (7-digit floats; false for a nan)
      return false;
  }
  const gen d3=ratnormal(derive(derive(derive(b,x,contextptr),x,contextptr),x,contextptr),contextptr);
  if (is_zero(d3))
    return true;
  const gen v1=evalf(subst(d3,x,gen(0.618),false,contextptr),1,contextptr),v2=evalf(subst(d3,x,gen(1.414),false,contextptr),1,contextptr);
  return v1.type==_DOUBLE_ && v2.type==_DOUBLE_ && v1._DOUBLE_val*v1._DOUBLE_val<1e-10 && v2._DOUBLE_val*v2._DOUBLE_val<1e-10;
}
// what stays under the square root of f (factored): the product of its factors of odd power
// (c*p^2*q/r^4: q)
static void odd_factors(const giac::gen & f,const giac::gen & x,giac::gen & rest){
  using namespace giac;
  if (free_of(f,x))
    return;
  if (f.type==_SYMB){
    const gen & a=f._SYMBptr->feuille;
    if (f._SYMBptr->sommet==at_prod && a.type==_VECT){
      for (const_iterateur it=a._VECTptr->begin();it!=a._VECTptr->end();++it)
        odd_factors(*it,x,rest);
      return;
    }
    if (f._SYMBptr->sommet==at_inv || f._SYMBptr->sommet==at_neg){
      odd_factors(a,x,rest);
      return;
    }
    if (f._SYMBptr->sommet==at_pow && a.type==_VECT && a._VECTptr->size()==2 && a._VECTptr->back().type==_INT_){
      if (a._VECTptr->back().val%2)
        rest=rest*a._VECTptr->front();
      return;
    }
  }
  rest=rest*f;
}
static bool hard_radicand(const giac::gen & f,const giac::gen & x){
  using namespace giac;
  if (f.type!=_SYMB)
    return false;
  const gen & a=f._SYMBptr->feuille;
  gen base;
  bool frac=false;
  if (f._SYMBptr->sommet==at_sqrt){
    base=a;
    frac=true;
  }
  else if (f._SYMBptr->sommet==at_pow && a.type==_VECT && a._VECTptr->size()==2){
    const gen & e=a._VECTptr->back();
    frac=e.type==_FRAC || (e.type==_SYMB && e._SYMBptr->sommet==at_division);
    base=a._VECTptr->front();
  }
  if (frac && !free_of(base,x)){
    // evaluated first: derive leaves the parsed 1-(x^2) as diff(1-(x^2),x,3), and keeps
    // (3/2*sqrt(x))^2 unsimplified, so sqrt(1-x^2) and arc lengths went numeric (2026-10-06).
    // Factored, textbook arc lengths are easy too: 4t^2+9t^4 = t^2(9t^2+4), perfect squares.
    const gen b=eval(base,1,contextptr);
    if (!quadratic_radicand(b,x)){
      gen rest=1;
      odd_factors(_sqrfree(normal(b,contextptr),contextptr),x,rest); // (only the powers' parity: _factor took 9 s on sin(x)^4*cos(x)^6+1)
      if (!quadratic_radicand(rest,x))
        return true;
    }
  }
  if (a.type==_VECT){
    for (const_iterateur it=a._VECTptr->begin();it!=a._VECTptr->end();++it)
      if (hard_radicand(*it,x))
        return true;
    return false;
  }
  return hard_radicand(a,x);
}
// The textbook antiderivatives of sec, csc, their squares and cubes, tan^2 and cot^2 (of a linear
// u = a*x+b): giac took 18-34 s on the calculator for them and answered ln(|sin(x)+1/sin(x)+2|)/4-...
// for sec(x). Returns 0 for anything else (tan, cot: trig_powers).
static giac::gen table_integral(const giac::gen & g); // (below: table0, then trig_powers)
// the tables' formulas are in radians. In Degrees the argument u is u*pi/180 of them: the angle's
// derivative times pi/180 (over divides by it: 180*tan(x)/pi), and an atan of theirs is in degrees
static __attribute__((noinline)) giac::gen rad_unit(){ return giac::angle_radian(contextptr)?giac::plus_one:evl(giac::cst_pi/180); }
// r/q as textbooks write it: csc(x/2)^2 -2*cot(x/2), csc(x/2)^3 without /2, tan(-x)^2 -tan(-x)-x
static __attribute__((noinline)) giac::gen over(giac::gen r,giac::gen q){
  using namespace giac;
  bool ng=r.is_symb_of_sommet(at_neg);
  if (ng)
    r=r._SYMBptr->feuille;
  const bool deg=!angle_radian(contextptr);
  if (deg)
    q=q/180;
  if (q.type==_FRAC){
    r=spr(q._FRACptr->den,r);
    q=q._FRACptr->num;
  }
  if (q.type==_INT_ && q.val<0){
    q=-q;
    ng=!ng;
  }
  if (deg)
    q=q*cst_pi;
  if (!is_one(q))
    r=sym2(at_division,r,q);
  return ng?sym1(at_neg,r):r;
}
// 4 times the integral of 2s^2/(s^4+1) (inv: of 2/(s^4+1)) in s, t = s^2: with s = sqrt(tan(x)), 4 times that of s (of 1/s) in x
giac::gen sqtan4(const giac::gen & s,const giac::gen & t,bool inv){
  using namespace giac;
  const gen F=gen(inv?
                  "2*sqrt(2)*atan(sqrt(2)*s__n+1)+2*sqrt(2)*atan(sqrt(2)*s__n+-1)+-(sqrt(2)*ln(-(sqrt(2)*s__n)+t__n+1))+sqrt(2)*ln(sqrt(2)*s__n+t__n+1)":
                  "2*sqrt(2)*atan(sqrt(2)*s__n+1)+2*sqrt(2)*atan(sqrt(2)*s__n+-1)+sqrt(2)*ln(-(sqrt(2)*s__n)+t__n+1)+-(sqrt(2)*ln(sqrt(2)*s__n+t__n+1))",contextptr);
  return quotesubst(quotesubst(F,gen("s__n",contextptr),s,contextptr),gen("t__n",contextptr),t,contextptr);
}
// in degree mode, every arctangent in g back to radians (over multiplies the whole by 180/pi)
giac::gen atan_radians(const giac::gen & g){
  using namespace giac;
  if (angle_radian(contextptr)) return g;
  if (g.type==_VECT){ vecteur v=*g._VECTptr; for (unsigned i=0;i<v.size();++i) v[i]=atan_radians(v[i]); return gen(v,g.subtype); }
  if (g.type!=_SYMB) return g;
  if (g.is_symb_of_sommet(at_atan)) return symb_prod(rad_unit(),g);
  return symbolic(g._SYMBptr->sommet,atan_radians(g._SYMBptr->feuille));
}
static giac::gen table0(const giac::gen & g){
  using namespace giac;
  if (!(g.is_symb_of_sommet(at_integrate) || g.is_symb_of_sommet(at_int)) || g._SYMBptr->feuille.type!=_VECT || g._SYMBptr->feuille._VECTptr->size()!=2)
    return 0;
  const gen & x=(*g._SYMBptr->feuille._VECTptr)[1];
  if (x.type!=_IDNT)
    return 0;
  const gen & f0=(*g._SYMBptr->feuille._VECTptr)[0];
  if (f0.is_symb_of_sommet(at_neg)){ // -cot(x): -ln|sin(x)| (by parts of x*csc(x)^2)
    const gen r=table_integral(sym2(at_integrate,f0._SYMBptr->feuille,x));
    return is_zero(r)?r:sym1(at_neg,r);
  }
  if (isv(f0,at_prod,0)){ // 3*sec(x)^2, 2*tan(x)
    gen c=1,t=1;
    const vecteur & w=*f0._SYMBptr->feuille._VECTptr;
    for (unsigned i=0;i<w.size();++i)
      (free_of(w[i],x)?c:t)=(free_of(w[i],x)?c:t)*w[i];
    if (!is_one(c) && !free_of(t,x)){
      const gen r=table_integral(sym2(at_integrate,t,x));
      return is_zero(r)?r:spr(c,r);
    }
  }
  // sqrt(tan(u)), 1/sqrt(tan(u)) (s = sqrt(tan(u)): 2s^2/(s^4+1), 2/(s^4+1)): giac's own answer, 24 s on the calculator
  if (has_op(f0,*at_tan)){
    gen e=evl(f0);
    const bool i=e.is_symb_of_sommet(at_inv);
    if (i)
      e=e._SYMBptr->feuille;
    if (isv(e,at_pow,2) && e._SYMBptr->feuille._VECTptr->front().is_symb_of_sommet(at_tan)){
      const vecteur & w=*e._SYMBptr->feuille._VECTptr;
      const gen k=2*w[1],& u=w[0]._SYMBptr->feuille,a=dv(u,x);
      if ((is_one(k) || is_minus_one(k)) && !is_zero(a) && free_of(a,x)){
        const gen F=sqtan4(symbolic(at_sqrt,w[0]),w[0],is_one(k)==i);
        return over(atan_radians(F),4*a);
      }
    }
  }
  // f = cos(u)^-n or sin(u)^-n, however written: sec(u)^3, 1/cos(u)^3, (1/cos(u))^3, cos(u)^-3;
  // tan(u)^2 = sec(u)^2-1, cot(u)^2 = csc(u)^2-1: tan(u)/a-x, -cot(u)/a-x (giac gave
  // 2*(tan(x/2)/4-1/(4*tan(x/2))-x/2) for cot(x)^2)
  // (the typed form first: cot(x)^2 is (cos(x)/sin(x))^2 evaluated, 1/cos(x)^3 only evaluated)
  gen d;
  int n,sq;
  for (int p=0;;++p){
    d=p?evl(f0):f0;
    n=1;
    sq=0;
    for (int k=0;k<4;++k){
      if (d.is_symb_of_sommet(at_inv)){
        n=-n;
        d=d._SYMBptr->feuille;
      }
      else if (d.is_symb_of_sommet(at_sec) || d.is_symb_of_sommet(at_csc) || ((d.is_symb_of_sommet(at_tan) || d.is_symb_of_sommet(at_cot)) && ++sq)){
        n=-n;
        d=symbolic(d.is_symb_of_sommet(at_sec) || d.is_symb_of_sommet(at_tan)?at_cos:at_sin,d._SYMBptr->feuille);
      }
      else if (isv(d,at_pow,2)
               && d._SYMBptr->feuille._VECTptr->back().type==_INT_){
        n*=d._SYMBptr->feuille._VECTptr->back().val;
        d=d._SYMBptr->feuille._VECTptr->front();
      }
      else
        break;
    }
    if ((n==-1 || n==-2 || n==-3) && (!sq || n==-2) && sq<2)
      break;
    if (p)
      return 0;
  }
  n=-n;
  const bool c=d.is_symb_of_sommet(at_cos);
  if (!c && !d.is_symb_of_sommet(at_sin))
    return 0;
  const gen u=d._SYMBptr->feuille,a=dv(evl(u),x);
  if (is_zero(a) || !free_of(a,x))
    return 0;
  // ln|sec(u)+tan(u)|, ln|csc(u)-cot(u)|; cubes: (sec(u)*tan(u)+ln|sec(u)+tan(u)|)/2,
  // (-csc(u)*cot(u)+ln|csc(u)-cot(u)|)/2; divided by a: sec(3x) /3, sec(x/2) 2*...
  // squares: tan(u), -cot(u) (giac: -2/(2*tan(x)) for csc(x)^2). Parsed: as trees they took KBs.
  static const char * const T[]={"ln(abs(sec(u)+tan(u)))","tan(u)","sec(u)*tan(u)+ln(abs(sec(u)+tan(u)))",
                                 "ln(abs(csc(u)+-cot(u)))","-cot(u)","-(csc(u)*cot(u))+ln(abs(csc(u)+-cot(u)))"};
  gen r=quotesubst(gen(T[c?n-1:n+2],contextptr),gen("u",contextptr),u,contextptr),q=(n==3?2:1)*a;
  r=over(r,q); // (q = 2a for the cubes)
  return sq?spl(r,sym1(at_neg,x)):r;
}

// sin^m(v)cos^n(v), tan, sec, csc and cot written as those (tan^3*sec^10 is sin^3*cos^-13), v=a*x+b,
// by the textbook substitutions: tan(v) for a power of sec (cot(v) for csc), sin(v) for an odd
// power of cos, cos(v) for an odd power of sin: a polynomial or rational function of t integrated,
// t put back unevaluated (sin(3x)^8cos(3x)^5: sin^9/27-2sin^11/33+sin^13/39). giac went through
// tan(x/2): tan(6x)^3*sec(6x)^10 over 90 s on the calculator, sin(3x)^8*cos(3x)^5 39 s. A sum (or a
// product with one): term by term. 0 if not such a product.
// h^e into c*sin(v)^m*cos(v)^n (products, powers, 1/... and - in any nesting: giac's expand gave
// (1/sin(x/2))^4/sin(x/2)^2); false if h has another function of x, or two arguments
static bool trig_factor(const giac::gen & h,int e,const giac::gen & x,giac::gen & c,giac::gen & v,int & m,int & n){
  using namespace giac;
  static const unary_function_ptr * const fs[]={at_sin,at_cos,at_tan,at_sec,at_csc,at_cot};
  if (free_of(h,x)){
    c=c*pow(h,e,contextptr);
    return true;
  }
  if (h.type!=_SYMB)
    return false;
  const gen & a=h._SYMBptr->feuille;
  if (h._SYMBptr->sommet==at_neg){
    if (e%2)
      c=-c;
    return trig_factor(a,e,x,c,v,m,n);
  }
  if (h._SYMBptr->sommet==at_inv)
    return trig_factor(a,-e,x,c,v,m,n);
  if (h._SYMBptr->sommet==at_prod && a.type==_VECT){
    for (const_iterateur it=a._VECTptr->begin();it!=a._VECTptr->end();++it)
      if (!trig_factor(*it,e,x,c,v,m,n))
        return false;
    return true;
  }
  if (h._SYMBptr->sommet==at_pow && a.type==_VECT && a._VECTptr->size()==2 && a._VECTptr->back().type==_INT_)
    return trig_factor(a._VECTptr->front(),e*a._VECTptr->back().val,x,c,v,m,n);
  int k=0;
  while (k<6 && h._SYMBptr->sommet!=fs[k])
    ++k;
  if (k==6 || (!is_zero(v) && !(a==v)))
    return false;
  v=a;
  m+=k==0 || k==2?e:k==4 || k==5?-e:0; // sin^m cos^n
  n+=k==1 || k==5?e:k==2 || k==3?-e:0;
  return true;
}
static giac::gen trig_powers(const giac::gen & f0,const giac::gen & x,int depth=0){
  using namespace giac;
  gen f=f0;
  if (f.is_symb_of_sommet(at_prod) && depth==0 && f._SYMBptr->feuille.type==_VECT)
    for (const_iterateur it=f._SYMBptr->feuille._VECTptr->begin();it!=f._SYMBptr->feuille._VECTptr->end();++it)
      if (it->is_symb_of_sommet(at_plus) || it->is_symb_of_sommet(at_binary_minus)){
        f=expand(f,contextptr); // csc(x/2)cot(x/2)(csc(x/2)^6+3csc(x/2)^4-8csc(x/2))
        break;
      }
  if (isv(f,at_plus,0) && depth<2){
    gen r=0;
    for (const_iterateur it=f._SYMBptr->feuille._VECTptr->begin();it!=f._SYMBptr->feuille._VECTptr->end();++it){
      const gen t=trig_powers(*it,x,2);
      if (is_zero(t))
        return 0;
      r=r+t;
    }
    return r;
  }
  gen c=1,v=0;
  int m=0,n=0;
  if (!trig_factor(f,1,x,c,v,m,n))
    return 0;
  const gen a=dv(evl(v),x); // (evaluated: the parsed x/3 gave none)
  if (is_zero(v) || is_zero(a) || !free_of(a,x))
    return 0;
  // the substitution t: tan(v) for tan^m sec^k (m>=0, k=-(m+n)>=2 even), cot(v) for cot^n csc^k,
  // sin(v) for an odd power of cos, cos(v) for an odd power of sin: first the one that leaves a
  // polynomial, the smaller (sin(x)cos(x)^3: -cos^4/4; tan^3: sec^2/2+ln|cos|) (x stands for t)
  const int k=-(m+n),r=k>=2 && k%2==0 && (m>=0 || n>=0)?(m>=0?0:1):n%2 && n>=1 && (!(m%2 && m>=1) || n<=m)?2:m%2 && m>=1?3:n%2?2:m%2?3:4;
  if (r==4)
    return 0;
  // the integrand in t: t^e*(1+w*t^2)^j, times cf (- for cot and cos)
  const int e=r==0 || r==2?m:n,j=r<2?k/2-1:r==2?(n-1)/2:(m-1)/2,w=r<2?1:-1;
  // a polynomial: its binomial terms integrated one by one, in ascending powers as textbooks
  // write them (sin(x)-2sin(x)^3/3+sin(x)^5/5; giac gave one fraction); a rational function
  // (j<0, tan(x)^2*sec(x)): giac's antiderivative of it
  const gen cf=(r==1 || r==3?-c:c)/a;
  vecteur F;
  for (int i=0,b=1;i<=(j<0?0:j);b=b*(j-i)/(i+1),++i)
    F.push_back(ap2(_integrate,j<0?cf*pow(x,e,contextptr)*pow(1+w*x*x,j,contextptr):cf*(w<0 && i%2?-b:b)*pow(x,e+2*i,contextptr),x));
  const gen G=join(F,at_plus);
  if (contains(G,at_integrate) || is_undef(G))
    return 0;
  const gen H=quotesubst(G,x,symbolic(r==0?at_tan:r==1?at_cot:r==2?at_sin:at_cos,v),contextptr);
  return angle_radian(contextptr)?H:ratn(H/rad_unit());
}

static giac::gen usub(const giac::gen & F,const giac::gen & x); // (below)
static __attribute__((noinline)) bool real_of(const giac::gen & g,double & d){
  const giac::gen f=evf(g);
  if (f.type!=giac::_DOUBLE_) return false;
  d=f._DOUBLE_val;
  return true;
}
static giac::gen linsub(const giac::gen & f,const giac::gen & x);
// f at x=v in decimals; false if not a real number (a pole: NaN)
static __attribute__((noinline)) bool at(const giac::gen & f,const giac::gen & x,double v,double & y){
  const giac::gen e=evalf(subst(f,x,giac::gen(v),false,contextptr),1,contextptr);
  y=e._DOUBLE_val;
  return e.type==giac::_DOUBLE_ && y==y;
}
// (DeltaCE) N/(c(x^4+px^2+q)), deg N < 4, the quartic without real roots (q > 0, p^2 < 4q) and not a
// product of two quadratics over Q: giac factors it with proot at 1e-12, beyond the calculator's
// 32-bit floats (integrate(2/(x^4+5),x): rootof after 85 s, 2/(x^4+5) from 0 to 1 past 90 s). Over the
// reals it is (x^2+tx+s)(x^2-tx+s), s = sqrt(q), t = sqrt(2s-p); with u = sqrt(2s+p) and N's even part
// k2 x^2 + k0 the partial fractions integrate to
//   (k0/s-k2)/(4t) (ln(x^2+tx+s) - ln(x^2-tx+s)) + (k0/s+k2)/(2u) (atan((2x+t)/u) + atan((2x-t)/u)),
// N's odd part (v = x^2) to k3/4 ln(x^4+px^2+q) + (2k1-k3 p)/(2m) atan((2x^2+p)/m), m = sqrt(4q-p^2).
// Only single radicals: x^4+q (t = u = (4q)^(1/4)) or q a square (t, u square roots); giac's normal
// of a radical of radicals took 17 s on the calculator (sqrt(2*sqrt(5))), so nothing is normalized.
// 0: not such a fraction
// biquad's formulas: f with bp bq bs bt bu (p, q, sqrt(q), t, u), b0..b3 (k0..k3), bm bw bL bW ba bb (the
// coefficients below) and bx (x) given the values v; then 1 evaluated, 2 ratnormal (0: as is). Strings, not gen
// arithmetic: each temporary of that cost about 40 bytes on the eZ80 (biquad was 12 KB)
static __attribute__((noinline)) giac::gen bqf(const char * f,const giac::gen * v,int how){
  using namespace giac;
  static const char * const nm[16]={"bp","bq","bs","bt","bu","b0","b1","b2","b3","bm","bw","bL","bW","ba","bb","bx"}; // (literals: an identificateur keeps the pointer)
  vecteur ids,vals;
  for (int i=0;i<16;++i){ ids.push_back(gen(identificateur(nm[i]))); vals.push_back(v[i]); }
  const gen g=subst(gen(f,contextptr),ids,vals,true,contextptr);
  return how==2?ratn(g):how?evl(g):g;
}
// biquad's quick look at f: -1 a power of a sum above 4 (no such fraction, and _numer would expand
// it: 8x(2x+1)^2026, worksheet B, quit the calculator), 1 a denominator, else 0
static int bq_shape(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    int r=0;
    for (unsigned i=0;i<g._VECTptr->size() && r>=0;++i){ const int k=bq_shape((*g._VECTptr)[i]); if (k) r=k; }
    return r;
  }
  if (g.type!=_SYMB) return 0;
  const gen & f=g._SYMBptr->feuille;
  if (g._SYMBptr->sommet==at_inv) return bq_shape(f)<0?-1:1;
  if (isv(g,at_pow,2) && f[1].type==_INT_){
    if ((f[1].val>4 || f[1].val<-4) && f[0].is_symb_of_sommet(at_plus)) return -1;
    if (f[1].val<0) return bq_shape(f[0])<0?-1:1;
  }
  return bq_shape(f);
}
static __attribute__((noinline)) giac::gen biquad(const giac::gen & f,const giac::gen & x){
  using namespace giac;
  if (x.type!=_IDNT || bq_shape(f)!=1) return 0;
  gen n,d;
  num_den(f,n,d);
  const vecteur ld=lidnt(d),ln_=lidnt(n);
  if (ld.size()!=1 || ld[0]!=x || ln_.size()>1 || (ln_.size() && ln_[0]!=x)) return 0;
  const gen cd=ap2(_coeff,d,x),cn=ap2(_coeff,n,x);
  if (cd.type!=_VECT || cd._VECTptr->size()!=5 || cn.type!=_VECT || cn._VECTptr->size()>4) return 0;
  const vecteur & D=*cd._VECTptr,& Nv=*cn._VECTptr;
  if (!is_zero(D[1]) || !is_zero(D[3])) return 0;
  for (unsigned i=0;i<Nv.size();++i)
    if (!free_of(Nv[i],x)) return 0; // (e^x/(x^4+1): not a polynomial over it)
  for (unsigned i=0;i<D.size();++i)
    if (!free_of(D[i],x)) return 0;
  gen V[16]; // bp bq bs bt bu b0 b1 b2 b3 bm bw bL bW ba bb bx
  const gen & c=D[0],& p=V[0]=ratn(D[2]/c),& q=V[1]=ratn(D[4]/c);
  V[15]=x;
  const bool rat=(p.type==_INT_ || p.type==_FRAC) && (q.type==_INT_ || q.type==_FRAC);
  if (!rat || !spos(q) || !spos(bqf("4*bq-bp^2",V,1))) return 0;
  const gen & sq=V[2]=bqf("sqrt(bq)",V,1);
  const bool rs=sq.type==_INT_ || sq.type==_FRAC;
  if (!rs && !is_zero(p)) return 0; // (x^4+2x^2+5: radicals of radicals, as unreadable as giac's)
  const gen & t=V[3]=bqf(rs?"sqrt(2*bs-bp)":"(4*bq)^(1/4)",V,1),& u=V[4]=rs?bqf("sqrt(2*bs+bp)",V,1):t;
  if (rs && (t.type==_INT_ || t.type==_FRAC)) return 0; // (x^4+4: rational factors, giac's own)
  for (unsigned i=0;i<Nv.size();++i) V[5+Nv.size()-1-i]=ratn(Nv[i]/c); // N/c: k3 x^3 + k2 x^2 + k1 x + k0
  // written rationalized, as textbooks do (each coefficient a rational times one radical): with
  // r = (4q)^(1/4) (x^4+q: t = u = r, 1/r^3 = r/(4q)) L = (k0-k2 sqrt(q)) r/(8q), W = (k0+k2 sqrt(q)) r/(4q);
  // with s rational L = (k0-k2 s) t/(4s(2s-p)), W = (k0+k2 s) u/(2s(2s+p)); atan's (2x+t)/u as 2x/u + t/u
  gen r=0;
  if (!is_zero(V[6]) || !is_zero(V[8])) { // the odd part: k3/4 ln(x^4+px^2+q) + w m atan(2m/m2 x^2 + p m/m2)
    V[9]=bqf("sqrt(4*bq-bp^2)",V,1);
    V[10]=bqf("(2*b1-b3*bp)/(2*(4*bq-bp^2))",V,2)*rad_unit();
    V[13]=bqf("2*bm/(4*bq-bp^2)",V,1); V[14]=bqf("bp*bm/(4*bq-bp^2)",V,1);
    r=bqf("b3/4*ln(bx^4+bp*bx^2+bq)+bw*bm*atan(ba*bx^2+bb)",V,1);
  }
  if (is_zero(V[5]) && is_zero(V[7])) return r; // (an odd N: v = x^2 alone)
  V[11]=bqf(rs?"(b0-b2*bs)/(4*bs*(2*bs-bp))":"(b0-b2*bs)*ratnormal(1/(8*bq))",V,rs?2:1)*t;
  V[12]=bqf(rs?"(b0+b2*bs)/(2*bs*(2*bs+bp))":"(b0+b2*bs)*ratnormal(1/(4*bq))",V,rs?2:1)*u*rad_unit();
  // 2/u and t/u rationalized when u^2 = 2s+p is rational (2/sqrt(2): sqrt(2); sqrt(5)/sqrt(7): sqrt(35)/7)
  // (t u = sqrt(4q-p^2): one radical; t = u: 1)
  V[13]=bqf(rs?"2*bu/(2*bs+bp)":"2/bu",V,1);
  V[14]=t==u?plus_one:bqf("sqrt(4*bq-bp^2)/(2*bs+bp)",V,1);
  V[9]=r; // (the odd part first, as written)
  return bqf("bm+bL*ln(bx^2+bt*bx+bs)-bL*ln(bx^2-bt*bx+bs)+bW*atan(ba*bx+bb)+bW*atan(ba*bx-bb)",V,1);
}

// F'=f at a few x (where f is real)
static __attribute__((noinline)) bool derives(const giac::gen & F,const giac::gen & f,const giac::gen & x){
  const giac::gen d=dv(F,x);
  int n=0;
  for (int i=0;i<8 && n<4;++i){
    double a,b;
    if (!at(f,x,0.31+0.77*i,a) || !at(d,x,0.31+0.77*i,b) || fabs(a)>1e3) continue;
    if (fabs(a-b)>1e-3*(1+fabs(a))) return false;
    ++n;
  }
  return n>2;
}
// f a fraction in cos(u) alone, u=a x+b, its denominator's factors c-r different and one |r|>1: each part by itself, dx/(r-cos x) as
// (x+2atan(sin x/(r+s-cos x)))/s, s=sqrt(r^2-1), without a jump. giac: 1/(cos(x)*(cos(x)-2)) 0..1 took 47 s on the calculator
static __attribute__((noinline)) giac::gen cos_split(const giac::gen & f,const giac::gen & x,bool one=false){ // one: a single factor too (else 1/(2+cos(x)) by tan(x/2), as in books)
  using namespace giac;
  const vecteur cs=lop(f,at_cos);
  if (cs.size()!=1 || !angle_radian(contextptr)) return 0;
  const gen u=cs[0]._SYMBptr->feuille,a=dv(u,x),t(identificateur("t__"));
  if (is_zero(a) || !free_of(a,x)) return 0;
  const gen h=ratn(sbs(f,cs[0],t));
  if (!free_of(h,x) || lvar(h).size()!=1) return 0;
  const gen p=_partfrac(makesequence(h,t),contextptr);
  const vecteur w=isv(p,at_plus,0)?*p._SYMBptr->feuille._VECTptr:vecteur(1,p);
  if (w.size()<2 && !one) return 0;
  gen F=0;
  bool big=false;
  for (const_iterateur it=w.begin();it!=w.end();++it){
    if (free_of(*it,t)){ F=F+(*it)*u; continue; }
    const gen q=ratn(inv(*it,contextptr)),k=dv(q,t);
    double r0;
    if (!free_of(k,t) || is_zero(k)) return 0;
    const gen r=ratn(t-q/k);
    if (!real_of(r,r0)) return 0;
    if (is_zero(r)) F=F+table_integral(sym2(at_integrate,symb_inv(symb_cos(t)),t))/k;
    else if (fabs(r0)<1.0001) return 0;
    else {
      const bool n=r0<0; // (dx/(cos x-r), r<-1: -dx/(-r-cos(x+pi)))
      const gen R=n?-r:r,s=_simplify(symbolic(at_sqrt,ratn(r*r-1)),contextptr),co=n?symb_neg(symb_cos(t)):gen(symb_cos(t)),si=n?symb_neg(symb_sin(t)):gen(symb_sin(t));
      F=F+(n?1:-1)*(t+2*symb_atan(si/(evl(R+s)-co)))/(k*s);
      big=true;
    }
  }
  if (!big) return 0;
  F=evl(sbs(F,t,u)/a);
  return derives(F,f,x)?F:gen(0);
}
// f a product of sin, cos, tan of several angles n X+b (X=w x, n whole), one below the bar at least, its zeros there of order 1 to 5:
// f = the sum of r cot(X-p) (period pi) or r/sin(X-p), of r/sin(X-p)^2 or r cot(X-p)/sin(X-p), r cos/sin^3 or r/sin^3, r/sin^4, r cos/sin^5, and what is left at infinity, a cos(d X+q). giac's fraction in tan(x/2)
// has degree 8 and more: sec(4x+3)*tan(x-1) did not end
struct angle_factor { giac::gen n,b; bool c; int e; };
static __attribute__((noinline)) giac::gen many_angles(const giac::gen & f,const giac::gen & x,giac::gen * sum=0){ // *sum: f as that sum (the steps)
  using namespace giac;
  if (!angle_radian(contextptr) || !(contains(f,at_cos) || contains(f,at_sin) || contains(f,at_tan))) return 0;
  std::vector<angle_factor> v;
  vecteur todo(1,f),es(1,1);
  gen k=1,w=0;
  bool den=false,shift=false,two=false;
  while (!todo.empty()){
    const gen g=todo.back(),e=es.back();
    todo.pop_back(); es.pop_back();
    if (free_of(g,x)){ k=k*pow(g,e,contextptr); continue; }
    if (g.type!=_SYMB) return 0;
    const gen & a=g._SYMBptr->feuille;
    if (g.is_symb_of_sommet(at_neg)){ k=-k; todo.push_back(a); es.push_back(e); }
    else if (g.is_symb_of_sommet(at_inv)){ todo.push_back(a); es.push_back(-e); }
    else if (isv(g,at_prod,0)) for (const_iterateur it=a._VECTptr->begin();it!=a._VECTptr->end();++it){ todo.push_back(*it); es.push_back(e); }
    else if (isv(g,at_division,2)){ todo.push_back(a[0]); es.push_back(e); todo.push_back(a[1]); es.push_back(-e); }
    else if (isv(g,at_pow,2) && a[1].type==_INT_){ todo.push_back(a[0]); es.push_back(e*a[1]); }
    else if (g.is_symb_of_sommet(at_sin) || g.is_symb_of_sommet(at_cos) || g.is_symb_of_sommet(at_tan)){
      if (e.type!=_INT_ || abs(e.val)>4 || v.size()>5) return 0;
      const gen n=dv(a,x),b=ratn(a-n*x);
      double y;
      if ((n.type!=_INT_ && n.type!=_FRAC) || is_zero(n) || !free_of(b,x) || !real_of(b,y)) return 0;
      w=_gcd(makesequence(w,n),contextptr);
      shift=shift || !is_zero(b);
      two=two || (!v.empty() && !(n==v[0].n && b==v[0].b));
      angle_factor h={n,b,g.is_symb_of_sommet(at_cos),e.val};
      if (!g.is_symb_of_sommet(at_tan)) v.push_back(h);
      else { h.c=false; v.push_back(h); h.c=true; h.e=-e.val; v.push_back(h); }
    }
    else return 0;
  }
  if (!(two || shift) || is_zero(w)) return 0; // (tan(3x+1)^2 too: giac finds nothing)
  int d=0,most=0,poles=0;
  bool odd=false;
  gen ph=0; // (at i infinity each sin is e^(-i u)/(-2i), each cos e^(-i u)/2)
  for (unsigned i=0;i<v.size();++i){
    angle_factor & h=v[i];
    gen m=ratn(h.n/w);
    if (is_strictly_positive(-m,contextptr)){ m=-m; h.b=-h.b; if (!h.c && (h.e&1)) k=-k; }
    if (m.type!=_INT_ || m.val>12) return 0;
    h.n=m; d+=m.val*h.e; ph=ph+h.e*(h.b-(h.c?gen(0):cst_pi/2)); odd=odd!=bool(m.val*h.e&1);
    if (m.val>most) most=m.val;
    if (h.e<0){ den=true; poles+=m.val; }
  }
  if (!den || poles>12 || d>12) return 0;
  const gen X=w*x;
  gen F=0,P=0;
  if (d>=0){ // (each factor over its first term is 1+-e^(-2i u): multiplied out down to the constant)
    int s=0;
    std::vector<int> fr(1,d),co(1,1);
    vecteur q(1,ph);
    for (unsigned i=0;i<v.size();++i){
      s+=v[i].e;
      const unsigned was=fr.size();
      for (unsigned j=0;j<was;++j){
        int c=co[j];
        for (int m=1;fr[j]-2*m*v[i].n.val>=0;++m){
          c=c*(v[i].e-m+1)/m*(v[i].c?1:-1); // (the binomial coefficients of (1+-z)^e)
          if (!c || fr.size()>40) break;
          fr.push_back(fr[j]-2*m*v[i].n.val); co.push_back(c); q.push_back(q[j]-2*m*v[i].b);
        }
      }
    }
    const gen A=k*pow(gen(2),1-s,contextptr);
    for (unsigned j=0;j<fr.size();++j){ // (sin(4x-pi): -sin(4x); then the same angles together)
      const gen T(identificateur("t__")),c=dv(sbs(ratn(q[j]),cst_pi,T),T);
      const gen n=_floor(c+gen(1)/2,contextptr);
      if (n.type==_INT_){ q[j]=ratn(q[j]-n*cst_pi); if (n.val&1) co[j]=-co[j]; }
      for (unsigned l=0;l<j;++l) if (fr[l]==fr[j] && q[l]==q[j]){ co[l]+=co[j]; co[j]=0; }
    }
    for (unsigned j=0;j<fr.size();++j) if (co[j]){
      const gen T(identificateur("t__"));
      const bool sn=fr[j] && dv(sbs(ratn(q[j]),cst_pi,T),T)==gen(-1)/2; // (cos(u-pi/2) is sin(u))
      const gen u=fr[j]*X+ratn(sn?q[j]+cst_pi/2:q[j]),c=ratn(fr[j]?A*co[j]:A*co[j]/2*evl(symb_cos(u-fr[j]*X)));
      F=F+(!fr[j]?c*X:sn?-ratn(c/fr[j])*symb_cos(u):ratn(c/fr[j])*symb_sin(u));
      if (sum) P=P+(!fr[j]?c:c*(sn?symb_sin(u):symb_cos(u)));
    }
  }
  for (unsigned i=0;i<v.size();++i) if (v[i].e<0) for (int j=0;j<v[i].n.val;++j){ // f near X=p: r/u^o (1+s u+(s^2+w2)/2 u^2)
    const gen p=ratn(((v[i].c?cst_pi/2:gen(0))+j*cst_pi-v[i].b)/v[i].n);
    gen r=k,s=0,w2=0,w3=0,w4=0; // (w2, w3, w4: the second to fourth derivative of ln, without its pole)
    int o=0;
    bool seen=false;
    for (unsigned l=0;l<v.size() && !seen;++l){
      const gen u=ratn(v[l].n*p+v[l].b),q=evl(v[l].c?symb_cos(u):symb_sin(u)),q1=evl(v[l].c?-symb_sin(u):symb_cos(u));
      double y;
      if (!real_of(q,y)) return 0;
      if (fabs(y)<1e-5){ seen=l<i && v[l].e<0; o-=v[l].e; r=r*pow(v[l].n*q1,v[l].e,contextptr); w2=w2-v[l].e*v[l].n*v[l].n/3; w4=w4-2*v[l].e*pow(v[l].n,4,contextptr)/15; continue; }
      const auto d4=[&](const gen & y){ return v[l].e*pow(v[l].n,4,contextptr)*(4/pow(y,2,contextptr)-6/pow(y,4,contextptr)); };
      w4=w4+d4(q);
      w2=w2-v[l].e*pow(v[l].n/q,2,contextptr);
      w3=w3+2*v[l].e*pow(v[l].n/q,3,contextptr)*q1;
      s=s+v[l].e*v[l].n*q1/q;
      const gen T=evl(symb_tan(u));
      const bool tn=!(contains(T,at_tan) && !free_of(T,cst_pi)) && l+1<v.size() && !v[l].c && v[l+1].c && v[l].e==-v[l+1].e && v[l].n==v[l+1].n && v[l].b==v[l+1].b
        && real_of(evl(symb_cos(u)),y) && fabs(y)>1e-5; // (a tan as one)
      if (tn){ s=s+v[l].e*v[l].n*T; ++l; w3=w3-2*v[l].e*pow(v[l].n/evl(symb_cos(u)),3,contextptr)*evl(-symb_sin(u)); w2=w2-v[l].e*pow(v[l].n/evl(symb_cos(u)),2,contextptr); w4=w4+d4(evl(symb_cos(u))); }
      r=r*pow(tn?T:q,v[l-tn].e,contextptr);
    }
    if (seen || o<1) continue;
    if (o>(odd?3:5)) return 0;
    const bool c1=(is_one(v[i].n) && v[i].c) || p==cst_pi/2;
    const gen u=ratn(X-p),z=ratn(u+cst_pi/2),sc=symbolic(c1?at_sec:at_csc,c1?z:u),ct=c1?symb_tan(z):symbolic(at_cot,u),tr=c1?symb_cos(z):symb_sin(u),tn=c1?symb_tan(z):symb_inv(symb_tan(u)); // (tr, tn: 1/sc and ct in the antiderivative: checked by dv, which has no sec, cot)
    r=ratn(evl(r));
    s=ratn(evl(s));
    { const gen q=evl(r); if (q.type==_INT_ || q.type==_FRAC) r=q; } // (-4/(3*3); not 1/(5*tan(2)): 1/(5*tan(2)*ln(...)) was printed)
    gen A[6]; // (A[m]: of 1/u^m, then of the function that is 1/u^m there)
    A[o]=r;
    if (o>1) A[o-1]=r*s;
    if (o>2) A[o-2]=r*(s*s+w2)/2;
    if (o>3) A[o-3]=r*(s*s*s+3*s*w2+w3)/6;
    if (o==4) A[2]=A[2]-2*r/3; // (1/sin^4: 1/u^4+2/(3u^2))
    if (o==5){ A[1]=r*(s*s*s*s+6*s*s*w2+3*w2*w2+4*s*w3+w4)/24; A[3]=A[3]-r/3; A[2]=A[2]-2*A[4]/3; } // (cos/sin^5: 1/u^5+1/(3u^3))
    for (int m=o;m;--m){
      double y;
      if (m<o){
        A[m]=ratn(A[m]);
        if (!real_of(A[m],y)) return 0;
        if (fabs(y)<1e-5) A[m]=0;
      }
      if (A[m].type==_SYMB){ const gen q=_simplify(A[m],contextptr); if (q.print(contextptr).size()<A[m].print(contextptr).size()) A[m]=q; } // (3*sqrt(3)/81, (5*2-4)/64)
      const gen & a=A[m];
      if (m==5){
        if (sum) P=P+(c1?-a:a)*symb_prod(symb_pow(sc,4),ct);
        F=F-a/4*symb_inv(symb_pow(tr,4));
      }
      else if (m==4){
        if (sum) P=P+a*symb_pow(sc,4);
        F=F+(c1?a:-a)*(c1?symb_pow(tn,3):symb_inv(symb_pow(symb_tan(u),3)))/3; // (and its own ct, with the next)
      }
      else if (m==3){
        if (sum) P=P+(c1?-a:a)*(odd?symb_pow(sc,3):symb_prod(symb_pow(sc,2),ct)); // (cos/sin^3 is 1/u^3 and nothing in 1/u, 1/sin^3 has 1/(2u))
        F=F-a/2*(odd?symb_prod(tn,symb_inv(tr)):symb_inv(symb_pow(tr,2)));
      }
      else if (m==2){
        const gen h=o>3?ratn(a+A[4]):a;
        if (sum) P=P+a*(odd?symb_prod(sc,ct):symb_pow(sc,2));
        F=F+(c1?h:-h)*(odd?symb_inv(tr):tn);
      }
      else {
        const gen h=odd && o==3?ratn(a-r/2):a;
        if (sum) P=P+(odd?h*symbolic(at_csc,u):c1?-h*symb_tan(z):h*symbolic(at_cot,u));
        F=F+a*symb_ln(symb_abs(odd?symb_tan(ratn(u/2)):tr));
      }
    }
  }
  F=F/w;
  if (sum) *sum=P;
  return derives(F,f,x)?F:gen(0);
}
giac::gen angle_split(const giac::gen & f,const giac::gen & x,giac::gen & sum){ return many_angles(f,x,&sum); } // steps.cc
// the table, then trig_powers, then usub: integrate(h,x) at once, 0 if none (tan(u): -ln|cos(u)|/a)
static giac::gen table_integral(const giac::gen & g){
  using namespace giac;
  gen r=table0(g);
  if (!is_zero(r) || !isv(g,at_integrate,2)
      || g._SYMBptr->feuille._VECTptr->back().type!=_IDNT)
    return r;
  // evaluated ((cos(x)^3+sin(x))/cos(x)^2 is a product)
  const gen f=evl(g._SYMBptr->feuille._VECTptr->front()),& x=g._SYMBptr->feuille._VECTptr->back();
  r=biquad(f,x);
  if (!is_zero(r))
    return r;
  r=trig_powers(f,x);
  if (is_zero(r))
    r=cos_split(f,x);
  if (is_zero(r))
    r=many_angles(f,x);
  if (is_zero(r))
    r=linsub(f,x);
  return is_zero(r)?usub(f,x):r;
}

// integrate(f,x,a,b) over constant bounds with an antiderivative F of the above (sec(x)^3 from 0 to
// pi/4, sin(x)^5*cos(x)^2 from 0 to pi/2): F(b)-F(a), kept when a quadrature of f agrees, so F is
// continuous on [a,b] (not across a pole of tan(x)); 0 otherwise.
// giac's definite integration solved inequations and searched singularities: 36 s on the
// calculator for sec(x)^3 from 0 to pi/4
static __attribute__((noinline)) giac::gen table_definite(const giac::gen & g){
  using namespace giac;
  if (!isv(g,at_integrate,4))
    return 0;
  const vecteur & v=*g._SYMBptr->feuille._VECTptr;
  const gen & f=v[0],& x=v[1],A=evf(v[2]),B=evf(v[3]);
  // (not the numeric integrals of numeric_hard_integrals, decimal bounds: evaluating their
  // integrands for the table took 30 s on the calculator; nor a double integral, computed twice,
  // nor an arc length with its diff(...), 11 s to give up)
  if (x.type!=_IDNT || A.type!=_DOUBLE_ || B.type!=_DOUBLE_ || v[2].type==_DOUBLE_ || v[3].type==_DOUBLE_ || contains(f,at_integrate)
      || contains(f,at_diff))
    return 0;
  gen F=table_integral(sym2(at_integrate,f,x));
  if (is_zero(F) && fabs(B._DOUBLE_val-A._DOUBLE_val)<6) F=cos_split(evl(f),x,true); // (1/(cos(x)-2) 0..1: 23 s by giac)
  if (is_zero(F))
    return 0;
  const gen r=evl(sbs(F,x,v[3])-sbs(F,x,v[2])),re=evf(r);
  if (re.type!=_DOUBLE_)
    return 0;
  // Gauss-Legendre, 4 points on [a,a+.3(b-a)], [..,a+.65(b-a)], [..,b] (not symmetric: an odd pole
  // in the middle does not cancel)
  static const double gx[]={0.0694318442,0.3300094782,0.6699905218,0.9305681558},gw[]={0.1739274226,0.3260725774,0.3260725774,0.1739274226},
    cut[]={0,0.3,0.65,1};
  const double a=A._DOUBLE_val,w=B._DOUBLE_val-a;
  double s=0,m=0;
  for (int k=0;k<12;++k){
    const double h=(cut[k/4+1]-cut[k/4])*w;
    double y;
    if (!at(f,x,a+cut[k/4]*w+gx[k%4]*h,y))
      return 0;
    const double t=gw[k%4]*h*y;
    s+=t;
    m+=std::abs(t);
  }
  return std::abs(s-re._DOUBLE_val)<=1e-3*m?safe_normal(r):zero; // (sec(pi/4) is 2/sqrt(2))
}

// from 0 (or -infinity: twice that) to infinity, a>0: c*sin(ax)/x is c*pi/2, c*sin(ax)^2/x^2 and
// c*(1-cos(ax))/x^2 are c*a*pi/2 (giac: no value, a decimal right to 4 digits). 0: not one of them
// c*x^p/(b*x^n+d) from 0 to infinity, p or n not whole (sqrt(x)/(x^4+1): giac did not end in 3 minutes):
// with s=(p+1)/n between 0 and 1, d=1: c*b^-s*pi/(n*sin(pi*s))
static giac::gen beta_integral(const giac::gen & f,const giac::gen & x){
  using namespace giac;
  const gen d0=_denom(f,contextptr),N=ratn(f*d0);
  if (!d0.is_symb_of_sommet(at_plus) || d0._SYMBptr->feuille.type!=_VECT || d0._SYMBptr->feuille._VECTptr->size()!=2)
    return 0;
  const vecteur & t=*d0._SYMBptr->feuille._VECTptr;
  for (int k=0;k<2;++k){ // over t[k]: x^p c/(1+b x^n)
    const gen T=ratn(t[1-k]/t[k]),M=ratn(N/t[k]);
    if (is_zero(M)) return 0;
    const gen n=ratn(ratn(x*dv(T,x)/T)),p=ratn(ratn(x*dv(M,x)/M)),b=ratn(sbs(T,x,1)),c=ratn(sbs(M,x,1));
    if ((n.type!=_INT_ && n.type!=_FRAC) || (p.type!=_INT_ && p.type!=_FRAC) || (n.type==_INT_ && p.type==_INT_) || evf(b).type!=_DOUBLE_ || evf(c).type!=_DOUBLE_ || !is_strictly_positive(b,contextptr))
      return 0;
    const gen s=ratn((p+1)/n);
    gen B=ratn(inv(b,contextptr)),e=s;
    for (int i=2;B.type==_INT_ && i*i<=B.val;) if (i*i==B.val){ B=i; e=ratn(2*e); i=2; } else ++i; // (4^(3/8): 2^(3/4))
    if (!is_strictly_positive(n,contextptr))
      continue;
    if (!is_strictly_positive(s,contextptr) || !is_strictly_positive(1-s,contextptr))
      return 0;
    return evl(c*pow(B,e,contextptr)*cst_pi/(n*sin(cst_pi*s,contextptr)));
  }
  return 0;
}
static __attribute__((noinline)) giac::gen dirichlet(const giac::gen & g){
  using namespace giac;
  if (!isv(g,at_integrate,4) || !angle_radian(contextptr))
    return 0;
  const vecteur & v=*g._SYMBptr->feuille._VECTptr;
  const gen & x=v[1],lo=evl(v[2]);
  if (x.type!=_IDNT || !(evl(v[3])==plus_inf) || !(is_zero(lo) || lo==minus_inf))
    return 0;
  const gen f=evl(v[0]);
  if (is_zero(lo)){
    const gen r=beta_integral(f,x);
    if (!is_zero(r)) return r;
  }
  const vecteur ex=lop(f,at_exp);
  if (ex.size()==1){ // c*x^n*e^(-a*x^2), a a letter: c*Gamma((n+1)/2)/a^((n+1)/2), half of it from 0
    const gen a=ratn(-ex[0]._SYMBptr->feuille/pow(x,2)),q=ratn(f/ex[0]),n=ratn(x*dv(q,x)/q);
    if (free_of(a,x) && !lidnt(a).empty() && is_strictly_positive(a,contextptr) && n.type==_INT_ && n.val>=0 && n.val<9){
      const gen c=ratn(q/pow(x,n,contextptr)),k=(n+1)/gen(2);
      if (is_zero(lo)) return ratn(c*_Gamma(k,contextptr)/2)*pow(a,-k,contextptr);
      return n.val&1?gen(0):ratn(c*_Gamma(k,contextptr))*pow(a,-k,contextptr);
    }
  }
  const vecteur s=lop(f,at_sin),c=lop(f,at_cos);
  if (s.size()+c.size()!=1)
    return 0;
  const gen t=s.empty()?c[0]:s[0],w=ratn(t._SYMBptr->feuille/x);
  if (!free_of(w,x) || !is_strictly_positive(w,contextptr))
    return 0;
  for (int k=s.empty()?2:0;k<(s.empty()?3:2);++k){
    const gen q=ratn(f*pow(x,k?2:1,contextptr)/(k==0?t:k==1?pow(t,2,contextptr):1-t));
    if (free_of(q,x))
      return ratn(q*(k?w:gen(1))*cst_pi/(is_zero(lo)?2:1));
  }
  return 0;
}
extern const char * steps_why;    // steps.cc: which test a series with a value converges by
// f has a square root of something with x (letter: and with another letter)
static __attribute__((noinline)) bool root_of_x(const giac::gen & f,const giac::gen & x,bool letter=false){
  using namespace giac;
  const vecteur l=lop(f,at_pow);
  for (const_iterateur it=l.begin();it!=l.end();++it) if (it->_SYMBptr->feuille[1].type==_FRAC && it->_SYMBptr->feuille[1]._FRACptr->den==2 && !free_of(it->_SYMBptr->feuille[0],x) && (!letter || lidnt(evf(it->_SYMBptr->feuille[0])).size()>1)) return true;
  return false;
}
// worth asking square_roots or letter_arcsine for f: two roots or two letters in it (looked at as it is: working f out again took seconds)
static __attribute__((noinline)) bool root_kinds(const giac::gen & f){
  using namespace giac;
  if (contains(f,at_integrate) || contains(f,at_derive) || !(contains(f,at_sqrt) || contains(f,at_pow))) return false;
  if (lidnt(f).size()>1) return true;
  unsigned n=lop(f,at_sqrt).size();
  const vecteur l=lop(f,at_pow);
  for (const_iterateur it=l.begin();it!=l.end();++it) n+=it->_SYMBptr->feuille[1].type!=_INT_;
  return n>1;
}
// sqrt(x^2+2*sqrt(2)*x+2): |x+sqrt(2)| (giac's x+sqrt(2)); a rational one is giac's own
static __attribute__((noinline)) giac::gen square_roots(const giac::gen & f0,const giac::gen & x){
  using namespace giac;
  gen f=f0;
  if (x.type!=_IDNT || !root_of_x(f,x)) return f;
  const vecteur l=lop(f,at_pow);
  for (const_iterateur it=l.begin();it!=l.end();++it){
    const gen & q=it->_SYMBptr->feuille[0],& e=it->_SYMBptr->feuille[1];
    if (e.type!=_FRAC || !(e._FRACptr->den==2) || free_of(q,x) || root_of_x(q,x) || contains(q,at_sin) || contains(q,at_cos) || contains(q,at_exp)) continue;
    const gen b=dv(q,x),a=ratn(dv(b,x)/2);
    if (!free_of(a,x) || !lidnt(evf(a)).empty() || !is_strictly_positive(a,contextptr)) continue;
    const gen b0=ratn(evl(sbs(b,x,0))),c=ratn(evl(sbs(q,x,0)));
    if ((is_rational(a) && is_rational(b0)) || !is_zero(nrm(b0*b0-4*a*c))) continue;
    f=sbs(f,*it,pow(sym1(at_abs,evl(sym1(at_sqrt,a))*(x+ratn(b0/(2*a)))),e._FRACptr->num,contextptr));
  }
  return f;
}
// c*sqrt(k-a*x^2)^(1 or -1), a letter in a: the arcsine, for a > 0 (giac's logarithm of sqrt(-a) is not real there); 0: another kind
static __attribute__((noinline)) giac::gen letter_arcsine(const giac::gen & g){
  using namespace giac;
  static char why[40];
  const gen & x=g._SYMBptr->feuille[1],f=evl(g._SYMBptr->feuille[0]);
  if (x.type!=_IDNT || !angle_radian(contextptr) || !root_of_x(f,x,true)) return 0;
  const vecteur l=lop(f,at_pow);
  unsigned n0=0;
  while (n0<l.size() && !root_of_x(l[n0],x,true)) ++n0; // (not the x^2 in it)
  if (n0==l.size()) return 0;
  const gen q=l[n0]._SYMBptr->feuille[0],s=pow(q,plus_one_half,contextptr),a=ratn(-dv(dv(q,x),x)/2),k=evl(sbs(q,x,0));
  const vecteur ids=lidnt(evf(a));
  if (ids.size()!=1 || !free_of(a,x) || !(a==ids[0] || (is_strictly_positive(ratn(a/ids[0]),contextptr))) || !is_zero(ratn(q-k+a*x*x)) || is_zero(k)) return 0;
  const gen up=ratn(f/s),down=ratn(f*s);
  const bool root=free_of(up,x);
  if (!root && !free_of(down,x)) return 0;
  const std::string n=ids[0].print(contextptr);
  if (n.size()>20) return 0;
  strcpy(why,"for "); strcat(why,n.c_str()); strcat(why," > 0"); steps_why=why;
  const bool num=is_strictly_positive(k,contextptr);
  const gen c=evl(sym1(at_sqrt,ratn(a/ids[0]))),r=sym1(at_sqrt,num?ids[0]:ids[0]/k);
  const gen A=sym1(at_asin,ratn(num?c/evl(sym1(at_sqrt,k)):c)*x*r)/sym1(at_sqrt,ids[0]);
  const gen F=root?up*(x*s+ratn(k/c)*A)/2:ratn(down/c)*A;
  const vecteur & v=*g._SYMBptr->feuille._VECTptr;
  return v.size()==4?evl(sbs(F,x,evl(v[3]))-sbs(F,x,evl(v[2]))):F;
}
// integrate(e^(-s*t),t,0,inf) and its kind, letters besides t: worked out with each letter > 0 (then < 0, a lone one), why: "for s > 0".
// The integrand must die away for several values of the letters, their order changed too; else 0, msg: it depends on them
static __attribute__((noinline)) giac::gen letters_integral(const giac::gen & g,const char * & msg){
  using namespace giac;
  static char why[40];
  const vecteur & v=*g._SYMBptr->feuille._VECTptr;
  const gen & x=v[1],lo=evl(v[2]),hi=evl(v[3]),f=evl(v[0]);
  if (x.type!=_IDNT || contains(f,at_integrate)) return 0;
  const bool ends=!is_inf(lo) && !is_inf(hi); // sqrt(a^2-x^2) from 0 to a (giac's with |a| took 90 s on the calculator)
  if (ends && !(root_of_x(f,x,true) && (!lidnt(evf(lo)).empty() || !lidnt(evf(hi)).empty()))) return 0;
  vecteur w;
  { const vecteur ids=lidnt(makevecteur(f,lo,hi)); for (const_iterateur it=ids.begin();it!=ids.end();++it) if (!(*it==x) && free_name(*it)) w.push_back(*it); }
  if (w.empty() || w.size()>3) return 0;
  std::string names;
  for (unsigned i=0;i<w.size();++i){ if (i) names+=", "; names+=w[i].print(contextptr); }
  if (names.size()>24) return 0;
  // c/x^p from a to infinity: a^(1-p)/(p-1) for p>1
  if (w.size()==1 && hi==plus_inf && is_strictly_positive(lo,contextptr) && _simplify(-x*dv(f,x)/f,contextptr)==w[0]){
    const gen & p=w[0];
    strcpy(why,"for "); strcat(why,names.c_str()); strcat(why," > 1"); steps_why=why;
    return evl(_simplify(f*pow(x,p,contextptr),contextptr)*pow(lo,1-p,contextptr)/(p-1));
  }
  for (int sg=1;sg>=(w.size()==1?-1:1);sg-=2){
    int ok=ends,bad=0;
    for (int k=0;k<2 && !ends;++k){ // (a>b and a<b)
      gen h=f;
      for (unsigned i=0;i<w.size();++i) h=sbs(h,w[i],gen(sg*(0.7+0.9*(k?w.size()-1-i:i))));
      for (int e=0;e<2;++e){
        const gen & b=e?hi:lo;
        if (!is_inf(b)) continue;
        double m[2]={0,0},y;
        for (int j=0;j<2;++j) for (int i=0;i<4;++i){ const double t=(j?300:30)*(1+0.13*i); if (!at(h,x,b==plus_inf?t:-t,y)) y=1e30; y=std::abs(y)*t; if (!(y<=m[j])) m[j]=y; }
        if (m[1]<1e-6 || m[1]<0.95*m[0] || (contains(f,at_sin) && m[1]<1.1*m[0])) ++ok; else ++bad;
      }
    }
    if (!ok) continue;
    if (bad){ msg="depends on the letters: it converges only for some"; return 0; }
    for (unsigned i=0;i<w.size();++i) giac_assume(symbolic(sg>0?at_superieur_strict:at_inferieur_strict,makesequence(w[i],0)),contextptr);
    gen r=0;
#ifndef NO_STDEXCEPT
    try {
#endif
      r=dirichlet(g);
      if (is_zero(r)) r=evl(g);
      if (contains(r,at_integrate) || is_undef(r) || is_inf(r) || r.type==_STRNG || contains(r,at_limit)) r=0;
      else r=nrm(r);
#ifndef NO_STDEXCEPT
    } catch (std::runtime_error &){ r=0; }
#endif
    for (unsigned i=0;i<w.size();++i) _purge(w[i],contextptr);
    if (is_zero(r)) return 0;
    strcpy(why,"for "); strcat(why,names.c_str()); strcat(why,sg>0?" > 0":" < 0"); steps_why=why;
    return r;
  }
  return 0;
}
// the factors b^e of g^e, e a fraction (|b| as b, numbers left out): b in v, e in ev
static void pow_factors(const giac::gen & g,const giac::gen & e,giac::vecteur & v,giac::vecteur & ev){
  using namespace giac;
  if (g.type!=_SYMB){ if (g.type==_IDNT){ v.push_back(g); ev.push_back(e); } return; }
  const gen & f=g._SYMBptr->feuille;
  if (isv(g,at_prod,0)) for (const_iterateur it=f._VECTptr->begin();it!=f._VECTptr->end();++it) pow_factors(*it,e,v,ev);
  else if (g.is_symb_of_sommet(at_neg) || g.is_symb_of_sommet(at_abs)) pow_factors(f,e,v,ev);
  else if (g.is_symb_of_sommet(at_inv)) pow_factors(f,-e,v,ev);
  else if (isv(g,at_division,2)){ pow_factors(f[0],e,v,ev); pow_factors(f[1],-e,v,ev); } // (as typed)
  else if (isv(g,at_pow,2) && (f[1].type==_INT_ || f[1].type==_FRAC)) pow_factors(f[0],e*f[1],v,ev);
  else if (isv(g,at_surd,2) && f[1].type==_INT_ && f[1].val) pow_factors(f[0],e/f[1],v,ev);
  else { v.push_back(g); ev.push_back(e); }
}
// f has a pole of order 1 or more on [a,b] at a zero of a polynomial, or of one function of x (e^x-2), below its bar: the order there is counted in
// each factor (its derivatives that are 0), the other factors finite and not 0. weak: the zeros of order below 1
// (((x-1)(x-1.01))^(-1/3)), where the integral converges
// shortcut: of a sin, cos or tan only giac's solutions around 0; those and mixed ones (x+ln(x)) are left to pole_inside's samples
static __attribute__((noinline)) bool exact_pole(const giac::gen & f0,const giac::gen & x,const giac::gen & a,const giac::gen & b,std::vector<double> & weak){
  using namespace giac;
  gen f=exact(f0,contextptr);
  if (f.is_symb_of_sommet(at_plus)) f=ratn(f);
  vecteur v,ev;
  pow_factors(f,1,v,ev);
  for (unsigned i=0;i<v.size();++i){
    if (!isneg(ev[i]) || free_of(v[i],x) || lvarx(v[i],x).size()!=1) continue;
    const gen s=ap2(_solve,symb_equal(v[i],0),x);
    if (s.type!=_VECT) continue;
    for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it){
      double p,y;
      if (!real_of(*it,p) || !is_greater(*it,a,contextptr) || !is_greater(b,*it,contextptr)) continue;
      gen order=0;
      bool known=true;
      for (unsigned j=0;j<v.size() && known;++j){
        if (free_of(v[j],x)) continue;
        const bool poly=lvarx(v[j],x)==vecteur(1,x);
        gen d=v[j];
        if (!poly){ // (a value too near 0 to tell: a number, or 0 exactly)
          known=at(d,x,p,y) && y<1e30 && y>-1e30;
          if (!known || y>1e-3 || y<-1e-3) continue;
          const gen z=ratn(sbs(d,x,*it));
          if (!is_zero(z)){ known=z.type==_INT_ || z.type==_FRAC; continue; }
        }
        int m=0;
        for (;m<20 && is_zero(ratn(sbs(d,x,*it)));++m) d=dv(d,x);
        order=order-m*ev[j];
      }
      if (!known) continue;
      if (is_greater(order,1,contextptr)) return true;
      weak.push_back(p);
    }
  }
  return false;
}
// in (integrate(f,x,a,b)) diverges by exact_pole, looked at before giac integrates: only for two or more factors
// under the bar and a sin, cos or tan, where giac can take minutes (1/(cos(x)*(cos(x)-1/500)) from 0 to 2: over
// 150 s on the calculator); the others get the test after, when giac found no value. The factors are counted as
// typed: evaluating the integrand took 0.1 to 0.4 s of every definite integral
static __attribute__((noinline)) bool pole_first(const giac::gen & in){
  using namespace giac;
  if (!isv(in,at_integrate,4)) return false;
  const vecteur & w=*in._SYMBptr->feuille._VECTptr;
  if (w[1].type!=_IDNT) return false;
  if (!contains(w[0],at_sin) && !contains(w[0],at_cos) && !contains(w[0],at_tan)) return false;
  vecteur v,ev;
  pow_factors(w[0],1,v,ev);
  int n=0;
  for (unsigned i=0;i<v.size();++i) n+=isneg(ev[i]) && !free_of(v[i],w[1]);
  if (n<2) return false;
  double lo,hi;
  const gen a=evl(w[2]),b=evl(w[3]);
  if (!real_of(a,lo) || !real_of(b,hi) || !(lo<hi)) return false;
  std::vector<double> weak;
  return exact_pole(evl(w[0]),w[1],a,b,weak);
}
// f, finite between its poles, has one of order 1 or more on [a,b]: its integral diverges. The poles:
// where 1/f changes sign or touches 0 between 64 samples (and the ends); the order: |f| 0.02, 0.006
// and 0.002 of the interval's 1/4 away grows as 1/d or faster (d^-0.9 grows less than 9 times)
// Where f stops being real (sqrt(2+tan(x)) past pi/2) is looked at from the real side. weak: exact_pole's, no poles
// shortcut: two poles between two samples can be missed, the integral is then left as it was
static __attribute__((noinline)) bool pole_inside(const giac::gen & f,const giac::gen & x,double a,double b,const std::vector<double> & weak){
  using namespace giac;
  const int N=64;
  const double h=(b-a)/N,u=(b-a)/4<1?(b-a)/4:1;
  double y0=0,y1=0,y2;
  bool re=true;
  for (int k=-1;k<=N+1;++k){
    double p;
    int side=0; // (the real one)
    if (k<0 || k>N) p=k<0?a:b; // the ends
    else {
      if (interrupted)
        return false;
      const bool was=re || !k;
      re=at(inv(f,contextptr),x,a+(k+(k==N?-0.31:0.31))*h,y2);
      if (!re) y2=0;
      double l=a+(k-0.69)*h,r=a+(k+0.31)*h;
      const bool sg=k>0 && y1*y2<0,dip=k>1 && !sg && std::abs(y1)<std::abs(y0) && std::abs(y1)<std::abs(y2) && y0*y1>0;
      if (sg)
        for (double yl=y1,m,ym;r-l>1e-6*(b-a);){
          m=(l+r)/2;
          if (!at(inv(f,contextptr),x,m,ym)) ym=0;
          if (m==l || m==r) break;
          if (ym*yl>0) l=m; else r=m;
        }
      if (dip)
        for (l-=h;r-l>1e-4*(b-a);){
          const double m=l+(r-l)*0.382,n=l+(r-l)*0.618;
          double ym,yn;
          if (!at(inv(f,contextptr),x,m,ym)) ym=0;
          if (!at(inv(f,contextptr),x,n,yn)) yn=0;
          if (std::abs(ym)<std::abs(yn)) r=n; else l=m;
        }
      if (k && was!=re){
        side=re?1:-1;
        r=a+(k+(k==N?-0.31:0.31))*h;
        for (double m,ym;r-l>1e-6*(b-a);){
          m=(l+r)/2;
          if (m==l || m==r) break;
          if (at(inv(f,contextptr),x,m,ym)==was) l=m; else r=m;
        }
      }
      y0=y1; y1=y2;
      if (!sg && !dip && !side) continue;
      p=(l+r)/2;
    }
    bool ok=true;
    for (unsigned i=0;i<weak.size();++i) ok=ok && std::abs(p-weak[i])>0.03*u;
    if (!ok) continue;
    const double d=((side?side<0:p-a>b-p)?-0.02:0.02)*u;
    double q0,q1,q2;
    if (at(f,x,p+d,q0) && at(f,x,p+0.3*d,q1) && at(f,x,p+0.1*d,q2) && std::abs(q1)>2.5*std::abs(q0) && std::abs(q2)>2.5*std::abs(q1) && std::abs(q2)>9*std::abs(q0))
      return true;
  }
  return false;
}

// g with fn applied to each of its nodes from the leaves up: fn gets a node, its argument already
// mapped and x (fn's parameter), and returns the new node; lists are mapped element by element,
// programs stay
typedef giac::gen (*node_fn)(const giac::gen & g,const giac::gen & f,const giac::gen & x);
static giac::gen map_nodes(const giac::gen & g,node_fn fn,const giac::gen & x){
  using namespace giac;
  if (g.type==_VECT){
    vecteur w(*g._VECTptr);
    for (iterateur it=w.begin();it!=w.end();++it)
      *it=map_nodes(*it,fn,x);
    return gen(w,g.subtype);
  }
  if (g.type!=_SYMB || g._SYMBptr->sommet==at_program)
    return g;
  return fn(g,map_nodes(g._SYMBptr->feuille,fn,x),x);
}

// Odd roots of negative numbers are real, as on TI calculators and in textbooks (giac takes the
// complex root: (-8)^(1/3) was 1+i*sqrt(3)): (-8)^(1/3) is -(8^(1/3)), (-1)^(2/3) is 1^(2/3).
// how 1 (a plot) or a name (an equation's unknown, the powers with it): x^(p/q) with q odd becomes
// surd(x,q)^p, real for x<0 (the graph of x^(1/3) had only its right half, x^(1/3)=-2 no solution)
// how [x,t]: b^(p/q) with b<0 at x=t is +-(-b)^(p/q) (a limit near t)
static giac::gen real_root_node(const giac::gen & e,const giac::gen & a,const giac::gen & how){
  using namespace giac;
  const bool near=how.type==_VECT;
  if (e._SYMBptr->sommet==at_pow && a.type==_VECT && a._VECTptr->size()==2){
    const gen & b=a._VECTptr->front();
    gen p=a._VECTptr->back();
    if (p.type!=_FRAC && lidnt(p).empty()) // 1/3 as typed
      p=evl(p);
    if (p.type==_FRAC && p._FRACptr->num.type==_INT_ && p._FRACptr->den.type==_INT_ && p._FRACptr->den.val%2){
      if (how.type==_INT_?how.val!=0:!near && !free_of(b,how)){
        const gen r=sym2(at_surd,b,p._FRACptr->den);
        return p._FRACptr->num.val==1?r:spw(r,p._FRACptr->num);
      }
      const gen be=evf(near?sbs(b,how[0],how[1]):b);
      if (be.type==_DOUBLE_ && be._DOUBLE_val<0){
        const gen r=near?spw(-b,p):nrm(pow(-b,p,contextptr)); // (-8)^(1/3): 2, not 8^(1/3)
        return p._FRACptr->num.val%2?-r:r;
      }
    }
  }
  return sym1(&e._SYMBptr->sommet,a);
}
static giac::gen real_roots(const giac::gen & e,const giac::gen & how=0){
  return map_nodes(e,real_root_node,how);
}
// the derivative of g in x is f where both have a value (3 points), or cannot be told
static __attribute__((noinline)) bool same_slope(const giac::gen & g,const giac::gen & f,const giac::gen & x){
  using namespace giac;
  const gen d=dv(g,x),e=evl(f);
  if (contains(d,at_integrate) || contains(d,at_derive))
    return true;
  for (int k=0;k<3;++k){
    double p,q;
    if (at(d,x,0.37+0.41*k,p) && at(e,x,0.37+0.41*k,q) && std::abs(p-q)>1e-2*(std::abs(p)+std::abs(q)))
      return false;
  }
  return true;
}
// a definite integral of a real integrand that giac made complex (x^(-1/3) from -1 to 8): the
// antiderivative at the bounds with real roots (giac's value was finite: the integral converges)
static __attribute__((noinline)) bool real_of(const giac::gen & g,double & d);
static giac::gen real_ftc(const giac::gen & in,const giac::gen & g){
  using namespace giac;
  const vecteur & v=*in._SYMBptr->feuille._VECTptr; // integrate(f,x,a,b)
  const gen F=ap2(_integrate,evl(v[0]),v[1]);
  if (contains(F,at_integrate) || has_i(F))
    return g;
  const gen a=evl(v[2]),b=evl(v[3]);
  double lo,hi,y;
  if (real_of(a,lo) && real_of(b,hi))
    for (int k=0;k<5;++k){
      const gen t(lo+(hi-lo)*(0.07+0.21*k));
      if (!at(real_roots(evl(v[0]),makevecteur(v[1],t)),v[1],t._DOUBLE_val,y)) return g; // (not real there: 1/sqrt(x^2-6) from 0 to 1 was 0)
    }
  const gen r=nrm(evl(real_roots(subst(F,v[1],b,true,contextptr))-real_roots(subst(F,v[1],a,true,contextptr))));
  if (contains(r,at_rootof)) return evl(real_roots(subst(F,v[1],b,true,contextptr))-real_roots(subst(F,v[1],a,true,contextptr))); // (4^(2/3)-3^(4/3))
  return has_i(r) || has_inf_or_undef(r)?g:r;
}

// a two-sided limit that does not exist, said as textbooks say it: giac's unsigned infinity (1/x
// at 0) or its error "Unidirectional limits are distinct -1,1" (|x|/x at 0, left value first)
static void dne_text(char * b,const char * l,int ln,const char * r,int rn){
  if (ln>40) ln=40;
  if (rn>40) rn=40;
  strcpy(b,"does not exist: ");
  strncat(b,l,ln);
  strcat(b," from the left, ");
  strncat(b,r,rn);
  strcat(b," from the right");
}
// A limit with its roots real near the point (real_root_node). At a finite point, both sides asked
// for: only the side where f is real when the other is not ((1/x)^x at 0: giac's error), or
// [left, right], for limit_dne, when f jumps there (sqrt(x^4+x^2)/x at 0: giac's 1, its right limit)
// or its roots change sign
static __attribute__((noinline)) giac::gen limit_sides(const giac::gen & g){
  using namespace giac;
  if (!isv(g,at_limit,0) || g._SYMBptr->feuille._VECTptr->size()<3)
    return g;
  vecteur v=*g._SYMBptr->feuille._VECTptr;
  const gen A=evl(v[2]);
  const bool inf=is_inf(A);
  double a=A==minus_inf?-1e4:1e4,h=inf?0:0.02,y[2];
  if (!inf && !real_of(A,a))
    return g;
  gen s[2];
  bool ok[2];
  for (int k=0;k<2;++k){
    const double t=a+(k?h:-h);
    s[k]=real_roots(v[0],makevecteur(v[1],gen(t)));
    ok[k]=at(s[k],v[1],t,y[k]);
  }
  int k=ok[1]; // the side
  if (v.size()>3)
    k=spos(v[3]);
  else if (!inf && ok[0]==ok[1]){
    if (!k)
      return g;
    const double d=std::abs(y[1]-y[0]);
    if (!(s[0]==s[1]) || !(d<=0.2+0.1*(std::abs(y[0])+std::abs(y[1])))){
      for (k=0;k<2;++k)
        s[k]=sym1(at_limit,makesequence(s[k],v[1],A,k?1:-1));
      return makevecteur(s[0],s[1]);
    }
  }
  else if (!inf)
    v.push_back(k?1:-1);
  v[0]=s[k];
  return seq(v,at_limit);
}
// lim x*cos(x) at infinity: around 40 and around 400, f takes values more than 1 apart (no finite
// limit) and of both signs (no infinite one)
static __attribute__((noinline)) bool swings(const giac::gen & in){
  using namespace giac;
  if (!isv(in,at_limit,3))
    return false;
  const vecteur & v=*in._SYMBptr->feuille._VECTptr;
  const gen A=evl(v[2]);
  if (!is_inf(A) || v[1].type!=_IDNT)
    return false;
  const gen f=evl(v[0]);
  for (int s=40;s<=400;s*=10){
    double lo=0,hi=0,y;
    for (int k=0;k<24;++k){
      if (!at(f,v[1],(s+k*0.77)*(A==minus_inf?-1:1),y))
        return false;
      if (y<lo) lo=y;
      if (y>hi) hi=y;
    }
    if (!(lo<-0.4 && hi>0.4 && hi-lo>1))
      return false;
  }
  return true;
}
// comb(2000,1000) and 2000! : past giac's size limit, it gives undef or infinity
static bool too_large(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
      if (too_large(*it)) return true;
    return false;
  }
  if (g.type!=_SYMB)
    return false;
  const gen & f=g._SYMBptr->feuille;
  const gen n=g._SYMBptr->sommet==at_factorial?f:g._SYMBptr->sommet==at_comb && f.type==_VECT && f._VECTptr->size()==2?f[0]:gen(0);
  return (n.type==_INT_ && n.val>FACTORIAL_SIZE_LIMIT) || too_large(f);
}
static __attribute__((noinline)) bool limit_dne(const giac::gen & in,giac::gen & g,std::string & msg){
  using namespace giac;
  if (!isv(in,at_limit,3))
    return false;
  char b[128];
  const vecteur & v=*in._SYMBptr->feuille._VECTptr;
  const bool pair=g.type==_VECT && g._VECTptr->size()==2;
  if (g==unsigned_inf || pair){
    const gen f=evl(v[0]),a=evl(v[2]);
    const gen L=pair?g[0]:_limit(makesequence(f,v[1],a,-1),contextptr),R=pair?g[1]:_limit(makesequence(f,v[1],a,1),contextptr);
    if (bad(L) || bad(R)){
      if (pair) g=evl(in);
      return false;
    }
    if (contains(L,at_bounded_function) || contains(R,at_bounded_function)){ // sin(1/x)
      msg="no limit (it oscillates)";
      return true;
    }
    if (pair && L==R){
      g=L;
      return false;
    }
    const std::string ls=L.print(contextptr),rs=R.print(contextptr);
    dne_text(b,ls.c_str(),ls.size(),rs.c_str(),rs.size());
  }
  else if (g.type==_STRNG){
    const char * s=strstr(g._STRNGptr->c_str(),"limits are distinct");
    if (!s)
      return false;
    s+=19;
    if (*s=='s')
      ++s;
    while (*s==' ')
      ++s;
    const char * c=strchr(s,','),* e=strstr(s," Error");
    if (!c)
      return false;
    if (!e || e<c)
      e=s+strlen(s);
    dne_text(b,s,c-s,c+1,e-c-1);
  }
  else
    return false;
  msg=b;
  return true;
}

// the signs of f(n) alternate (at n=10, 11, 12): (-1)^n*R
static bool alternating(const giac::gen & f,const giac::gen & n){
  using namespace giac;
  double y[3];
  for (int k=0;k<3;++k){
    const gen e=evf(sbs(f,n,10+k));
    if (e.type!=_DOUBLE_)
      return false;
    y[k]=e._DOUBLE_val;
  }
  return y[0]*y[1]<0 && y[1]*y[2]<0;
}

// Infinite sums this giac leaves as they are (no Zeta, no Psi): sum(1/n^2,n,1,inf) is pi^2/6.
// A divergent one gives "diverges" in msg (n-th term test) or +-infinity (rational terms like
// 1/n); the famous values are given exactly (1/n^(2k), (-1)^n/n, (-1)^n/(2n+1), 1/n!); other
// rational terms get a decimal value (partial sum + the tail's integral). Else g unchanged.
// f=q*r^n: the factors b^(k*n+m) of a product give r (b^k) and q (b^m, the other factors); t is
// in a numerator (sign 1) or a denominator (-1)
static void split_geo(const giac::gen & t,const giac::gen & n,giac::gen & r,giac::gen & q,int sign){
  using namespace giac;
  if (isv(t,at_prod,0)){
    const vecteur & w=*t._SYMBptr->feuille._VECTptr;
    for (unsigned i=0;i<w.size();++i)
      split_geo(w[i],n,r,q,sign);
    return;
  }
  if (t.is_symb_of_sommet(at_inv)){
    split_geo(t._SYMBptr->feuille,n,r,q,-sign);
    return;
  }
  if (t.is_symb_of_sommet(at_neg)){
    q=-q;
    split_geo(t._SYMBptr->feuille,n,r,q,sign);
    return;
  }
  if (isv(t,at_pow,2)){
    const gen & b=t._SYMBptr->feuille._VECTptr->front(),& e=t._SYMBptr->feuille._VECTptr->back();
    if (free_of(b,n) && !free_of(e,n)){
      const gen k=dv(e,n);
      if (free_of(k,n)){
        r=r*pow(b,sign*k,contextptr);
        q=q*pow(b,sign*ratn(e-k*n),contextptr);
        return;
      }
    }
    if (e==-1){ // 1/(n*3^n)
      split_geo(b,n,r,q,-sign);
      return;
    }
    if (isv(b,at_pow,2) && free_of(e,n)){
      const vecteur & u=*b._SYMBptr->feuille._VECTptr; // (x^n)^2 (giac's x^(2n))
      split_geo(spw(u[0],u[1]*e),n,r,q,sign);
      return;
    }
  }
  q=sign>0?q*t:q/t;
}
static giac::gen less_terms(giac::gen s,const giac::gen & f,const giac::gen & n,int from,int to); // (below)
// sums of c*r^n/n, c*n*r^n, c*r^n, c*r^n/n! from n=a, r constant in n (x allowed: power series):
// -c*ln(1-r), c*r/(1-r)^2, c*r^a/(1-r), c*e^r, less the terms before a. 0: f is none of these, or the
// sum diverges (|r|>1)
static giac::gen power_series(const giac::gen & f,const giac::gen & n,int a){
  using namespace giac;
  gen r=1,q=1,c,s;
  split_geo(f,n,r,q,1);
  r=nrm(r);
  q=ratn(q);
  if (is_one(r) || !free_of(r,n))
    return 0;
  const gen re=evf(r);
  const double ar=re.type==_DOUBLE_?(re._DOUBLE_val<0?-re._DOUBLE_val:re._DOUBLE_val):0;
  int from=0;
  if (free_of(c=ratn(q*n),n) && a>=1){ // c/n: -c*ln(1-r) (r=-1: -c*ln 2)
    if (ar>1 || (ar==1 && re._DOUBLE_val>0))
      return 0;
    s=-c*ln(ratn(1-r),contextptr);
    from=1;
  }
  else if (free_of(c=ratn(q/n),n)){
    if (ar>=1)
      return 0;
    s=c*r/pow(1-r,2,contextptr);
    from=1; // (its n=0 term is 0)
  }
  else if (free_of(c=ratn(q*sym1(at_factorial,n)),n))
    s=c*exp(r,contextptr);
  else if (free_of(c=q,n)){
    if (ar>=1)
      return 0;
    s=c*pow(r,a,contextptr)/(1-r); // from a: x/(1-x) from 1
    from=a;
  }
  else
    return 0;
  if (from>=a) // 1/(1-x), x/(1-x)^2 as textbooks write them (normal: -1/(x-1))
    return s;
  return nrm(less_terms(s,f,n,from,a));
}

// The textbook Maclaurin series: sum((-1)^n*x^(2n+1)/(2n+1)!,n,0,inf) is sin(x) (giac left it).
// The sum (25 terms) at x=0.2, 0.35, 0.5 against c*F(x)+d for F = sin, cos, sinh, cosh, e^x,
// atan, ln(1+x), with c and d fractions of denominators up to 24 (two points give them, the
// third checks); 0 if none fits
static bool small_fraction(double v,giac::gen & q){
  for (int den=1;den<=24;++den){
    const double t=v*den,r=t<0?-(long)(-t+0.5):(long)(t+0.5);
    if (t-r<1e-5 && r-t<1e-5){
      q=giac::gen((long)r)/den;
      return true;
    }
  }
  return false;
}
static giac::gen series_identify(const giac::gen & f,const giac::gen & n,int a,const giac::gen & x){
  using namespace giac;
  static const unary_function_ptr * const fn[]={at_sin,at_cos,at_sinh,at_cosh,at_exp,at_atan,at_ln};
  static const double X[3]={0.2,0.35,0.5}; // (25 terms: the error stays below 1e-9 there)
  double S[3],v[3];

  for (int k=0;k<3;++k){
    const gen fx=sbs(f,x,gen(X[k]));
    S[k]=0;
    for (int m=a;m<a+25;++m){
      const gen y=evf(sbs(fx,n,m));
      const double t=y.type==_DOUBLE_?y._DOUBLE_val:0;
      if (y.type!=_DOUBLE_ || t!=t || t>1e30 || t<-1e30) // (NaN: past 3.4e38, the calculator's
        return 0;                                          // floats; giac's (2n+1)! gave NaN)
      S[k]+=t;
      if (m>a+3 && t!=0 && (t<0?-t:t)<1e-9*(S[k]<0?-S[k]:S[k])) // the rest is negligible, before n!
        break;                                            // grows past the floats
    }
  }
  for (int j=0;j<7;++j){
    const gen F=sym1(fn[j],j==6?x+1:x); // (ln(1+x))
    for (int k=0;k<3;++k){
      const gen y=evf(sbs(F,x,gen(X[k])));
      if (y.type!=_DOUBLE_)
        return 0;
      v[k]=y._DOUBLE_val;
    }
    const double c=(S[1]-S[0])/(v[1]-v[0]),d=S[0]-c*v[0],e=c*v[2]+d-S[2];
    gen cq,dq;
    if (e<1e-5 && e>-1e-5 && small_fraction(c,cq) && small_fraction(d,dq) && !is_zero(cq)) // (the
      // calculator's doubles have 7 digits)
      return is_zero(dq)?(is_one(cq)?F:cq*F):cq*F+dq;
  }
  return 0;
}
// n in a power's base and exponent: ((n-1)/n)^n, n^n/n!
static bool n_power(const giac::gen & f,const giac::gen & n){
  using namespace giac;
  const vecteur pw=lop(f,at_pow);
  for (const_iterateur it=pw.begin();it!=pw.end();++it)
    if (it->_SYMBptr->feuille.type==_VECT && it->_SYMBptr->feuille._VECTptr->size()==2
        && !free_of(it->_SYMBptr->feuille._VECTptr->front(),n) && !free_of(it->_SYMBptr->feuille._VECTptr->back(),n))
      return true;
  return false;
}
// the term f at n=m in decimals: in floats first ((1-1/n)^(n^2) at 42 is exactly a fraction of
// 2900 digits, past giac's limit; minutes on the calculator), exactly if they overflow or
// vanish ((n!)^2/(2n)!: 40! is past the calculator's floats)
static bool term(const giac::gen & f,const giac::gen & n,int m,double & y){
  using namespace giac;
  if (at(f,n,m,y) && y!=0 && y<1e30 && y>-1e30)
    return true;
  const gen e=evf(sbs(f,n,m));
  y=e._DOUBLE_val;
  return e.type==_DOUBLE_ && y==y;
}
// f(n) for n=a..a+200 added from the smallest term (floats lose less); alt: an alternating
// series' value, the partial sums to N-2, N-1, N averaged (1/4, 1/2, 1/4: S-(3t_N+t_N-1)/4, an
// error of 1e-7 for sum((-1)^n/sqrt(n)), 4e-5 for the mean of two)
static bool sum200(const giac::gen & f,const giac::gen & n,int a,bool alt,double & s){
  double t1=0,t2=0,y;
  s=0;
  for (int m=a+200;m>=a;--m){
    if (!term(f,n,m,y))
      return false;
    if (m==a+200)
      t1=y;
    if (m==a+199)
      t2=y;
    s+=y;
  }
  if (alt)
    s-=(3*t1+t2)/4;
  return true;
}
// s less the terms f(k) for k=from..to-1 (a sum from n=to: the closed form's terms before it)
static __attribute__((noinline)) giac::gen less_terms(giac::gen s,const giac::gen & f,const giac::gen & n,int from,int to){
  for (int k=from;k<to;++k)
    s=s-sbs(f,n,k);
  return s;
}
// a power series' closed form by the known patterns (c r^n, c/n, c n, c/n!), factored as the console wrote it;
// 0 if none (steps.cc: the power series' last line)
giac::gen steps_power_closed(const giac::gen & f,const giac::gen & n,int a){
  using namespace giac;
  gen r=power_series(f,n,a);
  if (is_zero(r)) return 0;
  const gen fa=_factor(normal(r,contextptr),contextptr);
  return fa.print(contextptr).find("sqrt")==std::string::npos?fa:normal(r,contextptr); // (20x^2/(4x(1+4x^2)^2): 5x/(4x^2+1)^2; x^3/(1-2x^2) not over sqrt(2))
}
// the largest of |f| at 12 numbers from m on (sin(n), cos(n) in f go up and down)
static double crest(const giac::gen & f,const giac::gen & n,double m){
  double y,t=0;
  for (int i=0;i<12;++i){ if (!at(f,n,m+i,y)) return -1; y=std::abs(y); if (y>t) t=y; }
  return t;
}
// b within 20% of a>0 (its own function: written out in known_sum, clang 22 lost a's high byte, tools/dev/v15_loadcheck.py)
static __attribute__((noinline)) bool steady(double a,double b){ return b-a<0.2*a && a-b<0.2*a; }
static giac::gen known_sum(const giac::gen & g,std::string & msg){
  using namespace giac;
  if (!isv(g,at_sum,4))
    return g;
  const vecteur & v=*g._SYMBptr->feuille._VECTptr;
  const gen & n=v[1],a=v[2];
  if (n.type!=_IDNT || !(v[3]==plus_inf) || a.type!=_INT_)
    return g;
  // cos(n*pi) is (-1)^n (giac leaves it: sum(cos(n*pi)/n) is -ln 2)
  const gen f=sbs(v[0],evl(sym1(at_cos,n*cst_pi)),pow(minus_one,n,contextptr));
  const vecteur ids=lidnt(f);
  if (ids.size()!=1 || !(ids.front()==n)){ // sum(x^n/n,n,1,inf): a power series in x
    gen ps=power_series(f,n,a.val);
    if (is_zero(ps) && ids.size()==2) // the Maclaurin series of sin, cos...
      ps=series_identify(f,n,a.val,ids.front()==n?ids.back():ids.front());
    return is_zero(ps)?g:ps;
  }
  const gen R=sbs(f,spw(minus_one,n),1); // f=(-1)^n*R
  const bool isalt=alternating(f,n),hard=n_power(f,n);
  // decimal tests first: giac's limit took minutes on the calculator (1/(2n)!, ((n-1)/n)^n).
  // The ratio of terms at n=a+5 and a+10: growing terms diverge; shrinking like r^n (r<0.95,
  // not rising toward 1 like 1/n^2's) they converge, no limit needed
  double y1,y2,rt[2];
  int k=0;
  for (;k<2 && term(f,n,a.val+5+5*k,y1) && term(f,n,a.val+6+5*k,y2) && y1!=0;++k)
    rt[k]=y2/y1<0?-y2/y1:y2/y1;
  const bool geo=k==2 && rt[0]<0.95 && rt[1]<0.95 && rt[1]<rt[0]+0.05;
  bool away=k==2 && rt[0]>1.02 && rt[1]>1.02;
  if (!hard && angle_radian(contextptr) && (contains(f,at_sin) || contains(f,at_cos))){ // (2+sin(n))/n^2: below 3/n^2
    vecteur t=mergevecteur(lop(f,at_sin),lop(f,at_cos));
    bool wave=true; // (sin(1/n) goes to 0: none of this)
    for (const_iterateur it=t.begin();it!=t.end();++it){ const gen u=dv(it->_SYMBptr->feuille,n); wave=wave && free_of(u,n) && !is_zero(u); }
    const double c1=crest(f,n,1e2),c2=crest(f,n,1e3),c3=crest(f,n,1e4);
    if (wave && c3>0 && c3<0.08*c2 && c2<0.08*c1){ msg="converges (by comparison with a p-series)"; return g; }
    if (wave && c3>0 && c3<0.8*c2 && c2<0.8*c1) return g; // (the terms go to 0: more is not known)
  }
  if (!geo && !away){
    // the n-th term test, on R for an alternating series: terms that stay away from 0 at
    // n=10^3, 10^4, 10^5 diverge (floats: exact powers of 10^5 are too big), else giac's limit
    double z[3];
    for (k=0;k<3;++k){
      const gen e=evf(sbs(isalt?R:f,n,gen(k?k==1?1e4:1e5:1e3)));
      if (e.type!=_DOUBLE_)
        break;
      z[k]=e._DOUBLE_val<0?-e._DOUBLE_val:e._DOUBLE_val;
    }
    away=k==3 && z[0]>1e-3 && steady(z[0],z[1]) && steady(z[1],z[2]);
    if (!away && !(k==3 && z[2]<z[1] && z[1]<z[0])){ // (shrinking: they go to 0; giac's limit of
      // (n/(n+ln(n)))^n never ended on the calculator)
      const gen L=_limit(makesequence(isalt?R:f,n,plus_inf),contextptr),Le=evf(L);
      away=L.is_symb_of_sommet(at_bounded_function) || L==plus_inf || L==minus_inf || L==unsigned_inf || (Le.type==_DOUBLE_ && Le._DOUBLE_val!=0);
    }
  }
  if (away){
    msg="diverges (the terms do not go to 0)";
    return g;
  }
  const vecteur lv=lvar(R);
  const bool rational=lv.size()==1 && lv.front()==n;
  gen P,Q;
  num_den(R,P,Q);
  const gen dp=ap2(_degree,P,n),dq=ap2(_degree,Q,n);
  if (rational && dp.type==_INT_ && dq.type==_INT_){
    const int p=dq.val-dp.val;
    const gen lq=ap2(_lcoeff,Q,n),c=ap2(_lcoeff,P,n)/lq;
    if (!isalt && p<=1) // like the harmonic series
      return is_positive(c,contextptr)?plus_inf:minus_inf;
    if (!isalt && dp.val==0 && p%2==0 && p<=8 && a.val>=1 && is_zero(ratn(Q-lq*pow(n,p)))){
      static const int zd[]={6,90,945,9450}; // zeta(2k)=pi^(2k)*b/zd: b=1,1,1,1
      return ratn(less_terms(c*pow(cst_pi,p)/zd[p/2-1],R,n,1,a.val));
    }
    if (isalt && p==1 && a.val>=0){ // c/(n+b): -ln(2) for 1/n, pi/4 for 1/(2n+1)
      const gen b=ratn(Q/lq-n);
      if (dp.val==0 && dq.val==1 && is_zero(b) && a.val>=1){
        return less_terms(-c*ln(2,contextptr),f,n,1,a.val);
      }
      if (dp.val==0 && dq.val==1 && b==fraction(1,2) && a.val==0) // c/(n+1/2): c*pi/2
        return ratn(c*cst_pi/2);
    }
    if (p>=2 || isalt){ // a decimal value: 200 terms, then the tail (integral of c/n^p)
      if (!isalt && f.is_symb_of_sommet(at_plus)){ // 1/n-1/(n+1): giac summed each part (both
        const gen s=_sum(makesequence(ratn(f),n,a,plus_inf),contextptr); // diverge);
        if (!contains(s,at_sum)) // as one fraction 1/(n^2+n), 1 (not 1.00001)
          return s;
      }
      double s;
      const int N=a.val+200;
      if (!sum200(f,n,a.val,isalt,s))
        return g;
      if (!isalt){
        const gen ce=evf(c);
        if (ce.type!=_DOUBLE_)
          return g;
        double m=1;
        for (int k=1;k<p;++k)
          m*=N+0.5;
        s+=ce._DOUBLE_val/((p-1)*m);
      }
      return gen(s);
    }
    return g;
  }
  const gen ps=power_series(f,n,a.val); // 3^n/n!: e^3, 1/(2^n*n): ln 2, n/2^n: 2
  if (!is_zero(ps))
    return ps;
  // c*r^n/n!: c*e^r (from 0), 1/n! is e
  const gen cf=ratn(f*sym1(at_factorial,n));
  const gen r=ratn(sbs(cf,n,n+1)/cf);
  if (free_of(r,n) && a.val>=0){
    return ratn(less_terms(sbs(cf,n,0)*exp(r,contextptr),f,n,0,a.val));
  }
  // terms shrinking like r^n, added up to a negligible one: (n!)^2/(2n)! 0.736399, (-1)^n/(2n)!
  // 0.540302 (cos(1))
  if (geo){
    double s=0;
    for (int m=a.val;m<a.val+400 && term(f,n,m,y1);++m){
      s+=y1;
      if (m>a.val+3 && y1!=0 && (y1<0?-y1:y1)<1e-9*(s<0?-s:s))
        return gen(s);
    }
  }
  // the integral test (1/(n*ln(n)) diverges); convergent: 200 terms, then the tail's integral
  if (!isalt && a.val>=1 && !contains(f,at_factorial) && !hard){
    const gen I=_integrate(makesequence(f,n,a,plus_inf),contextptr);
    if (I==plus_inf || I==minus_inf)
      return I;
    if (I.type==_DOUBLE_ || contains(I,at_integrate) || evf(I).type!=_DOUBLE_)
      return g; // (only an exact integral tells: a numeric one may hide a divergence)
    double s;
    const int N=a.val+200;
    if (!sum200(f,n,a.val,false,s))
      return g;
    const gen T=evf(_integrate(makesequence(f,n,gen(N)+fraction(1,2),plus_inf),contextptr));
    if (T.type==_DOUBLE_)
      return gen(s+T._DOUBLE_val);
  }
  double s; // alternating, terms going to 0 (the n-th term test): sum((-1)^n(1-n^(1/n))) -0.18786
  if (isalt && sum200(f,n,a.val,true,s))
    return gen(s);
  return g;
}

// the powers c^n of integers c as one: (-1)^n (-2)^n/(n 2^n) is 1/n, (-2)^n/(n 2^n) is (-1)^n/n. A
// power series' endpoints come typed so (sum((x-1)^n/(n 2^n)) at x=-1 and 3): the first was "summed"
// to 1.1259e15. Each c^n is s t_|c| (s for a negative c), ratnormal cancels them, s^2 is 1.
static __attribute__((noinline)) giac::gen numpows(const giac::gen & f,const giac::gen & n){
  using namespace giac;
  const vecteur ps=lop(f,at_pow);
  vecteur from,to,ts;
  const gen s("np__s",contextptr);
  for (const_iterateur it=ps.begin();it!=ps.end();++it){
    const gen & b=it->_SYMBptr->feuille[0];
    if (!(it->_SYMBptr->feuille[1]==n) || b.type!=_INT_ || !b.val)
      continue;
    char t[12];
    sprintf(t,"np__%d",b.val<0?-b.val:b.val);
    from.push_back(*it);
    to.push_back(b.val<0?s*gen(t,contextptr):gen(t,contextptr));
    ts.push_back(gen(t,contextptr));
  }
  if (from.size()<2)
    return f;
  gen r=sbs(ratn(subst(f,from,to,false,contextptr)),spw(s,2),1);
  for (const_iterateur it=ts.begin();it!=ts.end();++it)
    r=sbs(r,*it,spw(atoi(it->print(contextptr).c_str()+4),n));
  return evl(sbs(r,s,spw(-1,n)));
}

giac::gen steps_telescope(const giac::gen & f,const giac::gen & n,const giac::gen & a,const giac::context * contextptr); // steps.cc
giac::gen steps_int_value(const giac::gen & g,const giac::context * contextptr);
bool steps_no_sum(const giac::gen & f,const giac::gen & n,const giac::context * contextptr);
// sum(c*n^q,n,a,inf) for a non-integer q (1/sqrt(n), (-1)^n/n^(3/2)) before giac sees it:
// giac gave 2.47131 for sum(1/n^(3/2),n,1,inf) (2.61238). +-infinity for p=-q<=1, else a
// decimal (200 terms, then the tail's integral; alternating: the mean of two partial sums).
// Returns 0 if f is not such a power.
static __attribute__((noinline)) giac::gen power_sum(const giac::gen & g){
  using namespace giac;
  if (!isv(g,at_sum,4))
    return 0;
  const vecteur & v=*g._SYMBptr->feuille._VECTptr;
  const gen & n=v[1];
  const gen a=evl(v[2]);
  if (n.type!=_IDNT || !(evl(v[3])==plus_inf) || a.type!=_INT_)
    return 0;
  const gen f=evl(v[0]);
  // n in a power's base and exponent (((n-1)/n)^n, n^n/n!): giac's sum simplifies them at
  // length (minutes on the calculator) for nothing; known_sum (answer_after) gets them as is
  if (n_power(f,n))
    return sym1(at_sum,makesequence(f,n,a,plus_inf));
  if ((isv(f,at_plus,2) || f.is_symb_of_sommet(at_ln)) && !(lvar(f)==vecteur(1,n))){ // (cos(pi/n)-cos(pi/(n+1)): giac left it, or ran on; pi is a name too, below)
    double y;
    int k=0;
    while (k<10 && term(f,n,a.val+k,y)) ++k;
    const gen r=k==10?steps_telescope(f,n,a,contextptr):gen(undef);
    if (!is_undef(r)) return r;
  }
  const vecteur ids=lidnt(f);
  if (ids.size()!=1 || !(ids.front()==n)) // a power series in x with n!: known_sum's (giac's
    return ids.size()==2 && contains(f,at_factorial)?sym1(at_sum,makesequence(f,n,a,plus_inf)):zero; // sum hung)
  const gen R=sbs(f,spw(minus_one,n),1); // f=(-1)^n*R
  const bool isalt=alternating(f,n);
  const vecteur lv=lvar(R);
  if (lv.size()==1 && lv.front()==n) // rational: giac, then known_sum
    return !isalt && steps_no_sum(f,n,contextptr)?sym1(at_sum,makesequence(f,n,a,plus_inf)):zero;
  // c*n^q (1/sqrt(n): q=-1/2): n*R'/R is q (compared at n=10 and 37: ratnormal leaves
  // (-n-2*n)/(2*n) for 1/(sqrt(n)*n)). A p-series: diverges for p=-q<=1, else a decimal
  const gen q=n*dv(R,n)/R;
  const gen q1=evf(sbs(q,n,10)),q2=evf(sbs(q,n,37));
  if (q1.type==_DOUBLE_ && q2.type==_DOUBLE_ && (q1._DOUBLE_val-q2._DOUBLE_val)*(q1._DOUBLE_val-q2._DOUBLE_val)<1e-10 && a.val>=1){
    const double p=-q1._DOUBLE_val;
    const gen c=evf(sbs(R,n,10)*pow(gen(10),gen(p),contextptr));
    if (c.type!=_DOUBLE_)
      return 0;
    if (!isalt && p<=1)
      return c._DOUBLE_val>0?plus_inf:minus_inf;
    if (p<=0) // (-1)^n: the terms do not go to 0 (the mean of two partial sums gave -0.5)
      return 0;
    double s;
    const int N=a.val+200;
    if (!sum200(f,n,a.val,isalt,s))
      return 0;
    return gen(isalt?s:s+c._DOUBLE_val*::pow(N+0.5,1-p)/(p-1));
  }
  // factorials, ln(n), trig of n: known_sum without giac's sum, which simplifies the term at
  // length (a minute on the calculator) and leaves these as they are (n^2/2^n: giac's 6)
  return contains(f,at_factorial) || contains(f,at_ln) || contains(f,at_sin) || contains(f,at_cos) || contains(f,at_tan) || (!isalt && steps_no_sum(f,n,contextptr))?
    sym1(at_sum,makesequence(f,n,a,plus_inf)):zero;
}

// a polynomial (or a constant) times (a x+c)^n, n >= 3: u = a x+c, as textbooks do it: each term k u^j of the
// polynomial written in u (dx = du/a) gives k u^(j+n+1)/(j+n+1), u kept as a x+c. 8x(2x+1)^2026 is
// (2x+1)^2028/1014-2(2x+1)^2027/2027 (giac expanded the power: 49 s and 790 MB on the PC, a crash
// on the calculator), x(2x+1)^5 is (2x+1)^7/56-(2x+1)^6/24, not (192x^7+...)/42. 0 if none.
static __attribute__((noinline)) giac::gen linsub(const giac::gen & f,const giac::gen & x){
  using namespace giac;
  const vecteur fs=isv(f,at_prod,0)?*f._SYMBptr->feuille._VECTptr:vecteur(1,f);
  for (unsigned i=0;i<fs.size();++i){
    const gen & w=fs[i];
    if (!isv(w,at_pow,2))
      continue;
    const gen b=w._SYMBptr->feuille._VECTptr->front(),e=w._SYMBptr->feuille._VECTptr->back();
    gen a,c,r=1,F=0;
    if (e.type!=_INT_ || e.val<3 || b==x || !is_linear_wrt(b,x,a,c,contextptr) || is_zero(a) || !free_of(a,x) || !free_of(c,x))
      continue;
    for (unsigned j=0;j<fs.size();++j) // the other factors: a polynomial of x
      if (j!=i)
        r=r*fs[j];
    if (!free_of(_denom(r,contextptr),x)) continue; // ((x+1)^3/x: coeff gave the bar's)
    const gen u(identificateur(" u"));
    const gen q=ap2(_coeff,expand(sbs(r,x,(u-c)/a)/a,contextptr),u);
    if (q.type!=_VECT || q._VECTptr->empty()) // (5(2x+1)^2026 too: usub's check of it took 48 s)
      continue;
    int j=int(q._VECTptr->size())-1+e.val+1; // the highest power first
    for (const_iterateur it=q._VECTptr->begin();it!=q._VECTptr->end();++it,--j){
      if (!free_of(*it,x) || !free_of(*it,u))
        return 0;
      if (!is_zero(*it))
        F=F+*it*spw(b,j)/j;
    }
    return F;
  }
  return 0;
}

// the integrand F (evaluated) is c*b'(x)*b(x)^e for one of its powers b^e (1/b: e=-1), a
// u-substitution: c*b^(e+1)/(e+1), c*ln|b|; 0 if none. giac found none for
// 10(1-2x^2)(7-3x+2x^3)^(1/4) and took 25-40 s on the calculator for the others (and wrote
// cos(3x)(2+sin(3x))^4's expanded, (2+sin(3x))^5/15); surface areas: 2*pi*x^3*sqrt(1+9x^4) went numeric
static giac::gen usub(const giac::gen & F,const giac::gen & x){
  using namespace giac;
  const vecteur v=mergevecteur(lop(F,at_pow),lop(F,at_inv));
  for (const_iterateur it=v.begin();it!=v.end();++it){
    const bool i=it->is_symb_of_sommet(at_inv);
    gen b=it->_SYMBptr->feuille,e=-1;
    if (!i || b.is_symb_of_sommet(at_pow)){ // b^e, 1/b^n (giac's (2x+3)/(x^2+3x+1)^2)
      const gen p=i?b._SYMBptr->feuille:b;
      if (p.type!=_VECT || p._VECTptr->size()!=2)
        continue;
      e=i?-p._VECTptr->back():p._VECTptr->back();
      b=p._VECTptr->front();
    }
    // (every power is tried, a lone one or a rational function's too: giac took longer on the
    // calculator for 1/sqrt(x+1) from 0 to 3, 2 s, not 0.7 s, or (2x+1)/(x^2+x+5), 5.7 s, not 1.9 s)
    if (b==x || free_of(b,x) || !free_of(e,x))
      continue;
    // F/(b^e*b') constant: in decimals at two points first (ratnormal of each power of a rational
    // function, to no avail, took seconds on the calculator)
    const gen r=F/(*it*derive(b,x,contextptr));
    double r1,r2;
    if (at(r,x,0.3271,r1) && at(r,x,0.7193,r2) && std::abs(r1-r2)>1e-4*std::abs(r1))
      continue;
    const gen q=ratnormal(r,contextptr);
    if (is_undef(q) || !free_of(q,x))
      continue;
    if (is_minus_one(e)) // (ln|x^2+1| is ln(x^2+1))
      return q*ln(abs(b,contextptr),contextptr);
    // b^k/k as written ((x^2+9)^(3/2), not giac's (x^2+9)*sqrt(x^2+9)); -1/(x^2+3x+1)
    const gen k=e+1;
    return q*(is_minus_one(k)?symb_inv(b):sym2(at_pow,b,k))/k;
  }
  return 0;
}

// d/dx of an integral with bounds in x, by the fundamental theorem: f(b(x))*b'(x)-f(a(x))*a'(x).
// giac integrated first: d/dx int(sin(t^2),t,0,x) came out as (i*e^(-i*x^2)-i*e^(i*x^2))/2
static giac::gen ftc(const giac::gen & g){
  using namespace giac;
  if (g.type!=_SYMB)
    return g;
  const gen & a=g._SYMBptr->feuille;
  if (g._SYMBptr->sommet==at_diff && a.type==_VECT && a._VECTptr->size()==2){
    const gen & F=a._VECTptr->front(),x=a._VECTptr->back();
    if (x.type==_IDNT && (F.is_symb_of_sommet(at_integrate) || F.is_symb_of_sommet(at_int)) && F._SYMBptr->feuille.type==_VECT && F._SYMBptr->feuille._VECTptr->size()==4){
      const vecteur & v=*F._SYMBptr->feuille._VECTptr;
      if (v[1].type==_IDNT && !(v[1]==x) && free_of(v[0],x)){
        const gen lo=evl(v[2]),hi=evl(v[3]);
        gen r=0;
        if (!free_of(hi,x))
          r=sbs(v[0],v[1],hi)*dv(hi,x);
        if (!free_of(lo,x))
          r=r-sbs(v[0],v[1],lo)*dv(lo,x);
        return r;
      }
    }
  }
  if (a.type==_VECT){
    vecteur w(*a._VECTptr);
    for (iterateur it=w.begin();it!=w.end();++it)
      *it=ftc(*it);
    return sym1(&g._SYMBptr->sommet,gen(w,a.subtype));
  }
  return sym1(&g._SYMBptr->sommet,ftc(a));
}

static __attribute__((noinline)) giac::gen half_turn(){ return giac::angle_radian(contextptr)?giac::cst_pi:giac::gen(180); }
giac::gen numeric_hard_integrals(const giac::gen & g){
  using namespace giac;
  if (g.type!=_SYMB)
    return g;
  const gen & a=g._SYMBptr->feuille;
  if ((g._SYMBptr->sommet==at_integrate || g._SYMBptr->sommet==at_int) && a.type==_VECT && a._VECTptr->size()==4){
    const vecteur & v=*a._VECTptr;
    // constant bounds: numbers, pi, e (an infinite bound is left to giac)
    if (v[1].type==_IDNT && evalf(v[2],1,contextptr).type==_DOUBLE_ && evalf(v[3],1,contextptr).type==_DOUBLE_ && hard_radicand(v[0],v[1])
        && is_zero(usub(eval(v[0],1,contextptr),v[1]))){
      // numerically, after x = a+(b-a)*sin(pi*t/2)^2: its dx vanishes at both ends and cancels an
      // endpoint singularity (ellipse perimeters: 13.3616 for 13.3649 before)
      const gen a=evalf(v[2],1,contextptr),b=evalf(v[3],1,contextptr),t=gen("t__n",contextptr),h=half_turn();
      const gen x=a+(b-a)*pow(sym1(at_sin,h*t/2),2),dx=(b-a)*cst_pi/2*sym1(at_sin,h*t);
      return sym1(&g._SYMBptr->sommet,makesequence(subst(v[0],v[1],x,false,contextptr)*dx,t,gen(0.0),gen(1.0)));
    }
    return g;
  }
  if (a.type==_VECT){
    vecteur w(*a._VECTptr);
    for (iterateur it=w.begin();it!=w.end();++it)
      *it=numeric_hard_integrals(*it);
    return sym1(&g._SYMBptr->sommet,gen(w,a.subtype));
  }
  return sym1(&g._SYMBptr->sommet,numeric_hard_integrals(a));
}

// An equation typed alone (x^2-4=0, 2x+1=5, sin(x)=1/2) is solved for its only unknown, as an
// online calculator does; x=5 or f(x)=... never get here (equaltosto stores, the input pre-pass
// turns f(x)= into a definition). (DeltaCE) An inequality too: 3x-5<7 is x<4 (giac wrote 7>3x-5).
// Returns the unknown, or 0. No letter free: x, or the only letter, though it holds a value (answer_before
// sets it aside); a function's name (f(2)=4) is no unknown.
static bool inequality(const giac::gen & g){
  using namespace giac;
  return isv(g,at_inferieur_strict,2) || isv(g,at_inferieur_egal,2) || isv(g,at_superieur_strict,2) || isv(g,at_superieur_egal,2);
}
static bool two_inequalities(const giac::gen & g){ // -2<x<5, x>=2 and x<5
  using namespace giac;
  return isv(g,at_and,2) && inequality(g._SYMBptr->feuille[0]) && inequality(g._SYMBptr->feuille[1]);
}
static giac::gen equation_unknown(const giac::gen & g){
  using namespace giac;
  if (!two_inequalities(g) && !g.is_symb_of_sommet(at_equal) && !g.is_symb_of_sommet(at_inferieur_strict) && !g.is_symb_of_sommet(at_inferieur_egal)
      && !g.is_symb_of_sommet(at_superieur_strict) && !g.is_symb_of_sommet(at_superieur_egal))
    return 0;
  vecteur v=lidnt(g),u,held;
  for (unsigned k=0;k<v.size();++k){
    if (v[k]==cst_pi || is_inf(v[k]) || is_undef(v[k]))
      continue;
    const gen e=evl(v[k]);
    if (e==v[k]) // not assigned
      u.push_back(v[k]);
    else if (has_name(v[k],"x"))
      held=vecteur(2,v[k]);
    else if (!e.is_symb_of_sommet(at_program) && held.size()<2)
      held.push_back(v[k]);
  }
  if (u.empty() && !held.empty() && (held.size()==1 || held[0]==held[1]))
    return held[0];
  return u.size()==1?u.front():zero;
}
static void strip_equation_parens(std::string & s);
static __attribute__((noinline)) void by_case(std::string & t,const giac::gen & g){ // g's text added to t
  std::string s=g.print(contextptr);
  strip_equation_parens(s);
  t+=s;
}
static __attribute__((noinline)) giac::gen rel_sym(bool gt,bool eq,const giac::gen & a,const giac::gen & b){ // a > b, or < (eq: or =)
  using namespace giac;
  return sym2(gt?(eq?at_superieur_egal:at_superieur_strict):(eq?at_inferieur_egal:at_inferieur_strict),a,b);
}
// c u > k with u = x^2, sqrt(x) or 1/x, c a letter's multiple or power, k a number: x itself for each sign of c
static __attribute__((noinline)) bool power_cases(const giac::gen & g,const giac::gen & x,std::string & cases){
  using namespace giac;
  const unary_function_ptr & o=g._SYMBptr->sommet;
  const bool gt0=o==at_superieur_strict || o==at_superieur_egal,eq=o==at_superieur_egal || o==at_inferieur_egal;
  const gen D=evl(g._SYMBptr->feuille[0]-g._SYMBptr->feuille[1]);
  { static const unary_function_ptr * const fs[]={at_sin,at_cos,at_tan,at_exp,at_ln}; // (x in one of these: none of the three; simplify took 36 s for a*sin(x)>1 on the calculator)
    for (int i=0;i<5;++i) if (!free_of(gen(lop(D,fs[i])),x)) return false; }
  for (int i=0;i<3;++i){
    const gen u=i==0?gen(symbolic(at_pow,makesequence(x,2))):i==1?gen(symbolic(at_sqrt,x)):gen(symbolic(at_inv,x));
    const gen d4=evl(sbs(D,x,4)),d1=evl(sbs(D,x,1)),c=ratn((d4-d1)/evl(sbs(u,x,4)-1)),k=ratn(c-d1);
    double y,s;
    if (!is_zero(_simplify(D-c*u+k,contextptr)) || !real_of(k,y) || y==0) continue;
    const vecteur ids=lidnt(c);
    if (ids.size()!=1 || !free_name(ids[0]) || !real_of(dv(c,ids[0]),s) || s==0 || !is_zero(sbs(c,ids[0],0))) return false;
    // for u > e, then u < e: e > 0, e < 0 (X: x, R: its value at u = e, @: = when the sign has it); then the letter 0
    static const char * const T[3][6]={
      {"X<@-R or X>@R","every X","-R<@X<@R","no solution","every X","no solution"},
      {"X>@R","X>=0","0<=X<@R","no solution","X>=0","no solution"},
      {"0<X<@R","X<@R or X>0","X<0 or X>@R","R<@X<0","X!=0","no solution"}};
    const char * t[3]; // the letter > 0, < 0, = 0
    for (int j=0;j<3;++j){ const bool pos=(s>0)==!j; t[j]=T[i][j==2?4+((y<0)!=gt0):(gt0==pos?0:2)+((y>0)!=pos)]; }
    for (int j=0;j<3;++j){
      const bool with0=j<2 && !strcmp(t[j],t[2]); // (a<=0: no solution)
      if (j==2 && (!strcmp(t[0],t[2]) || !strcmp(t[1],t[2]))) break;
      std::string r;
      if (j<2){ const gen e=ratn(k/c); by_case(r,i==0?gen(symbolic(at_sqrt,e)):ratn(i==1?e*e:1/e)); }
      if (j) cases+="; ";
      by_case(cases,j<2?rel_sym(!j,with0,ids[0],0):symb_equal(ids[0],0)); cases+=": ";
      for (const char * p=t[j];*p;++p){
        if (*p=='X') cases+=x.print(contextptr);
        else if (*p=='R') cases+=r;
        else if (*p!='@') cases+=*p;
        else if (eq) cases+='=';
      }
    }
    return true;
  }
  return false;
}
static __attribute__((noinline)) giac::gen checked_solve(const giac::gen & g);
static __attribute__((noinline)) void ineq_point(const giac::gen & p,double v,bool holds,giac::vecteur & q,std::vector<double> & vals,std::vector<char> & on,double e);
// sqrt(P)>a, 3*sqrt(P)+1<=2a: P of degree 1, one letter t, to the first power and beside the root only: the root is never negative
static __attribute__((noinline)) bool root_cases(const giac::gen & g,const giac::gen & x,std::string & cases){
  using namespace giac;
  const unary_function_ptr & o=g._SYMBptr->sommet;
  const bool gt=o==at_superieur_strict || o==at_superieur_egal,eq=o==at_superieur_egal || o==at_inferieur_egal;
  const gen D=evl(g._SYMBptr->feuille[0]-g._SYMBptr->feuille[1]);
  const vecteur l=lvar(D);
  gen s=0;
  for (const_iterateur it=l.begin();it!=l.end();++it) if (!free_of(*it,x)){ if (!is_zero(s)) return false; s=*it; }
  const bool pw=isv(s,at_pow,2) && s._SYMBptr->feuille[1]==gen(1)/2;
  if (!pw && !s.is_symb_of_sommet(at_sqrt)) return false;
  const gen P=pw?s._SYMBptr->feuille[0]:s._SYMBptr->feuille,u(identificateur("u_")),h=sbs(D,s,u),c=ratn(dv(h,u)),p=ratn(dv(P,x)),q=ratn(sbs(P,x,0));
  double yc,yp,yq,ys;
  if (!free_of(h,x) || !real_of(c,yc) || yc==0 || !real_of(p,yp) || yp==0 || !real_of(q,yq)) return false;
  const gen m=ratn(-sbs(h,u,0)/c);
  const vecteur ids=lidnt(m);
  if (ids.size()!=1 || !free_name(ids[0])) return false;
  const gen t=ids[0],k=ratn(dv(m,t)),t0=ratn(-sbs(m,t,0)/k);
  if (!real_of(k,ys) || ys==0) return false;
  const bool up=gt==(yc>0),st=!up && !eq; // (root < 0: never, so m = 0 goes with m < 0)
  const gen hi=ratn((m*m-q)/p),lo=ratn(-q/p);
  by_case(cases,rel_sym(ys>0,!st,t,t0)); cases+=": ";
  if (up) by_case(cases,rel_sym(yp>0,eq,x,hi));
  else {
    const bool r=yp>0;
    by_case(cases,r?lo:hi); cases+=r || eq?"<=":"<"; cases+=x.print(contextptr); cases+=!r || eq?"<=":"<"; by_case(cases,r?hi:lo);
  }
  cases+="; "; by_case(cases,rel_sym(ys<0,st,t,t0)); cases+=": ";
  if (up) by_case(cases,rel_sym(yp>0,true,x,lo)); else cases+="no solution";
  return true;
}
static __attribute__((noinline)) giac::gen no_abs(const giac::gen & g,const giac::gen & t,double v){ // |u| as u or -u, by its sign at t=v
  using namespace giac;
  if (g.type==_VECT){ vecteur w=*g._VECTptr; for (iterateur it=w.begin();it!=w.end();++it) *it=no_abs(*it,t,v); return gen(w,g.subtype); }
  if (g.type!=_SYMB) return g;
  const gen f=no_abs(g._SYMBptr->feuille,t,v);
  double y;
  if (g.is_symb_of_sommet(at_abs) && at(f,t,v,y)) return y<0?gen(-f):f;
  return symbolic(g._SYMBptr->sommet,f);
}
// a x^2+x>1, x^2>a: A x^2+B x+C with one letter t in A, B, C. The zeros of A and of the discriminant cut t's line: between them
// x is outside the roots, between them, every x or none; at them the inequality has numbers only
static __attribute__((noinline)) bool quad_cases(const giac::gen & g,const giac::gen & x,std::string & cases,giac::gen & one){ // one: the same for every t (x^2+a*x>3)
  using namespace giac;
  const unary_function_ptr & o=g._SYMBptr->sommet;
  const bool gt=o==at_superieur_strict || o==at_superieur_egal,eq=o==at_superieur_egal || o==at_inferieur_egal;
  const gen D=evl(g._SYMBptr->feuille[0]-g._SYMBptr->feuille[1]);
  const gen C=ratn(sbs(D,x,0)),p=ratn(sbs(D,x,1)-C),m=ratn(sbs(D,x,-1)-C),A=ratn((p+m)/2),B=ratn((p-m)/2);
  if (is_zero(A) || is_undef(A) || !is_zero(_simplify(D-(A*x*x+B*x+C),contextptr))) return false;
  const vecteur ids=lidnt(makevecteur(A,B,C));
  if (ids.size()!=1 || !free_name(ids[0])) return false;
  const gen t=ids[0];
  gen b=B,d=ratn(B*B-4*A*C),a2=2*A; // x = (-b+-sqrt(d))/a2, its 2 cancelled
  if (is_one(_denom(ratn(B/2),contextptr)) && is_one(_denom(ratn(d/4),contextptr))){ b=ratn(B/2); d=ratn(d/4); a2=A; }
  vecteur q;
  std::vector<double> vals;
  std::vector<char> on;
  double y,l,h;
  for (int k=0;k<2;++k){
    const gen & u=k?d:A;
    if (free_of(u,t)) continue;
    const gen s=ap2(_solve,symb_equal(u,0),t);
    if (s.type!=_VECT) return false;
    for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it) if (real_of(*it,y)) ineq_point(ratn(*it),y,true,q,vals,on,1e-5); else if (!lidnt(*it).empty()) return false;
  }
  const int n=vals.size();
  if (n>3) return false;
  const gen root=_simplify(symbolic(at_sqrt,d),contextptr);
  std::vector<std::string> T(2*n+1); // the letter's intervals at even places, the zeros at odd ones
  for (int i=0;i<=2*n;++i){
    std::string & r=T[i];
    if (i&1){
      const gen s=eval(checked_solve(sym2(at_solve,symbolic(o,makesequence(ratn(sbs(D,t,q[i/2])),0)),x)),1,contextptr);
      if (free_of(ratn(sbs(D,t,q[i/2])),x)){ if (!real_of(ratn(sbs(D,t,q[i/2])),y)) return false; r=(eq && y==0) || (gt?y>0:y<0)?"every x":"no solution"; continue; }
      if (s.type!=_VECT) return false;
      if (s._VECTptr->empty()) r="no solution";
      if (!eq && real_of(ratn(sbs(d,t,q[i/2])),y) && y==0 && at(A,t,vals[i/2],l) && l!=0 && (l>0)==gt){ by_case(r,x); r+="!="; by_case(r,ratn(sbs(-b/a2,t,q[i/2]))); continue; }
      for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it){
        if (*it==x){ r="every x"; break; }
        if (!r.empty()) r+=" or ";
        const vecteur w=it->is_symb_of_sommet(at_and)?gen2vecteur(it->_SYMBptr->feuille):vecteur();
        if (w.size()==2){ by_case(r,w[0]._SYMBptr->feuille[1]); r+=eq?"<=":"<"; by_case(r,x); r+=eq?"<=":"<"; by_case(r,w[1]._SYMBptr->feuille[1]); }
        else if (!inequality(*it)) by_case(r,symb_equal(x,*it));
        else { const gen & u=it->_SYMBptr->feuille[0]; const bool sw=!(u==x),up=(it->is_symb_of_sommet(at_superieur_strict) || it->is_symb_of_sommet(at_superieur_egal))!=sw; by_case(r,rel_sym(up,eq,x,sw?u:it->_SYMBptr->feuille[1])); }
      }
      continue;
    }
    const int j=i/2;
    const double v=!n?0.7:!j?vals[0]-0.7:j==n?vals[n-1]+0.7:(vals[j-1]+vals[j])/2;
    double av;
    if (!at(A,t,v,av) || !at(d,t,v,y)) return false;
    const bool out=(av>0)==gt; // (outside the roots)
    if (!n && y<0) return false;
    if (y<0){ r=out?"every x":"no solution"; continue; }
    const gen s=no_abs(root,t,v);
    gen lo=ratn((-b-s)/a2),hi=ratn((-b+s)/a2);
    if (!at(lo,t,v,l) || !at(hi,t,v,h)) return false;
    if (l>h){ const gen w=lo; lo=hi; hi=w; }
    if (is_zero(ratn(hi-lo)) && (n || out!=eq)){ // (one zero whatever t is: a*x^2>0, (x+a)^2>0)
      if (!n){ one=symbolic(eq?at_equal:at_different,makesequence(x,lo)); return true; }
      if (out==eq) r=out?"every x":"no solution";
      else { by_case(r,x); r+=eq?"=":"!="; by_case(r,lo); }
      continue;
    }
    if (!n){ const gen a=rel_sym(!out,eq,x,lo),b=rel_sym(out,eq,x,hi); one=out?gen(makesequence(a,b)):gen(symbolic(at_and,makesequence(a,b))); return true; }
    if (out){ by_case(r,rel_sym(false,eq,x,lo)); r+=" or "; by_case(r,rel_sym(true,eq,x,hi)); }
    else { by_case(r,lo); r+=eq?"<=":"<"; by_case(r,x); r+=eq?"<=":"<"; by_case(r,hi); }
  }
  std::string text;
  int rows=0;
  const std::string tn=t.print(contextptr);
  for (int pass=0;pass<2;++pass) for (int i=2*n;i>=0;--i){ // intervals from the right, then single values
    if (T[i].empty()) continue;
    std::string c;
    const std::string r=T[i];
    bool single=true;
    for (int e=i;e>=0;--e) if (T[e]==r) for (int s=e;;--s) if (!s || T[s-1]!=r){ single=single && s==e && (s&1); e=s; break; }
    if (single!=bool(pass)) continue;
    for (int e=i;e>=0;--e){
      if (T[e]!=r) continue;
      int s=e;
      while (s && T[s-1]==r) --s;
      std::string u;
      if (s==e && (s&1)){ by_case(u,t); u+="="; by_case(u,q[s/2]); }
      else if (!s && e==2*n) return false;
      else if (!s) by_case(u,rel_sym(false,e&1,t,q[e/2]));
      else if (e==2*n) by_case(u,rel_sym(true,s&1,t,q[(s-1)/2]));
      else { by_case(u,q[(s-1)/2]); u+=s&1?"<=":"<"; u+=tn; u+=e&1?"<=":"<"; by_case(u,q[e/2]); }
      c=c.empty()?u:u+" or "+c;
      for (int j=s;j<=e;++j) T[j].clear();
      e=s;
    }
    if (rows++) text+="; ";
    text+=c; text+=": "; text+=r;
  }
  if (rows>6) return false;
  cases=text;
  return true;
}
// "a>0: x>1/a; a=0, b<0: no solution" as math, one row a case: cases(x>1/a,a>0,nosolution,a=0 and b<0) (the math
// display has the words: dname in mathinput.cc)
static __attribute__((noinline)) std::string cases_math(const std::string & t){
  std::string r="cases(",c; // (c: the condition)
  for (const char * p=t.c_str();;){
    const char * e=strchr(p,';'),* m=strstr(p,": ");
    if (!e) e=p+strlen(p);
    if (!m || m>e) return t;
    c.assign(p,m-p); m+=2;
    const size_t k=c.find(", ");
    if (k!=std::string::npos) c=std::string(c,0,k)+" and "+(c.c_str()+k+2);
    const std::string v(m,e-m);
    r+=v=="no solution"?"nosolution":v=="every x"?"everyx":v=="every x in the domain"?"everyxindomain":v.c_str();
    r+=','; r+=c;
    if (!*e) return r+')';
    r+=','; p=e+2;
  }
}
// giac's value v (true, false) of the inequality g is wrong where its sides meet: (x+a)^2>0 is "true", (x+a)^2<=0 "false";
static __attribute__((noinline)) bool edge_lost(const giac::gen & g,const giac::gen & v){
  using namespace giac;
  const unary_function_ptr & o=g._SYMBptr->sommet;
  return v.type==_INT_ && is_one(v)!=(o==at_superieur_egal || o==at_inferieur_egal);
}
static __attribute__((noinline)) bool sides_meet(const giac::gen & g,const giac::gen & x){ // not (x+a)^2+1>0, true everywhere
  const giac::gen s=ap2(giac::_solve,giac::symb_equal(evl(g._SYMBptr->feuille[0]-g._SYMBptr->feuille[1]),0),x);
  return s.type==giac::_VECT && !s._VECTptr->empty() && !giac::has_i(s);
}
// The inequality g with letters besides x: x+a<3 is x<3-a, when x is in it as c x, c a number; with c linear in the
// letters (a*x>1) by its sign, in cases: a>0: x>1/a; a<0: x<1/a, and a=0 where that can hold; else 0, and as (its sides
// evaluated) as typed
// With x in one function only (a*sin(x)>1), the same for that function: a>0: sin(x)>1/a; a<0: sin(x)<1/a
static __attribute__((noinline)) giac::gen letter_inequality(const giac::gen & g0,const giac::gen & x0,giac::gen & as,std::string & cases){
  using namespace giac;
  gen g=g0,x=x0,u=0; // (u: the function; x: a name in its place)
  {
    const vecteur l=lvar(evl(g._SYMBptr->feuille[0]-g._SYMBptr->feuille[1]));
    int n=0;
    for (const_iterateur it=l.begin();it!=l.end();++it) if (!free_of(*it,x0)){ ++n; u=*it; }
    if (n==1 && u.type==_SYMB && !u.is_symb_of_sommet(at_pow)){
      x=gen(identificateur("u_"));
      g=symbolic(g0._SYMBptr->sommet,makesequence(sbs(evl(g0._SYMBptr->feuille[0]),u,x),sbs(evl(g0._SYMBptr->feuille[1]),u,x)));
    }
    else u=x0;
  }
  gen one=0;
  if (power_cases(g0,x0,cases) || root_cases(g0,x0,cases) || quad_cases(g0,x0,cases,one)) return as=is_zero(one)?g0:one;
  const bool fn=!(u==x0);
  const unary_function_ptr & o=g._SYMBptr->sommet;
  const gen L=evl(g._SYMBptr->feuille[0]),R=evl(g._SYMBptr->feuille[1]),c=evl(dv(L-R,x));
  double y;
  const gen l0=sbs(L,x,u),r0=sbs(R,x,u);
  as=sym2(&o,l0.type==_SYMB?positive_first(l0):l0,r0.type==_SYMB?positive_first(r0):r0);
  if (!free_of(c,x) || (fn && lidnt(ratn(c)).empty())) return 0; // (sin(x)>b: as typed)
  gen e=ratn(x-(L-R)/c);
  if (!free_of(e,x)) return 0;
  if (e.type==_SYMB) e=positive_first(e);
  const bool gt=o==at_superieur_strict || o==at_superieur_egal,eq=o==at_superieur_egal || o==at_inferieur_egal;
  const vecteur ids=lidnt(ratn(c));
  if (ids.empty()) return real_of(c,y) && y!=0?rel_sym(gt==(y>0),eq,x,e):gen(0);
  bool pos=true;
  gen s=ratn(c),s0=0;
  for (const_iterateur it=ids.begin();it!=ids.end();++it){
    if (!free_name(*it) || !real_of(dv(s,*it),y) || y==0) return 0;
    if (ids.size()==1){ s0=ratn(sbs(s,*it,0)/(-dv(s,*it))); pos=y>0; s=*it; break; } // (-2a+4 > 0: a < 2)
  }
  for (int k=0;k<2;++k){ by_case(cases,rel_sym(!k==pos,false,s,s0)); cases+=": "; by_case(cases,rel_sym(gt==!k,eq,u,e)); cases+=k?"":"; "; } // (c > 0, c < 0)
  gen q=ratn(c*x-(L-R)); // (c = 0: 0 > q, every x or none)
  if (ids.size()==1) q=ratn(sbs(q,s,s0));
  const bool num=real_of(q,y);
  if (!num || (gt?y<0:y>0) || (eq && y==0)){
    cases+="; "; by_case(cases,symb_equal(s,s0));
    if (!num){ cases+=", "; by_case(cases,rel_sym(!gt,eq,q,0)); }
    cases+=": every "; cases+=x0.print(contextptr);
    if (fn && !u.is_symb_of_sommet(at_sin) && !u.is_symb_of_sommet(at_cos) && !u.is_symb_of_sommet(at_exp)) cases+=" in the domain"; // (ln(x), tan(x))
  }
  return as;
}
// Focus: the decimal value of an exact numeric result, shown under it (console_approx), for the
// result printed as console_approx_for
// 862519 rather than 8.62519e5 (6 significant digits, as giac prints, without the exponent)
static void plain_decimal(const giac::gen & g,std::string & out){
  if (g.type!=giac::_DOUBLE_)
    return;
  const double d=g._DOUBLE_val;
  if ((d>=1e5 && d<1e6) || (d<=-1e5 && d>-1e6)){
    char b[16];
    sprintf(b,"%ld",(long)(d+(d>0?0.5:-0.5))); // (%f: no floats in the calculator's printf)
    out=b;
  }
}
static std::string * approx_text;
const char * console_approx_for="";
const char * console_approx(){ return approx_text?approx_text->c_str():""; }
// console_approx_for points into a copy of the printed result (it pointed into a temporary)
static std::string * approx_for;
void set_approx_for(const std::string & s){
  if (!approx_for)
    approx_for=new std::string;
  *approx_for=s;
  console_approx_for=approx_for->c_str();
}
// p/q to sig significant digits, exactly by integer division (the calculator's floats keep 7: s_50 of
// sum((k+1)2^k/3^k) was 8.0, 7.99999983 on paper); "" when too long
static __attribute__((noinline)) std::string exact_dec(const giac::gen & f,int sig,const giac::context * contextptr){
  using namespace giac;
  gen p=f._FRACptr->num,q=f._FRACptr->den;
  if ((p.type!=_INT_ && p.type!=_ZINT) || (q.type!=_INT_ && q.type!=_ZINT)) return ""; // ((1+3i)/2: not integers, iquo's error)
  const bool neg=is_strictly_positive(-p,contextptr)!=is_strictly_positive(-q,contextptr);
  p=abs(p,contextptr); q=abs(q,contextptr);
  int d=sig; // (the decimals: sig less the integer part's digits, more for 0.0000117's zeros)
  const gen t=iquo(p,q);
  for (gen u=t;!is_zero(u) && d>0;u=iquo(u,gen(10))) --d;
  if (is_zero(t)) for (gen u=p*gen(10);is_strictly_greater(q,u,contextptr) && d<40;u=u*gen(10)) ++d;
  const std::string ms=iquo(p*pow(gen(10),gen(d),contextptr)*gen(2)+q,q*gen(2)).print(contextptr); // (rounded)
  const int n=ms.size();
  if (n+d>80) return std::string();
  char buf[96];
  int k=0;
  const char * c=ms.c_str();
  if (neg) buf[k++]='-';
  if (n<=d){ buf[k++]='0'; buf[k++]='.'; for (int i=n;i<d;++i) buf[k++]='0'; for (int i=0;i<n;++i) buf[k++]=c[i]; }
  else { for (int i=0;i<n-d;++i) buf[k++]=c[i]; if (d){ buf[k++]='.'; for (int i=n-d;i<n;++i) buf[k++]=c[i]; } }
  if (d){ while (buf[k-1]=='0') --k; if (buf[k-1]=='.') --k; } // (no trailing zeros)
  buf[k]=0;
  return buf;
}
// A variable that holds a value (5->x) is free inside integrate(f,x), diff, limit, sum..., and as an equation's unknown:
// it is x__h there, a name without a value; unheld writes x again in the answer.
// x holds a value (a function's name, f, is not one)
static bool holds(const giac::gen & x){
  using namespace giac;
  if (x.type!=_IDNT || x==cst_pi) return false;
  const gen e=evl(x);
  return !(e==x) && !e.is_symb_of_sommet(at_program);
}
static giac::gen held_name(const giac::gen & x){ return giac::gen(giac::identificateur(std::string(x._IDNTptr->id_name)+"__h")); }
// g with x as its held name, nothing evaluated (subst made x>2 "true"); a name that holds an expression in x (p = x^2) is that
static giac::gen renamed(const giac::gen & g,const giac::gen & x){
  using namespace giac;
  if (g==x) return held_name(x);
  if (g.type==_IDNT){ if (!holds(g)) return g; const gen e=evl(g); return contains(e,x)?renamed(e,x):g; }
  if (g.type==_SYMB) return g.is_symb_of_sommet(at_program)?g:sym1(&g._SYMBptr->sommet,renamed(g._SYMBptr->feuille,x));
  if (g.type!=_VECT) return g;
  vecteur w(*g._VECTptr);
  for (iterateur it=w.begin();it!=w.end();++it) *it=renamed(*it,x);
  return gen(w,g.subtype);
}
static void unheld(std::string & s){ for (size_t k;(k=s.find("__h"))!=std::string::npos;) s.erase(k,3); }
static giac::gen unheld(const giac::gen & g){ // (names that are a text, the series' "0<=x__h<2", and giac's messages too)
  using namespace giac;
  if (g.type==_IDNT || g.type==_STRNG){
    std::string t=g.type==_IDNT?std::string(g._IDNTptr->id_name):*g._STRNGptr;
    if (t.find("__h")==std::string::npos) return g;
    unheld(t);
    return g.type==_IDNT?gen(identificateur(t)):string2gen(t,false);
  }
  if (g.type==_SYMB) return sym1(&g._SYMBptr->sommet,unheld(g._SYMBptr->feuille));
  if (g.type!=_VECT) return g;
  vecteur w(*g._VECTptr);
  for (iterateur it=w.begin();it!=w.end();++it) *it=unheld(*it);
  return gen(w,g.subtype);
}
// the variables that hold a value in the commands of g, outer ones first, as their held names: in the expression and
// where the variable is named, not in the bounds (integrate(x,x,0,x) is 25/2)
static giac::gen hold_vars(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    vecteur w(*g._VECTptr);
    for (iterateur it=w.begin();it!=w.end();++it) *it=hold_vars(*it);
    return gen(w,g.subtype);
  }
  if (g.type!=_SYMB || g.is_symb_of_sommet(at_program)) return g;
  gen f=g._SYMBptr->feuille;
  if (isv(g,at_of,2) && f[0].type==_IDNT && (!strcmp(f[0]._IDNTptr->id_name,"diffquot") || !strcmp(f[0]._IDNTptr->id_name,"invf") || !strcmp(f[0]._IDNTptr->id_name,"combfg") || !strcmp(f[0]._IDNTptr->id_name,"tangent"))){ // (functions of x)
    const gen x(identificateur("x"));
    return holds(x)?sym2(at_of,f[0],renamed(f[1],x)):g;
  }
  const bool der=g.is_symb_of_sommet(at_derive) || g.is_symb_of_sommet(at_implicitdiff),in=der || g.is_symb_of_sommet(at_integrate) || g.is_symb_of_sommet(at_int);
  const bool des=!strcmp(g._SYMBptr->sommet.ptr()->s,"desolve");
  if (in || des || g.is_symb_of_sommet(at_limit) || g.is_symb_of_sommet(at_sum) || g.is_symb_of_sommet(at_product) || g.is_symb_of_sommet(at_series)
      || g.is_symb_of_sommet(at_taylor) || g.is_symb_of_sommet(at_subst) || g.is_symb_of_sommet(at_solve) || g.is_symb_of_sommet(at_csolve) || g.is_symb_of_sommet(at_fsolve)){
    vecteur v=f.type==_VECT && f.subtype==_SEQ__VECT?*f._VECTptr:vecteur(1,f),xs;
    const bool one=v.size()==1;
    // (f'(x): diff(f) of a function, applied to x)
    if (one && (in || des) && !(v[0].type==_IDNT && evl(v[0]).is_symb_of_sommet(at_program))){ v.push_back(gen(identificateur("x"))); if (des) v.push_back(gen(identificateur("y"))); }
    if (v.size()==2 && g.is_symb_of_sommet(at_implicitdiff)) v.push_back(gen(identificateur("y")));
    for (unsigned i=1;i<v.size() && (i<2 || der || des);++i){
      const vecteur c=v[i].type==_VECT?*v[i]._VECTptr:vecteur(1,v[i]);
      for (const_iterateur it=c.begin();it!=c.end();++it){
        const gen x=isv(*it,at_equal,2)?it->_SYMBptr->feuille[0]:*it;
        if (holds(x) && !equalposcomp(xs,x)) xs.push_back(x);
      }
    }
    for (const_iterateur it=xs.begin();it!=xs.end();++it)
      for (unsigned i=0;i<v.size() && (i<2 || der || des);++i){
        if (i && isv(v[i],at_equal,2)) v[i]=symb_equal(renamed(v[i]._SYMBptr->feuille[0],*it),v[i]._SYMBptr->feuille[1]);
        else if (i && v[i].type==_VECT){
          vecteur w(*v[i]._VECTptr);
          for (iterateur k=w.begin();k!=w.end();++k) *k=isv(*k,at_equal,2)?symb_equal(renamed(k->_SYMBptr->feuille[0],*it),k->_SYMBptr->feuille[1]):renamed(*k,*it);
          v[i]=gen(w,v[i].subtype);
        }
        else v[i]=renamed(v[i],*it);
      }
    if (!xs.empty()) f=gen(v,_SEQ__VECT);
  }
  return sym1(&g._SYMBptr->sommet,hold_vars(f));
}
// a number's decimal value as text, n digits
static std::string dec_text(giac::gen a,int n){
  if (n<6){ // (print has 6 digits always)
    double d=a._DOUBLE_val,p=1,m=1;
    for (;n>1;--n) m*=10;
    while (d!=0 && fabs(d)*p<m) p*=10;
    a=floor(d*p+0.5)/p;
  }
  std::string s=a.print(contextptr);
  plain_decimal(a,s);
  const char * t=s.c_str(),* z=strstr(t,".0"); // 2.0: 2
  if (z && z>t && !z[2]) s.erase(z-t,2);
  return s;
}
// solutions x=..., x=... that are not all whole numbers or fractions: their decimal values, while they fit under the answer
static __attribute__((noinline)) void solutions_approx(const giac::gen & g){
  using namespace giac;
  const vecteur v=g.type==_VECT?*g._VECTptr:vecteur(1,g);
  vecteur d;
  bool hard=false;
  if (v.size()>8) return;
  for (const_iterateur it=v.begin();it!=v.end();++it){
    if (!isv(*it,at_equal,2) || it->_SYMBptr->feuille[0].type!=_IDNT || taille(*it,64)>=64) return;
    const gen & r=it->_SYMBptr->feuille[1];
    { const vecteur ids=lidnt(r); for (const_iterateur jt=ids.begin();jt!=ids.end();++jt) if (holds(*jt)) return; }
    const gen a=evf(r);
    if (a.type!=_DOUBLE_ || is_inf(a) || is_undef(a)) return;
    hard=hard || r.type==_SYMB;
    d.push_back(a);
  }
  for (int n=6;hard && n>3;n-=2){
    std::string s;
    for (const_iterateur it=d.begin();it!=d.end();++it){ if (!s.empty()) s+=", "; s+=dec_text(*it,n); }
    if (int(s.size())<(steps_why?32:46)){ *approx_text=s; return; }
  }
}
void result_approx(const giac::gen & g){
  using namespace giac;
  if (!approx_text)
    approx_text=new std::string;
  approx_text->clear();
  console_approx_for="";
  if (g.type==_VECT || isv(g,at_equal,2)){ solutions_approx(g); return; }
  if (g.type==_INT_ || g.type==_ZINT || g.type==_DOUBLE_ || g.type==_FLOAT_ || g.type==_STRNG || g.type==_VECT
      || taille(g,64)>=64 // (pi/2 has an identifier, pi: evalf below tells numbers from expressions)
      || contains(g,at_sum)) // (evalf would try it numerically: 87 s on a sum known_sum gave up)
    return;
  if (g.type==_CPLX && (g._CPLXptr->type==_INT_ || g._CPLXptr->type==_ZINT) && ((g._CPLXptr+1)->type==_INT_ || (g._CPLXptr+1)->type==_ZINT))
    return; // 5+5i: nothing to add
  { const vecteur ids=lidnt(g); for (const_iterateur it=ids.begin();it!=ids.end();++it) if (holds(*it)) return; } // (2x, not 10 when x holds 5)
  if (fn_tree(g) && free_name(g)) // (no number: x^3-3x, atan(x))
    return;
  if (g.type==_FRAC){ *approx_text=exact_dec(g,10,contextptr); if (!approx_text->empty()) return; } // (10 digits, exact, as the TI-84)
  const gen a=evf(g);
  if (is_inf(a) || (a.type!=_DOUBLE_ && a.type!=_CPLX) || (a.type==_CPLX && (is_undef(*a._CPLXptr) || is_undef(*(a._CPLXptr+1)))))
    return; // (DeltaCE: atan(i) in an antiderivative gave "undef-undefi")
  const int dd=decimal_digits(contextptr);
  decimal_digits(6,contextptr);
  *approx_text=a.print(contextptr);
  decimal_digits(dd,contextptr);
  plain_decimal(a,*approx_text);
  const size_t k=approx_text->find("*i"); // 1.5+0.5*i: 1.5+0.5i
  if (k!=std::string::npos && k+2==approx_text->size())
    approx_text->erase(k,1);
  const char * t=approx_text->c_str(); // 1.0+1.73205i: 1+1.73205i
  const char * z=strstr(t,".0");
  if (z && z>t && isdigit((unsigned char)z[-1]) && (z[2]=='+' || z[2]=='-'))
    approx_text->erase(z-t,2);
}

// Results as textbooks write them: pi/2, x^3/3, sqrt(2)/2, x-x^3/6+O(x^6), e (giac prints
// 1/2*pi, 1/3*x^3, x-1/6*x^3+x^6*order_size(x), exp(1)). Each top-level term (split at + - , =):
// p/q*m -> p*m/q, m*order_size(v) -> O(m); exp(1) -> e. Inside brackets nothing changes.
// Plain chars (uSTL string ops are large and substr(pos) is broken).
// log( typed as a word becomes log10( (outside strings), when buf (capacity cap) has the room
static __attribute__((noinline)) void ti_log10(char * buf,int cap){
  int n=strlen(buf);
  bool str=false;
  for (int i=0;i+4<=n;++i){
    if (buf[i]=='"')
      str=!str;
    const bool l10=!strncmp(buf+i,"log10(",6); // (the log key's)
    if (str || (!l10 && strncmp(buf+i,"log(",4)) || (i && (isalnum((unsigned char)buf[i-1]) || buf[i-1]=='_')))
      continue;
    // (DeltaCE) log(8,2), the TI's logBASE: base 2 (logb); log10(8,2) was the log of each, 2 answers
    int depth=0,comma=0;
    for (int j=i+(l10?6:4);j<n && depth>=0 && !comma;++j){
      if (buf[j]=='(' || buf[j]=='[') ++depth;
      else if (buf[j]==')' || buf[j]==']') --depth;
      else if (buf[j]==',' && !depth) comma=1;
    }
    if (l10){ // the log key, then a comma (the 2D editor shows log with its base): logb too
      if (comma){
        memmove(buf+i+4,buf+i+5,n-i-4); // "log" + "b" + "(..."
        buf[i+3]='b';
        --n;
      }
      i+=4;
      continue;
    }
    if (n+3>cap)
      return;
    if (comma){
      memmove(buf+i+4,buf+i+3,n-i-2); // "log" + "b" + "(..."
      buf[i+3]='b';
      n+=1;
      i+=4;
      continue;
    }
    memmove(buf+i+5,buf+i+3,n-i-2); // "log" + "10" + "(..."
    buf[i+3]='1';
    buf[i+4]='0';
    n+=2;
    i+=5;
  }
}

static bool word_char(char c){ return isalnum((unsigned char)c) || c=='_'; }

// Riemann sums use i as the index, sum((i/n)^2/n,i,1,n), but giac's i is sqrt(-1) ("please use a
// valid identifier name"). In a sum(, product( or seq( whose index is i, i becomes k (or j, m:
// a letter the call does not use). Same length: no room needed.
static __attribute__((noinline)) void sum_index_i(char * buf){
  const int n=strlen(buf);
  for (int i=0;i<n;++i){
    const int L=!strncmp(buf+i,"sum(",4)?4:!strncmp(buf+i,"seq(",4)?4:!strncmp(buf+i,"product(",8)?8:0;
    if (!L || (i && word_char(buf[i-1])))
      continue;
    int depth=0,c1=-1,c2=-1,end=-1;
    for (int j=i+L;j<n && end<0;++j){
      const char c=buf[j];
      if (c=='(' || c=='[' || c=='{')
        ++depth;
      else if (c==')' || c==']' || c=='}'){
        if (!depth)
          end=j;
        --depth;
      }
      else if (c==',' && !depth){
        if (c1<0) c1=j; else if (c2<0) c2=j;
      }
    }
    if (c1<0 || end<0)
      continue;
    int a=c1+1;
    while (buf[a]==' ') ++a;
    int b=a+1;
    while (buf[b]==' ') ++b;
    if (buf[a]!='i' || (b!=(c2>=0?c2:end) && buf[b]!='=')) // the index: i, or i=1..n
      continue;
    char name=0;
    for (const char * c="kjm";*c && !name;++c){
      name=*c;
      for (int j=i+L;j<end;++j)
        if (buf[j]==*c && !word_char(buf[j-1]) && !word_char(buf[j+1]))
          name=0;
    }
    for (int j=i+L;name && j<end;++j)
      if (buf[j]=='i' && !word_char(buf[j-1]) && !word_char(buf[j+1]))
        buf[j]=name;
  }
}

// desolve's constants c_0, c_1 as textbooks write them: C1, C2 (plain C: uSTL's substr bites)
__attribute__((noinline)) void textbook_constants(std::string & str){
#ifndef WITH_DESOLVE
  return; // (no differential equations in this build)
#endif
  const char * s=str.c_str();
  if (!strstr(s,"c_"))
    return;
  const int n=strlen(s);
  char * out=(char *)malloc(n+1);
  if (!out)
    return;
  int k=0;
  for (int i=0;i<n;){
    const bool word=i==0 || !(isalnum((unsigned char)s[i-1]) || s[i-1]=='_');
    if (word && s[i]=='c' && s[i+1]=='_' && s[i+2]>='0' && s[i+2]<='9'){
      int j=i+2,v=0;
      while (j<n && s[j]>='0' && s[j]<='9') v=10*v+(s[j++]-'0');
      if (!(j<n && (isalnum((unsigned char)s[j]) || s[j]=='_'))){
        k+=sprintf(out+k,"C%d",v+1);
        i=j;
        continue;
      }
    }
    out[k++]=s[i++];
  }
  out[k]=0;
  str=out;
  free(out);
}

__attribute__((noinline)) void textbook(std::string & str){
  const char * s=str.c_str();
  const int n=strlen(s);
  if (n>=1024 || (!strchr(s,'/') && !strstr(s,"order_size(") && !strstr(s,"exp(1)")))
    return;
  char * out=(char *)malloc(2*n+1); // p/q/m -> p/(q*m) adds 2 chars per term
  if (!out)
    return;
  int k=0;
  for (int i=0,j;i<n;i=j){
    if (s[i]==',' || s[i]=='='){ // a separator: kept
      out[k++]=s[i];
      j=i+1;
      continue;
    }
    int d=0;
    j=i+(s[i]=='+' || s[i]=='-');
    for (;j<n;++j){ // the term ends at a top-level + - , = (not an exponent's or a factor's sign)
      const char c=s[j];
      if (c=='(' || c=='[') ++d;
      else if (c==')' || c==']') --d;
      else if (!d && (c==',' || c=='=' || ((c=='+' || c=='-') && !strchr("^*/(e=,",s[j-1])))) break;
    }
    int t=i,e=j; // the term without its sign: s[t,e)
    char sg=0;
    if (s[t]=='+' || s[t]=='-') sg=s[t++];
    const char * o=strstr(s+t,"order_size(");
    if (o && o<s+e){ // m*order_size(v) -> O(m)
      const int m=o>s+t && o[-1]=='*'?int(o-s)-1:t;
      if (k && out[k-1]!=',' && out[k-1]!='=') out[k++]='+';
      out[k++]='O'; out[k++]='(';
      if (m==t) out[k++]='1';
      else { memcpy(out+k,s+t,m-t); k+=m-t; }
      out[k++]=')';
      continue;
    }
    if (sg) out[k++]=sg;
    int a=t,b;
    while (a<e && s[a]>='0' && s[a]<='9') ++a;
    if (a>t && a<e && s[a]=='/'){
      for (b=a+1;b<e && s[b]>='0' && s[b]<='9';++b) ;
      if (b>a+1 && b<e && s[b]=='*'){ // 1/6*x^3 -> x^3/6, 3/40*x^5 -> 3*x^5/40
        if (!(a==t+1 && s[t]=='1')){ memcpy(out+k,s+t,a-t); k+=a-t; out[k++]='*'; }
        memcpy(out+k,s+b+1,e-b-1); k+=e-b-1;
        out[k++]='/';
        memcpy(out+k,s+a+1,b-a-1); k+=b-a-1;
        continue;
      }
      if (b>a+1 && b<e && s[b]=='/'){ // 1/8/tan(2*x^4) -> 1/(8*tan(2*x^4))
        memcpy(out+k,s+t,a+1-t); k+=a+1-t;
        out[k++]='(';
        memcpy(out+k,s+a+1,b-a-1); k+=b-a-1;
        out[k++]='*';
        memcpy(out+k,s+b+1,e-b-1); k+=e-b-1;
        out[k++]=')';
        continue;
      }
    }
    memcpy(out+k,s+t,e-t); k+=e-t;
  }
  out[k]=0;
  for (char * p=out;(p=strstr(p,"exp(1)"));) // e^1 -> e (not inside a longer name: myexp(1))
    if (p>out && ((p[-1]>='a' && p[-1]<='z') || (p[-1]>='A' && p[-1]<='Z') || p[-1]=='_' || (p[-1]>='0' && p[-1]<='9')))
      p+=6;
    else {
      *p='e';
      memmove(p+1,p+6,strlen(p+6)+1);
      ++p;
    }
  str=out;
  free(out);
}

// giac prints each right side of x=... (and x<..., and the left one of (a*x)>1) in parentheses: drops them when they
// enclose the whole side
static __attribute__((noinline)) void strip_equation_parens(std::string & s){
  for (size_t i=0;i+1<s.size();++i){
    const bool left=!i && s[0]=='(';
    if (!left && (!strchr("=<>",s[i]) || s[i+1]!='('))
      continue;
    size_t j=i+!left;
    int d=0;
    for (;j<s.size();++j){
      if (s[j]=='(' || s[j]=='[') ++d;
      else if ((s[j]==')' || s[j]==']') && --d==0) break;
    }
    if (j<s.size() && (left?j+1<s.size() && strchr("<>",s[j+1]):j+1==s.size() || s[j+1]==',' || s[j+1]==']')){
      s.erase(j,1);
      s.erase(i+!left,1);
    }
  }
}

// 0.5>x: x<0.5
static giac::gen x_first(const giac::gen & g,const giac::gen & f,const giac::gen & x){
  using namespace giac;
  const bool st=isv(g,at_superieur_strict,2);
  if ((st || isv(g,at_superieur_egal,2)) && f[1]==x)
    return sym2(st?at_inferieur_strict:at_inferieur_egal,x,f[0]);
  return sym1(&g._SYMBptr->sommet,f);
}
// x>c or x<c, c given in how=[x,c]: with c itself (sin's rounded bound 1e-26: how=[x], 0 for it)
static giac::gen bound_node(const giac::gen & g,const giac::gen & f,const giac::gen & how){
  using namespace giac;
  const bool st=g._SYMBptr->sommet==at_superieur_strict || g._SYMBptr->sommet==at_inferieur_strict;
  const bool gt=g._SYMBptr->sommet==at_superieur_strict || g._SYMBptr->sommet==at_superieur_egal;
  const bool ineq=st || gt || g._SYMBptr->sommet==at_inferieur_egal;
  if (ineq && f.type==_VECT && f._VECTptr->size()==2){
    const vecteur & h=*how._VECTptr;
    if (h.size()==2 && st && ((f[0]==h[0] && f[1]==h[1]) || (f[0]==h[1] && f[1]==h[0])))
      return sym2(gt?at_superieur_egal:at_inferieur_egal,f[0],f[1]);
    vecteur v=*f._VECTptr;
    for (int k=0;h.size()==1 && k<2;++k)
      if (v[1-k]==h[0] && v[k].type==_DOUBLE_ && std::abs(v[k]._DOUBLE_val)<1e-12)
        v[k]=0;
    return symbolic(g._SYMBptr->sommet,gen(v,f.subtype));
  }
  return sym1(&g._SYMBptr->sommet,f);
}
// the solutions w with each x=c that ends an open interval of them taken into it (abs(x)=x: x>=0)
static __attribute__((noinline)) void close_intervals(giac::vecteur & w,const giac::gen & x){
  using namespace giac;
  for (unsigned i=0;i<w.size() && w.size()>1;++i){
    if (!isv(w[i],at_equal,2) || !(w[i]._SYMBptr->feuille[0]==x))
      continue;
    const gen how=makevecteur(x,w[i]._SYMBptr->feuille[1]);
    bool in=false;
    for (unsigned j=0;j<w.size();++j){
      if (j==i || w[j].is_symb_of_sommet(at_equal))
        continue;
      const gen c=map_nodes(w[j],bound_node,how);
      if (!(c==w[j])){ w[j]=c; in=true; }
    }
    if (in)
      w.erase(w.begin()+i--);
  }
}
static giac::gen solutions_as_equations(const giac::gen & s,const giac::gen & x){
  using namespace giac;
  if (s.type!=_VECT || s._VECTptr->empty())
    return s;
  vecteur w;
  for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it) // an inequality's
    w.push_back(contains(*it,x)?map_nodes(*it,x_first,x):symb_equal(x,it->type==_DOUBLE_ && s._VECTptr->size()>1 && std::abs(it->_DOUBLE_val)<1e-12?gen(0):*it)); // solution: as it is
                                                       // (is_constant_wrt: x<=-3 is constant)
  close_intervals(w,x);
  return w.size()==1?w.front():gen(w,_SEQ__VECT);
}
// solve([x+y=3,x-y=1],[x,y]) gives [[2,1]]: x=2, y=1 (several solutions: one list each)
static __attribute__((noinline)) giac::gen system_as_equations(const giac::gen & s,const giac::gen & xs){
  using namespace giac;
  if (s.type!=_VECT || xs.type!=_VECT)
    return s;
  vecteur rows;
  for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it){
    if (it->type!=_VECT || it->_VECTptr->size()!=xs._VECTptr->size())
      return s;
    vecteur r;
    for (unsigned k=0;k<xs._VECTptr->size();++k)
      if (!((*it->_VECTptr)[k]==(*xs._VECTptr)[k])) // (DeltaCE: a free letter, y, is not y=y)
        r.push_back(symb_equal((*xs._VECTptr)[k],(*it->_VECTptr)[k]));
    rows.push_back(gen(r,_SEQ__VECT));
  }
  if (rows.size()==1)
    return rows[0]._VECTptr->size()==1?rows[0]._VECTptr->front():rows[0]; // (x+y=1: x=-y+1, not seq[...])
  for (unsigned k=0;k<rows.size();++k)
    rows[k]=gen(*rows[k]._VECTptr);
  return gen(rows,_SEQ__VECT);
}
// the end of a bound written from s[*a0]: the ')' closing its inequality (the parentheses inside
// it balanced: sqrt(2)/2); *a0 skips one pair around all of it ((-1/3) is -1/3: the end is then
// that pair's ')')
static int bound_end(const char * s,int * a0,int n){
  int a=*a0,d=0;
  for (;a<n;++a)
    if (s[a]=='(') ++d;
    else if (s[a]==')'){ if (!d) break; --d; }
  if (a<n && s[*a0]=='(' && s[a-1]==')'){ // (...) around the whole bound?
    int e=*a0+1;
    for (d=0;e<a-1;++e){ if (s[e]=='(') ++d; else if (s[e]==')' && !d--) break; }
    if (e==a-1){ ++*a0; return a-1; }
  }
  return a;
}
// (x>-2) and (x<2) as -2<x<2 (and <=, >=), in the printed solutions of an inequality
static __attribute__((noinline)) void chain_inequalities(std::string & str){
  const char * s=str.c_str();
  if (!strstr(s," and "))
    return;
  const int n=strlen(s);
  char * out=(char *)malloc(n+1);
  if (!out)
    return;
  int k=0;
  for (int i=0;i<n;){
    // ((v>a) and (v<b)) or (v>a) and (v<b): v a name, a and b without parentheses
    const int p2=s[i]=='(' && s[i+1]=='('?2:s[i]=='('?1:0;
    int j=i+p2,v0=j;
    while (j<n && (isalnum((unsigned char)s[j]) || s[j]=='_')) ++j;
    const int v1=j;
    if (p2 && v1>v0 && (s[j]=='>' || s[j]=='<')){
      const bool gt=s[j]=='>';
      const bool e1=s[j+1]=='=';
      int a0=j+1+e1,a1=bound_end(s,&a0,n),c1=a1+(a0>j+1+e1); // (c1: its inequality's ')')
      const int vl=v1-v0;
      if (c1<n && s[c1]==')' && !strncmp(s+c1+1," and (",6) && !strncmp(s+c1+7,s+v0,vl) && s[c1+7+vl]==(gt?'<':'>')){
        const int bb=c1+8+vl;
        const bool e2=s[bb]=='=';
        int b0=bb+e2,b1=bound_end(s,&b0,n),d1=b1+(b0>bb+e2);
        if (d1<n && s[d1]==')'){
          // gt: a<v<b with v>a, v<b; else v<a and v>b: b<v<a
          const int lo0=gt?a0:b0,lo1=gt?a1:b1,hi0=gt?b0:a0,hi1=gt?b1:a1;
          const bool elo=gt?e1:e2,ehi=gt?e2:e1;
          memcpy(out+k,s+lo0,lo1-lo0); k+=lo1-lo0;
          out[k++]='<'; if (elo) out[k++]='=';
          memcpy(out+k,s+v0,vl); k+=vl;
          out[k++]='<'; if (ehi) out[k++]='=';
          memcpy(out+k,s+hi0,hi1-hi0); k+=hi1-hi0;
          i=d1+1+(p2==2 && s[d1+1]==')');
          continue;
        }
      }
    }
    out[k++]=s[i++];
  }
  out[k]=0;
  str=out;
  free(out);
}

std::string interval_of(const std::string & a,const std::string & b,bool ca,bool cb){
  std::string t(1,ca?char(MI_LCLOSED):'(');
  t+=a; t+=','; t+=b; t+=cb?char(MI_RCLOSED):')';
  return t;
}
// the name s[i..) starts with: its length (0: none)
static int name_len(const char * s){
  int n=0;
  if (isalpha((unsigned char)*s)) while (isalnum((unsigned char)s[n]) || s[n]=='_') ++n;
  return n;
}
// a bound that is a number, or has other letters than the plane's (y<x+1: a region, not an interval)
static bool plain_bound(const std::string & b,const std::string & v){
  if (b.empty()) return false;
  for (const char * p=b.c_str();*p;){
    const int n=name_len(p);
    if (n==1 && strchr("xyzt",*p)) return false;
    if (n && v==std::string(p,n)) return false;
    p+=n?n:1;
  }
  return true;
}
__attribute__((noinline)) std::string interval_text(const char * s){
  std::string out,var,lo,hi; // the interval being written: lo, hi, their ends
  bool cl=false,ch=false,open=false,any=false;
  if (!strpbrk(s,"<>") || strpbrk(s,":![]\"")) return out;
  while (true){
    while (*s==' ') ++s;
    std::string part[3]; // a piece: its parts, the relations between them
    char rel[2]; bool eq[2];
    int k=0,d=0;
    for (;*s && (d || *s!=',');++s){
      if (*s=='(') ++d;
      else if (*s==')') --d;
      if (!d && strchr("<>=",*s)){
        if (k==2) return std::string();
        rel[k]=*s; eq[k]=*s!='=' && s[1]=='='; s+=eq[k]; ++k;
      }
      else part[k]+=*s;
    }
    const std::string & v=part[k==2];
    std::string a="-oo",b="oo";
    bool ca=false,cb=false;
    if (!k || (k==2 && (rel[0]!='<' || rel[1]!='<')) || name_len(v.c_str())!=(int)v.size() || (!var.empty() && v!=var)) return std::string();
    var=v;
    if (k==2){ a=part[0]; b=part[2]; ca=eq[0]; cb=eq[1]; }
    else if (rel[0]=='<'){ b=part[1]; cb=eq[0]; }
    else { a=part[1]; ca=eq[0]; }
    if (!plain_bound(k==1 && rel[0]=='<'?b:a,v) || (k==2 && !plain_bound(b,v))) return std::string();
    const bool pt=k==1 && rel[0]=='=';
    any=any || !pt;
    if (open && hi==a && (ch || ca) && !pt){ hi=b; ch=cb; } // (they touch: x<=0, x>=0 is every x)
    else {
      if (open){ out+=interval_of(lo,hi,cl,ch); out+=char(MI_CUP); open=false; }
      if (pt){ out+='{'; out+=a; out+='}'; if (*s) out+=char(MI_CUP); }
      else { lo=a; hi=b; cl=ca; ch=cb; open=true; }
    }
    if (!*s) break;
    ++s;
  }
  if (open) out+=interval_of(lo,hi,cl,ch);
  return any?out:std::string();
}

// ---- F4's forms: helpers ----
// a sin, cos or tan below a fraction bar: 1/cos(x), sin(x)/(1+cos(x)), cos(x)^-2. tlin and
// texpand make a mess of those (sin(x)/cos(x)^2: 2/(cos(2x)+1)*sin(x)), and a form that puts
// one there (in terms of sin of tan(x)^5: (...)/(15cos(x)sin(x)^4-...)) is no better
static bool trig_below(const giac::gen & g,bool out_of_ln=false){ // (out_of_ln: not inside a ln)
  using namespace giac;
  if (g.type==_VECT){
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
      if (trig_below(*it,out_of_ln))
        return true;
    return false;
  }
  if (g.type!=_SYMB || (out_of_ln && g._SYMBptr->sommet==at_ln))
    return false;
  const gen & f=g._SYMBptr->feuille;
  const bool below=g.is_symb_of_sommet(at_inv) ||
    (g.is_symb_of_sommet(at_pow) && f.type==_VECT && f._VECTptr->size()==2 && (*f._VECTptr)[1].type==_INT_ && (*f._VECTptr)[1].val<0);
  if (below && (contains(f,at_sin) || contains(f,at_cos) || contains(f,at_tan)))
    return true;
  return trig_below(f,out_of_ln);
}
// two forms written with the same characters: the same terms or factors in another order
// (2sin(x)cos(x), 2cos(x)sin(x)). The forms of one result have one value: nothing new
static bool reordered(const std::string & a,const std::string & b){
  if (a.size()!=b.size())
    return false;
  short c[128]={0};
  for (size_t i=0;i<a.size();++i)
    ++c[(unsigned char)a[i]&127];
  for (size_t i=0;i<b.size();++i)
    if (--c[(unsigned char)b[i]&127]<0)
      return false;
  return true;
}
// the decimal form of an expression without its .0: 2.0cos(x)sin(x) is 2cos(x)sin(x), nothing new
static std::string no_point_zero(const std::string & t){
  std::string s;
  for (size_t i=0;i<t.size();++i){
    if (t[i]=='.' && i && t[i-1]>='0' && t[i-1]<='9' && i+1<t.size() && t[i+1]=='0' && (i+2==t.size() || t[i+2]<'0' || t[i+2]>'9')){
      ++i; // skip ".0"
      continue;
    }
    s+=t[i];
  }
  return s;
}
// a multiple angle large enough for texpand to blow up: sin(7x), cos(12*x) (the text as printed)
static bool big_multiple_angle(const std::string & t){
  for (size_t i=0;i+4<t.size();++i){
    if (t.compare(i,4,"sin(") && t.compare(i,4,"cos(") && t.compare(i,4,"tan("))
      continue;
    int k=0;
    for (size_t j=i+4;j<t.size() && t[j]>='0' && t[j]<='9' && k<100;++j)
      k=10*k+(t[j]-'0');
    if (k>6)
      return true;
  }
  return false;
}
// a long text with no + or - outside brackets: x^2*(13x^12+...)/182 cannot be drawn on several
// lines (the forms skip it)
static bool long_one_term(const std::string & t){
  if (t.size()<90)
    return false;
  int d=0;
  for (size_t i=0;i<t.size();++i){
    const char c=t[i];
    if (c=='(' || c=='[') ++d;
    else if (c==')' || c==']') --d;
    else if (i && !d && (c=='+' || c=='-') && !strchr("^*/(e=,",t[i-1])) return false;
  }
  return true;
}

bool steps_is_division(const giac::gen & g,giac::gen * rem,const giac::context * contextptr); // steps.cc: (x^3+1)/(x-2) typed
// ---- F4's forms (answer.h) ----
const char * const answer_form_names[]={"simplified","one fraction","factored","expanded","trig combined","as one cosine","trig expanded","in terms of sin","in terms of cos","in terms of tan","decimal","long division","completed square","mixed number","d/dx: matches the integrand","d/dx of the answer","remainder","logs split"};
static void typed_divide(char * buf); // (below: iquorem(x^3+1,x-2) as a fraction)
const char * answer_forms_input;
static const unsigned char o_plain[]={FORM_CHECK,FORM_CHECKD,FORM_REM,FORM_SIMP,FORM_RAT,FORM_FACT,FORM_SQR,FORM_DIV,FORM_EXPA,FORM_LOGS,FORM_DEC},
  o_number[]={FORM_DEC,FORM_MIX,FORM_SIMP,FORM_RAT,FORM_FACT,FORM_EXPA},
  o_trig[]={FORM_CHECK,FORM_CHECKD,FORM_TLIN,FORM_TCOL,FORM_TEXP,FORM_TSIN,FORM_TCOS,FORM_TTAN,FORM_SIMP,FORM_RAT,FORM_FACT,FORM_EXPA,FORM_DEC};

// tan is the only trig function of g (and it has one): tan identities are quotients by nature,
// 2tan(x)/(1-tan(x)^2) for tan(2x)
static bool tan_only(const giac::gen & g){
  using namespace giac;
  return contains(g,at_tan) && !contains(g,at_sin) && !contains(g,at_cos) && !contains(g,at_sec) && !contains(g,at_csc) && !contains(g,at_cot);
}

// r with its denominator factored when that is not longer (le) or shorter than the expanded one:
// (...)/(2(x^2+1)), tan(x)^4/(tan(x)^2+1)^2
static __attribute__((noinline)) void factor_den(giac::gen & r,bool le){
  using namespace giac;
  const gen d=_denom(r,contextptr);
  if (d.type==_SYMB){
    const gen fd=_factor(d,contextptr);
    if (!bad(fd) && (le?taille(fd,200)<=taille(d,200):taille(fd,200)<taille(d,200))){
      const gen nu=_numer(r,contextptr);
      r=is_one(nu)?symb_inv(fd):symb_prod(nu,symb_inv(fd));
    }
  }
}
// the sin, cos, tan... of g as printed, each once: a trig form must change them (tlin of
// e^x*sin(x)*... only expands; in terms of sin of x*cos(x)-sin(x) is the same)
static void trig_nodes(const giac::gen & g,std::vector<std::string> & v){
  using namespace giac;
  if (g.type==_VECT){
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
      trig_nodes(*it,v);
    return;
  }
  if (g.type!=_SYMB)
    return;
  const unary_function_ptr & u=g._SYMBptr->sommet;
  if (u==at_sin || u==at_cos || u==at_tan || u==at_sec || u==at_csc || u==at_cot){
    const std::string t=g.print(contextptr);
    for (size_t k=0;k<v.size();++k)
      if (v[k]==t)
        return;
    v.push_back(t);
    return;
  }
  trig_nodes(g._SYMBptr->feuille,v);
}
static __attribute__((noinline)) bool same_trig_nodes(const giac::gen & a,const giac::gen & b){
  std::vector<std::string> u,v;
  trig_nodes(a,u);
  trig_nodes(b,v);
  if (u.size()!=v.size())
    return false;
  for (size_t i=0;i<u.size();++i){
    bool found=false;
    for (size_t j=0;j<v.size() && !found;++j)
      found=u[i]==v[j];
    if (!found)
      return false;
  }
  return true;
}
// a sin, cos or tan of something other than a polynomial (sin(cos(x)), cos(ln(x))): tlin and
// texpand turn products of those into sums of sin(x+cos(x)): no textbook form
static bool nested_trig(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
      if (nested_trig(*it))
        return true;
    return false;
  }
  if (g.type!=_SYMB)
    return false;
  const unary_function_ptr & u=g._SYMBptr->sommet;
  if (u==at_sin || u==at_cos || u==at_tan){
    const gen & a=g._SYMBptr->feuille;
    vecteur v=lvar(a); // the non-polynomial parts of the argument
    for (unsigned k=0;k<v.size();++k)
      if (v[k].type==_SYMB)
        return true;
    return false;
  }
  return nested_trig(g._SYMBptr->feuille);
}
// a constant a decimal value tells something about: pi, e, sqrt(2), ln(2) (not 1/3: x^3/3 as
// 0.333333x^3 is no form a textbook shows)
static bool irrational_constant(const giac::gen & g){
  using namespace giac;
  if (g==cst_pi || g.type==_DOUBLE_)
    return true;
  if (g.type==_VECT){
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
      if (irrational_constant(*it))
        return true;
    return false;
  }
  if (g.type!=_SYMB)
    return false;
  if (lidnt(g).empty() && !(g._SYMBptr->sommet==at_inv || g._SYMBptr->sommet==at_neg || g._SYMBptr->sommet==at_prod || g._SYMBptr->sommet==at_plus))
    return true; // sqrt(2), ln(2), e (exp(1)), atan(2)
  return irrational_constant(g._SYMBptr->feuille);
}
// x^0.5 is sqrt(x) in a decimal form (evalf writes 2.0*x^0.5)
static giac::gen half_sqrt(const giac::gen & g,const giac::gen & f,const giac::gen &){
  using namespace giac;
  if (isv(g,at_pow,2) && f._VECTptr->back().type==_DOUBLE_){
    const double e=f._VECTptr->back()._DOUBLE_val;
    if (e==0.5)
      return spw(f._VECTptr->front(),fraction(1,2));
    if (e==-0.5)
      return symb_inv(spw(f._VECTptr->front(),fraction(1,2)));
  }
  return sym1(&g._SYMBptr->sommet,f);
}
static giac::gen normal_args(const giac::gen & g); // (below)
// a term with a denominator: 1/x, x/2, ln(x)/3 (one fraction of a sum of those is a form)
static bool with_denominator(const giac::gen & t){
  using namespace giac;
  if (t.type==_FRAC || t.is_symb_of_sommet(at_inv))
    return true;
  if (isv(t,at_pow,2)){
    const gen & e=t._SYMBptr->feuille._VECTptr->back();
    return (e.type==_INT_ || e.type==_FRAC) && isneg(e);
  }
  if (t.is_symb_of_sommet(at_neg))
    return with_denominator(t._SYMBptr->feuille);
  if (isv(t,at_prod,0)){
    for (const_iterateur it=t._SYMBptr->feuille._VECTptr->begin();it!=t._SYMBptr->feuille._VECTptr->end();++it)
      if (with_denominator(*it))
        return true;
  }
  return false;
}
// what a form is at its top: a sum (expanded), a product of factors depending on x (factored)
// a sum of terms without a sum as a factor (outside functions): x^2*e^x-2x*e^x+2e^x, not
// x*(2+ln(x)^2)-2x*ln(x); and not one denominator under every term (-x^4/(x^6-..)-4x^2/(x^6-..))
static __attribute__((noinline)) bool fully_expanded(const giac::gen & r){
  using namespace giac;
  const gen & t=r.is_symb_of_sommet(at_neg)?r._SYMBptr->feuille:r;
  if (!isv(t,at_plus,0))
    return true;
  const vecteur & w=*t._SYMBptr->feuille._VECTptr;
  gen d0;
  bool same=true;
  for (unsigned k=0;k<w.size();++k){
    const gen & u=w[k].is_symb_of_sommet(at_neg)?w[k]._SYMBptr->feuille:w[k];
    if (isv(u,at_prod,0)){
      for (const_iterateur it=u._SYMBptr->feuille._VECTptr->begin();it!=u._SYMBptr->feuille._VECTptr->end();++it)
        if (it->is_symb_of_sommet(at_plus))
          return false;
    }
    gen d=1; // the denominator as written (denom cancels: x^4/(x^6-2x^4+x^2) gives x^4-2x^2+1)
    if (u.is_symb_of_sommet(at_inv))
      d=u._SYMBptr->feuille;
    else if (isv(u,at_prod,0)){
      for (const_iterateur it=u._SYMBptr->feuille._VECTptr->begin();it!=u._SYMBptr->feuille._VECTptr->end();++it)
        if (it->is_symb_of_sommet(at_inv))
          d=d*it->_SYMBptr->feuille;
    }
    if (!k)
      d0=d;
    else if (!(d==d0))
      same=false;
  }
  return !same || lidnt(d0).empty();
}
static bool top_sum(const giac::gen & r){
  using namespace giac;
  const gen & t=r.is_symb_of_sommet(at_neg)?r._SYMBptr->feuille:r;
  return t.is_symb_of_sommet(at_plus) && t._SYMBptr->feuille.type==_VECT; // (DeltaCE: x/0 is +(oo), one argument)
}
// (factored: two factors with x or more above the bar or below it, or a power of a sum:
// (cos(x)ln|..|+tan(x))/(2cos(x)) is one fraction, not factored)
static bool power_of_sum(const giac::gen & t){
  using namespace giac;
  return isv(t,at_pow,0) && t._SYMBptr->feuille._VECTptr->front().is_symb_of_sommet(at_plus);
}
static void count_factors(const giac::gen & t,int & up,int & down,bool & pw,bool below){
  using namespace giac;
  if (isv(t,at_prod,0)){
    for (const_iterateur it=t._SYMBptr->feuille._VECTptr->begin();it!=t._SYMBptr->feuille._VECTptr->end();++it)
      count_factors(*it,up,down,pw,below);
    return;
  }
  if (t.is_symb_of_sommet(at_inv)){
    count_factors(t._SYMBptr->feuille,up,down,pw,!below);
    return;
  }
  if (lidnt(t).empty())
    return;
  pw=pw || power_of_sum(t);
  ++(below?down:up);
}
static bool top_product(const giac::gen & r){
  using namespace giac;
  const gen & t=r.is_symb_of_sommet(at_neg)?r._SYMBptr->feuille:r;
  int up=0,down=0;
  bool pw=false;
  count_factors(t,up,down,pw,false);
  return pw || up>=2 || down>=2;
}
// every sin, cos, tan... of g is inside a ln (ln|sec(x)+tan(x)|, ln|sin(x)|): its trig and
// algebra forms only rewrite the inside of the log, slowly (10 s on the calculator); in terms of
// sin and cos is the one that tells something: ln|(sin(x)+1)/cos(x)|
static bool trig_out_of_ln(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
      if (trig_out_of_ln(*it))
        return true;
    return false;
  }
  if (g.type!=_SYMB || g._SYMBptr->sommet==at_ln)
    return false;
  const unary_function_ptr & u=g._SYMBptr->sommet;
  if (u==at_sin || u==at_cos || u==at_tan || u==at_sec || u==at_csc || u==at_cot)
    return true;
  return trig_out_of_ln(g._SYMBptr->feuille);
}
// a power with the variable in its exponent (2^x): its decimal form is exp(0.693147x)
static bool var_exponent(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
      if (var_exponent(*it))
        return true;
    return false;
  }
  if (g.type!=_SYMB)
    return false;
  if (g._SYMBptr->sommet==at_pow && g._SYMBptr->feuille.type==_VECT && g._SYMBptr->feuille._VECTptr->size()==2 && !lidnt(g._SYMBptr->feuille._VECTptr->back()).empty())
    return true;
  return var_exponent(g._SYMBptr->feuille);
}
// The functions of g (ln(...), |...|, sin(...), sec(...), e^(...), atan(...)...) as names: one
// fraction, factored and expanded then work on the algebra around them, as their names say, and
// fast (factor of (sec(x)tan(x)+ln|sec(x)+tan(x)|)/2 took 0.3 s on the PC, minutes on the
// calculator, to write 1/cos(x)); expanded keeps sec(x)tan(x)/2+ln|sec(x)+tan(x)|/2
static void function_nodes(const giac::gen & g,giac::vecteur & from,bool trig){
  using namespace giac;
  if (g.type==_VECT){
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
      function_nodes(*it,from,trig);
    return;
  }
  if (g.type!=_SYMB)
    return;
  const unary_function_ptr & u=g._SYMBptr->sommet;
  if (u==at_plus || u==at_prod || u==at_neg || u==at_inv || u==at_pow
      || (trig && (u==at_sin || u==at_cos || u==at_tan || u==at_sec || u==at_csc || u==at_cot))){
    function_nodes(g._SYMBptr->feuille,from,trig);
    return;
  }
  if (lidnt(g).empty()) // a number: sqrt(2), ln(2)
    return;
  for (unsigned k=0;k<from.size();++k)
    if (from[k]==g)
      return;
  from.push_back(g);
}
// 1/cos(u) as sec(u), 1/sin(u) as csc(u) (giac's eval writes them so): the algebra forms of an
// answer written with sec keep it (sec(x)tan(x)/2+ln|sec(x)+tan(x)|/2)
static giac::gen sec_back(const giac::gen & g,const giac::gen & f,const giac::gen &){
  using namespace giac;
  if (isv(g,at_pow,2) && f._VECTptr->back().type==_INT_ && f._VECTptr->back().val<0){
    const int k=-f._VECTptr->back().val; // cos(x)^-1 (trig_powers): 1/cos(x), sec(x)
    const gen h=k==1?f._VECTptr->front():spw(f._VECTptr->front(),k);
    return sec_back(sym1(at_inv,h),h,0);
  }
  if (g._SYMBptr->sommet==at_inv && isv(f,at_prod,0)){
    vecteur w(*f._SYMBptr->feuille._VECTptr); // giac's 1/(5cos(x)^5): sec(x)^5/5
    for (iterateur it=w.begin();it!=w.end();++it)
      *it=sec_back(sym1(at_inv,*it),*it,0);
    vecteur u,d; // (the secants first: printed 1/(2*csc(1)*ln(x)) for 1/2*csc(1)*ln(x))
    for (iterateur it=w.begin();it!=w.end();++it) (it->is_symb_of_sommet(at_inv)?d:u).push_back(*it);
    if (u.empty()) return sym1(at_inv,f);
    u.insert(u.end(),d.begin(),d.end());
    return seq(u,at_prod);
  }
  if (g._SYMBptr->sommet==at_inv){
    gen b=f,n=1;
    if (isv(f,at_pow,2)){
      b=f._SYMBptr->feuille._VECTptr->front();
      n=f._SYMBptr->feuille._VECTptr->back();
    }
    if (n.type==_INT_ && (b.is_symb_of_sommet(at_cos) || b.is_symb_of_sommet(at_sin))){
      const gen t=symbolic(b.is_symb_of_sommet(at_cos)?at_sec:at_csc,b._SYMBptr->feuille);
      return is_one(n)?t:spw(t,n);
    }
  }
  if (isv(g,at_prod,0)){ // cos(u)*csc(u)^n: cot(u)*csc(u)^(n-1);
    vecteur w(*f._VECTptr);                         // sin(u)*sec(u)^n: tan(u)*sec(u)^(n-1)
    for (unsigned i=0;i<w.size();++i){
      const bool sn=w[i].is_symb_of_sommet(at_sin);
      if (!sn && !w[i].is_symb_of_sommet(at_cos))
        continue;
      const gen & u=w[i]._SYMBptr->feuille;
      for (unsigned j=0;j<w.size();++j){
        gen b=w[j],n=1;
        if (isv(b,at_pow,0)){
          n=b._SYMBptr->feuille._VECTptr->back();
          b=b._SYMBptr->feuille._VECTptr->front();
        }
        if (!b.is_symb_of_sommet(sn?at_sec:at_csc) || !(b._SYMBptr->feuille==u) || n.type!=_INT_ || n.val<1)
          continue;
        w[i]=sym1(sn?at_tan:at_cot,u);
        if (n.val==1)
          w.erase(w.begin()+j);
        else
          w[j]=n.val==2?b:spw(b,n-1);
        return join(w,at_prod);
      }
    }
  }
  return sym1(&g._SYMBptr->sommet,f);
}
static bool trig_out_of_ln(const giac::gen & g); // (below)
// sec_back of g if it leaves no sin or cos ((2-cos(x)^2)*sec(x)^3 mixes them: g as it was)
static giac::gen sec_only(const giac::gen & g){
  using namespace giac;
  const gen r=map_nodes(g,sec_back,0);
  return contains(r,at_sin) || contains(r,at_cos)?g:r;
}
// long division of a rational function of x whose top has at least the bottom's degree: the
// quotient plus the remainder over the divisor, factored as the answers' denominators are
// ((4x^8+8x^3-9)/(x-2) is 4x^7+8x^6+...+544+1079/(x-2)); the quotient alone when it divides
// ((x^4-16)/(x+2), which giac leaves as it is); undef when there is nothing to divide
static giac::gen long_division(const giac::gen & g){
  using namespace giac;
  const vecteur lv=lvar(g);
  if (lv.size()!=1 || lv.front().type!=_IDNT)
    return undef;
  gen n,d;
  num_den(g,n,d);
  if (lidnt(d).empty() && isv(g,at_prod,0)){ // numer and denom cancel:
    gen up=1,down=1; // (x^4-16)/(x+2) as written, not x^3-2x^2+4x-8 over 1
    for (const_iterateur it=g._SYMBptr->feuille._VECTptr->begin();it!=g._SYMBptr->feuille._VECTptr->end();++it){
      if (it->is_symb_of_sommet(at_inv))
        down=down*it->_SYMBptr->feuille;
      else
        up=up*(*it);
    }
    if (!lidnt(down).empty()){
      n=up;
      d=down;
    }
  }
  const gen qr=_quorem(makesequence(n,d,lv.front()),contextptr);
  if (qr.type!=_VECT || qr._VECTptr->size()!=2 || is_zero(qr._VECTptr->front()))
    return undef;
  const gen & q=qr._VECTptr->front();
  if (is_zero(qr._VECTptr->back()))
    return lidnt(d).empty()?undef:q; // (a polynomial: nothing to divide)
  gen fd=_factor(d,contextptr);
  if (bad(fd))
    fd=d;
  vecteur w;
  if (isv(q,at_plus,0))
    w=*q._SYMBptr->feuille._VECTptr;
  else
    w.push_back(q);
  w.push_back(symb_prod(qr._VECTptr->back(),symb_inv(fd)));
  return seq(w,at_plus);
}
// every polynomial of degree 2 in x of g with an x term, its square completed: x^2+6x+5 is
// (x+3)^2-4, 1/(x^2+6x+13) is 1/((x+3)^2+4), sqrt(4x-x^2) is sqrt(4-(x-2)^2); done: one was.
// Below the top, only sums: n*(n+2) stays factored, not (n+1)^2-1. Built in its final order
// (positive_first would take a sum's numbers out: 2(x-1/2)^2+1/2 back to 4x^2-4x+2)
static giac::gen complete_squares(const giac::gen & g,const giac::gen & x,bool top,bool & done){
  using namespace giac;
  if (g.type==_VECT){
    vecteur w(*g._VECTptr);
    for (iterateur it=w.begin();it!=w.end();++it)
      *it=complete_squares(*it,x,false,done);
    return gen(w,g.subtype);
  }
  if (g.type!=_SYMB)
    return g;
  const vecteur lv=lvar(g);
  if ((top || g.is_symb_of_sommet(at_plus)) && lv.size()==1 && lv.front()==x && free_of(_denom(g,contextptr),x) && quadratic_radicand(g,x)){
    const gen d=dv(g,x),a=ratn(dv(d,x)/2);
    const gen b=ratn(sbs(d,x,0));
    if (is_zero(a) || is_zero(b))
      return g; // linear, or no x term (x^2+4): nothing to complete
    const gen h=ratn(b/(2*a)),k=ratn(sbs(g,x,0)-b*b/(4*a));
    const gen s=symb_pow(x+h,2),t=is_one(a)?s:is_minus_one(a)?symb_neg(s):symb_prod(a,s);
    done=true;
    if (is_zero(k))
      return t;
    return isneg(a) && spos(k)?spl(k,t):spl(t,k); // 4-(x-2)^2
  }
  return symbolic(g._SYMBptr->sommet,complete_squares(g._SYMBptr->feuille,x,false,done));
}
static giac::gen completed_square(const giac::gen & g){
  using namespace giac;
  const vecteur ids=lidnt(g);
  if (ids.size()!=1 || ids.front()==cst_pi)
    return undef;
  bool done=false;
  const gen r=complete_squares(g,ids.front(),true,done);
  return done?r:undef;
}
// a fraction a/b with |a|>b as a mixed number: 7/2 is 3+1/2, -7/2 is -3-1/2
static giac::gen mixed_number(const giac::gen & g){
  using namespace giac;
  if (g.type!=_FRAC || (g._FRACptr->num.type!=_INT_ && g._FRACptr->num.type!=_ZINT)) // ((1+3i)/2: not i+(1+i)/2; DeltaCE)
    return undef;
  const gen & d=g._FRACptr->den;
  const bool neg=isneg(g._FRACptr->num);
  const gen n=neg?-g._FRACptr->num:g._FRACptr->num;
  const gen q=ap2(_iquo,n,d),r=ap2(_irem,n,d);
  if (is_zero(q) || is_undef(q) || is_undef(r))
    return undef;
  return neg?spl(-q,-r/d):spl(q,r/d);
}
// cos(atan(3)+2x) as cos(2x+atan(3)): the angle's terms with a letter first
static giac::gen phase_last(const giac::gen & g,const giac::gen & f,const giac::gen &){
  using namespace giac;
  if (g._SYMBptr->sommet==at_cos && isv(f,at_plus,0)){
    vecteur w,c;
    for (const_iterateur it=f._SYMBptr->feuille._VECTptr->begin();it!=f._SYMBptr->feuille._VECTptr->end();++it)
      (lidnt(evf(*it)).empty()?c:w).push_back(*it);
    if (!c.empty()){ const gen k=ratn(seq(c,at_plus)); c.clear(); if (!is_zero(k)) c.push_back(k); } // (pi/2-3*pi/4)
    if (!w.empty()) return sym1(at_cos,seq(mergevecteur(w,c),at_plus));
  }
  return sym1(&g._SYMBptr->sommet,f);
}
static giac::gen form_op(int f,const giac::gen & g){
  using namespace giac;
  if (f==FORM_DIV)
    return long_division(g);
  if (f==FORM_SQR)
    return completed_square(g);
  if (f==FORM_MIX)
    return mixed_number(g);
  if (f==FORM_LOGS)
    return lnexpand(g,contextptr);
  static const unary_function_ptr * const ops[]={at_simplify,at_ratnormal,at_factor,at_expand,at_tlin,at_tcollect,at_texpand,at_trigsin,at_trigcos,at_trigtan,at_evalf};
  // (the trig forms: the other functions as names, the trig ones as they are: in terms of sin of
  // x*tan(x)+ln|cos(x)| rewrote inside the ln too, 4 s per form on the calculator)
  if (f==FORM_SIMP || f==FORM_DEC)
    return (*ops[f])(g,contextptr);
  vecteur from,to;
  const bool trig=f>=FORM_TLIN && f<=FORM_TTAN;
  function_nodes(g,from,trig);
  if (trig && !trig_out_of_ln(g)) // (all the trig inside a log: rewriting there is the point)
    from.clear();
  if (from.empty())
    return (*ops[f])(g,contextptr);
  for (unsigned k=0;k<from.size();++k){
    char b[16];
    sprintf(b,"fn__%u",k);
    to.push_back(gen(b,contextptr));
  }
  const gen r=(*ops[f])(subst(g,from,to,false,contextptr),contextptr);
  if (bad(r))
    return r;
  return subst(r,to,from,false,contextptr);
}
// form k of F's order, computed (once): F.text[k] ("" if the form is not offered), F.form[k]
static __attribute__((noinline)) void form_compute(answer_forms & F,int k){
  using namespace giac;
  F.done[k]=1;
  F.text[k].clear();
  const int f=F.order[k];
  if ((f==FORM_RAT && has_i(F.g)) || (f==FORM_DEC && !F.number && (contains(F.g,at_log10) || F.g.print(contextptr).find("ln(10)")!=std::string::npos))) // (DeltaCE) (-i)/(1-i) for
    return; // 1/2-i/2; log(x)+log(y) in decimals: 0.434294*ln(x)+...
  const gen & g=F.g;
  if (g.type==_VECT && f!=FORM_DEC) return; // a matrix, a vector, solutions: the others are for one expression (poly1[...] as "long division")
  if (f==FORM_CHECK || f==FORM_CHECKD){ // (DeltaCE) the derivative of an antiderivative
    if (!F.chk) return;
    gen d=ratn(dv(g,F.cx));
    if (bad(d)) return;
    // the integrand again: exactly, or (trig identities, ln|x|) at three points
    bool same=is_zero(ratn(d-F.ci));
    if (!same){ // the same values at three points (the calculator's doubles have 7 digits)
      static const double pts[3]={0.618,1.414,2.303};
      same=true;
      for (int i=0;same && i<3;++i){
        const gen a=evf(sbs(d,F.cx,gen(pts[i]))),b=evf(sbs(F.ci,F.cx,gen(pts[i])));
        if (a.type!=_DOUBLE_ || b.type!=_DOUBLE_) same=false;
        else same=fabs(a._DOUBLE_val-b._DOUBLE_val)<=1e-4*(fabs(b._DOUBLE_val)>1?fabs(b._DOUBLE_val):1);
      }
    }
    if ((f==FORM_CHECK)!=same) return;
    gen r=same?F.ci:d;
    if (r.type==_SYMB && taille(r,200)<200) r=positive_first(r);
    r=unheld(r);
    std::string text=r.print(contextptr);
    textbook(text);
    textbook_constants(text);
    F.text[k]=text;
    F.form[k]=r;
    return;
  }
  if (f==FORM_REM){
    if (is_undef(F.rem)) return;
    F.form[k]=F.rem.type==_SYMB?positive_first(F.rem):F.rem;
    F.text[k]=F.form[k].print(contextptr);
    textbook(F.text[k]);
    return;
  }
  // giac's simplify of trig is slow (2.6 s on the calculator for 2sin(x)cos(x)) and gives the tan
  // form (in terms of tan has it) or tan(x/2) messes, except for trig below a bar: sin(x)/(1+cos(x))
  // is tan(x/2)
  if (f==FORM_SIMP && (xcas::has_radical(g) || (F.trig && (!F.below || F.size>12)))) // (and small: 0.26 s
    return; // on the PC for the integral of sec(x)^3, for nothing)
  if ((f==FORM_TLIN || f==FORM_TEXP) && (F.below || nested_trig(g)))
    return;
  if (f==FORM_TEXP && big_multiple_angle(F.orig))
    return;
  if (f==FORM_LOGS && (!contains(g,at_ln) || contains(g,at_log10)))
    return;
  // a big trig answer (1/(sin(x)+cos(x)) integrated): its trig forms took 1 s on the PC (minutes
  // on the calculator) for messes
  if (f>=FORM_TLIN && f<=FORM_TTAN && F.size>60)
    return;
  if (F.trig && !trig_out_of_ln(g) && ((f!=FORM_TSIN && f!=FORM_DEC) || F.size>20)) // (in terms of sin
    return; // of the integral of 1/(sin(x)+cos(x)): 0.2 s on the PC)
  // one fraction: of a sum with a fraction in it (of a product, ratnormal only expands the
  // numerator: (x^2+1)^(3/2)/3 as (x^2*sqrt(x^2+1)+sqrt(x^2+1))/3; of x^2*sin(x)+..., it expands)
  if (f==FORM_RAT && !F.number){
    if (!top_sum(g))
      return;
    const gen & t=g.is_symb_of_sommet(at_neg)?g._SYMBptr->feuille:g;
    bool den=false;
    for (const_iterateur it=t._SYMBptr->feuille._VECTptr->begin();!den && it!=t._SYMBptr->feuille._VECTptr->end();++it)
      den=with_denominator(*it);
    if (!den)
      return;
  }
  // decimal of an expression: not with a variable exponent (2^x: exp(0.693147x)), nor when large
  // (1/(sin(x)+cos(x)) integrated: 2.7 s on the PC)
  if (f==FORM_DEC && !F.number && (var_exponent(g) || F.size>40))
    return;
  const vecteur lv=lvar(g);
  const bool poly=lv.size()==1 && lv.front().type==_IDNT; // a rational function of x
  if (f==FORM_DEC && !F.number && !irrational_constant(g)) // x^3/3 is not 0.333333x^3
    return;
  gen r;
  if (f==FORM_DEC && !lidnt(g).empty()) // 0.0714286x^14, not x^14/14.0; expand only polynomials:
    r=evf(poly?expand(g,contextptr):g); // (expand of ln|..|: 6 s on the PC)
  else
    r=form_op(f,g);
  trace_time(answer_form_names[f]);
  if (f==FORM_FACT && !bad(r))
    r=xcas::merge_sqrt(r,contextptr); // (1-25*x^2)^(3/2), not (5*x+1)*(5*x-1)*sqrt(...)
  trace_time("merge_sqrt");
  if (bad(r))
    return;
  // each form is what its name says: factored is a product (factor of ln|sec(x)+tan(x)| only
  // wrote 1/cos(x)), expanded a sum (expand of 1/(x^2+1)^(3/2) expanded the denominator)
  if ((f==FORM_FACT && !top_product(r)) || (f==FORM_EXPA && !top_sum(r)))
    return;
  if (f==FORM_RAT){ // one fraction over a denominator with x: of rational terms only (not
    vecteur fn;    // ((x-1)ln|x|-(x-1)ln|x-1|-1)/(x-1) for ln|x|-ln|x-1|-1/(x-1))
    function_nodes(g,fn,false);
    if (!fn.empty() && !lidnt(_denom(r,contextptr)).empty())
      return;
  }
  if (f==FORM_RAT && r.type==_SYMB){ // its denominator factored, as the answer's: (...)/(2(x^2+1))
    factor_den(r,true);
  }
  if ((f==FORM_FACT || f==FORM_EXPA) && (strstr(F.orig.c_str(),"sec(") || strstr(F.orig.c_str(),"csc(") || strstr(F.orig.c_str(),"cot(")))
    r=sec_only(r);
  if (f!=FORM_DEC && f!=FORM_SQR && f!=FORM_TCOL && r.type==_SYMB && taille(r,200)<200) // in lowest terms inside functions too (not
    // a completed square: normal of ln((x+3)^2+4) is ln(x^2+6x+13) again)
    r=normal_args(r); // (ln|(sin(x)+1)/cos(x)|, atan((2x-1)/sqrt(3)))
  trace_time("normal_args");
  trace_step(answer_form_names[f],r);
  if (f==FORM_TTAN){
    if (!tan_only(r)) // sin(x) is cos(x)*tan(x): no
      return;
    factor_den(r,false); // tan(x)^4/(tan(x)^2+1)^2, not .../(tan(x)^4+2*tan(x)^2+1)
  }
  const int size=F.size,rsize=taille(r,4*size+64);
  if (F.trig && f==FORM_SIMP && rsize>=size) // kept only when shorter
    return;
  if (f==FORM_SIMP && rsize>=size) // "simplified" is smaller (x*e^x-e^x for e^x*(x-1): expanded)
    return;
  // factored over radicals: (cos(x)+sqrt(2)/2)*(2cos(x)-sqrt(2)) for 2cos(x)^2-1,
  // 2x/((x^2+x*sqrt(2)+1)*(x^2-x*sqrt(2)+1)) for 2x/(1+x^4): no textbook form (factor(...) typed
  // still gives them)
  if (f==FORM_FACT && xcas::has_radical(r) && !xcas::has_radical(g))
    return;
  if (f>=FORM_TSIN && f<=FORM_TTAN && contains(r,at_ln) && trig_below(r,true) && taille(r,4*F.size+64)>F.size)
    return; // ((ln|..|*sin(x)^2-ln|..|-sin(x))/(2sin(x)^2-2) for the integral of sec(x)^3)
  if (f==FORM_EXPA && !fully_expanded(r))
    return;
  if (f==FORM_TCOL){ // one function where there were two (not a*sin(x)+b*cos(x): signs of a and b in the angle)
    std::vector<std::string> u,v;
    trig_nodes(g,u);
    trig_nodes(r,v);
    if (v.size()>=u.size() || contains(r,at_sign))
      return;
  }
  if (f==FORM_LOGS){ // other logarithms, not fewer
    const vecteur u=lop(r,at_ln),v=lop(g,at_ln);
    if (u==v || u.size()<v.size()) return;
  }
  // a trig form that rewrites no trig function only moved the algebra around
  if (f>=FORM_TLIN && f<=FORM_TTAN && same_trig_nodes(g,r))
    return;
  // a trig form that puts trig below a bar (tlin, texpand of tan(x)^5: messes), or a blown-up
  // one, unless shorter; tan identities are quotients (tan(2x), in terms of tan)
  if (f>=FORM_TLIN && f<=FORM_TTAN && rsize>=size && ((trig_below(r) && !F.below && !tan_only(r)) || rsize>4*size+40))
    return;
  // in textbook form, as the answer was: arctan((x+2)/2), C1, 4-x^2; compared as shown
  if (f==FORM_DEC)
    r=map_nodes(r,half_sqrt,0);
  if (f!=FORM_SQR && r.type==_SYMB && taille(r,200)<200 && !contains(r,at_order_size)) // (a completed square: built in order)
    r=positive_first(r);
  if (f==FORM_TCOL)
    r=map_nodes(r,phase_last,0);
  trace_time("positive_first");
  r=unheld(r);
  std::string text=r.print(contextptr);
  textbook(text);
  textbook_constants(text);
  if (f==FORM_DEC && !F.number)
    text=no_point_zero(text); // 0.5*ln(abs(x+1)), not 0.5*ln(abs(x+1.0))
  const size_t eq=text.find("=(");
  if (g.is_symb_of_sommet(at_equal) && eq!=std::string::npos){ // x=((sqrt(2)+1)/2): without the brackets, no new form
    size_t e=eq+1;
    int d=0;
    do d+=text[e]=='('?1:text[e]==')'?-1:0; while (d && ++e<text.size());
    if (e+1==text.size()) text=text.substr(0,eq+1)+text.substr(eq+2,e-eq-2);
  }
  if (long_one_term(text))
    return;
  F.text[k]=text;
  F.form[k]=r;
}

void answer_forms_start(answer_forms & F,const std::string & orig,bool number){
  using namespace giac;
  F.orig=orig;
  // left unevaluated by giac (sum(...), integrate(...)): no forms (evaluating it again for them
  // took 69 s for a sum)
  const bool open=strstr(orig.c_str(),"sum(") || strstr(orig.c_str(),"integrate(") || strstr(orig.c_str(),"limit(");
  // evaluated: ratnormal of the parsed text printed ((x^2)-1)/(x^3+x)
  F.g=open?zero:gen(orig,contextptr);
  { const vecteur ids=lidnt(F.g); // (x=-2.82843 when x holds 5, not 5=-2.82843)
    for (const_iterateur it=ids.begin();it!=ids.end();++it) if (holds(*it)) F.g=renamed(F.g,*it); }
  F.g=evl(F.g);
  F.number=number;
  F.trig=!number && (contains(F.g,at_sin) || contains(F.g,at_cos) || contains(F.g,at_tan));
  F.order=number?o_number:F.trig?o_trig:o_plain;
  F.n=number?sizeof(o_number):F.trig?sizeof(o_trig):sizeof(o_plain);
  if (open)
    F.n=0;
  F.size=taille(F.g,400);
  F.below=F.trig && trig_below(F.g);
  F.rem=undef;
  F.chk=false; // (DeltaCE) an antiderivative: integrate(f,x), int(f,x) or integrate(f) (in x)
  if (!number && !open && answer_forms_input && strlen(answer_forms_input)<400){
    const char * p=answer_forms_input;
    while (*p==' ') ++p;
    const bool in_int=!strncmp(p,"integrate(",10) || !strncmp(p,"int(",4);
    if (in_int || (F.order==o_plain && (strchr(p,'/') || !strncmp(p,"iquorem(",8)))){
      char buf[900];
      strcpy(buf,p);
      typed_divide(buf);
      khicas_implicit_mult(buf,sizeof(buf));
      const gen in=hold_vars(gen(buf,contextptr));
      if (!in_int && !steps_is_division(in.is_symb_of_sommet(at_propfrac)?in._SYMBptr->feuille:in,&F.rem,contextptr)) F.rem=undef;
      if (in.is_symb_of_sommet(at_integrate)){
        const gen & a=in._SYMBptr->feuille;
        if (a.type==_VECT && a._VECTptr->size()==2 && a._VECTptr->back().type==_IDNT){
          F.ci=evl(a._VECTptr->front()); F.cx=a._VECTptr->back(); F.chk=true;
        }
        else if (a.type!=_VECT){ F.ci=evl(a); F.cx=gen(identificateur("x")); F.chk=true; }
      }
    }
  }
  F.text.assign(F.n,std::string());
  F.form.assign(F.n,zero);
  F.done.assign(F.n,0);
  F.seen.clear();
}

int answer_forms_next(answer_forms & F,int k,const std::string & cur,void (*busy)()){
  if (!k){ // a new round
    F.seen.clear();
    F.seen.push_back(F.orig);
  }
  for (++k;k<=F.n;++k){
    if (!F.done[k-1]){
      if (busy)
        busy();
      form_compute(F,k-1);
      if (giac::ctrl_c || giac::interrupted){ // CLEAR, or memory ran out: not this form, the original
        F.text[k-1].clear();
        return 0;
      }
    }
    const std::string & text=F.text[k-1];
    if (text.empty())
      continue;
    // nothing new: the same terms in another order as what is shown or was shown (2.0cos(x)sin(x)
    // is 2cos(x)sin(x))
    const std::string bare=F.order[k-1]==FORM_DEC && !F.number?no_point_zero(text):text;
    bool seen=reordered(text,cur) || reordered(bare,cur);
    for (size_t j=0;!seen && j<F.seen.size();++j)
      seen=reordered(F.seen[j],text) || reordered(F.seen[j],bare);
    if (!seen){
      F.seen.push_back(text);
      return k;
    }
  }
  return 0;
}

// A result as a textbook writes it, inside its functions too: atan((2x-1)/sqrt(3)), not giac's
// atan((x-1/2)/(1/2*sqrt(3))) (ratnormal of the whole leaves a function's argument as it is);
// 2^x*(x*ln(2)-1)/ln(2)^2, not exp(x*ln(2))*(...)
static giac::gen normal_node(const giac::gen & g,const giac::gen & f0,const giac::gen &){
  using namespace giac;
  const unary_function_ptr & u=g._SYMBptr->sommet;
  gen f=f0;
  if (u==at_neg && f.is_symb_of_sommet(at_neg)) // -ln(sqrt(2)/2) is -(-ln(2)/2) below: ln(2)/2
    return f._SYMBptr->feuille;
  if (u==at_ln && isv(f,at_pow,2)){
    const gen & b=f._SYMBptr->feuille._VECTptr->front(),& e=f._SYMBptr->feuille._VECTptr->back();
    const vecteur vb=lidnt(b); // ln(x^2), ln((x-1)^2): 2*ln|x-1| (b linear in one variable)
    if (e.type==_INT_ && e.val>0 && e.val%2==0 && vb.size()==1 && free_of(dv(b,vb.front()),vb.front()))
      return spr(e,sym1(at_ln,sym1(at_abs,b)));
  }
  if (u==at_ln && f.type==_SYMB && lidnt(f).empty()){ // -ln(2)/2, not ln(sqrt(2)/2); ln(sqrt(2)+1), not
    const gen l=sym1(at_ln,xcas::has_radical(f)?safe_normal(f):f),r=ratn(lnexpand(l,contextptr)); // ln(2/sqrt(2)+1)
    return !bad(r) && taille(r,100)<taille(l,100)?r:l;
  }
  if ((u==at_atan || u==at_asin || u==at_acos || u==at_ln || u==at_abs || u==at_exp || u==at_sin || u==at_cos || u==at_tan)
      && f.type==_SYMB && !lidnt(f).empty()){
    const gen r=ratn(f);
    if (!bad(r) && taille(r,200)<taille(f,200))
      f=r;
  }
  if (isv(g,at_pow,2) && f[1].is_symb_of_sommet(at_plus)){ // 2^(x+x): 2^(2x)
    const gen r=ratn(f[1]);
    if (!bad(r) && !r.is_symb_of_sommet(at_plus))
      return spw(f[0],r);
  }
  return symbolic(u,f);
}
static giac::gen normal_args(const giac::gen & g){
  return map_nodes(g,normal_node,0);
}
static giac::gen textbook_powers(const giac::gen & g){
  using namespace giac;
  if (!contains(g,at_exp) || !contains(g,at_ln))
    return g;
  const gen r=_exp2pow(g,contextptr); // exp(x*ln(2)): 2^x
  return bad(r) || taille(r,400)>taille(g,400)?g:r;
}

// giac's antiderivatives -ln(sqrt(x^2+9)-x) (1/sqrt(x^2+9)) and ln|x-sqrt(x^2-4)| are
// ln(x+sqrt(x^2+9)) and -ln|x+sqrt(x^2-4)| up to a constant: ln|sqrt(P)-Q| = ln|c|-ln|sqrt(P)+Q|
// when c = P-Q^2 is a constant (the constant then goes into + C; |..| kept when c<0)
static bool sqrt_of(const giac::gen & s,giac::gen & p){
  using namespace giac;
  if (!isv(s,at_pow,2))
    return false;
  const gen & e=s._SYMBptr->feuille._VECTptr->back();
  if (e.type!=_FRAC || !is_one(e._FRACptr->num) || !(e._FRACptr->den==2))
    return false;
  p=s._SYMBptr->feuille._VECTptr->front();
  return true;
}
static giac::gen ln_conjugate(const giac::gen & g,const giac::gen & f,const giac::gen & x){
  using namespace giac;
  if (g._SYMBptr->sommet==at_ln){
    const gen A=f.is_symb_of_sommet(at_abs)?f._SYMBptr->feuille:f;
    if (isv(A,at_plus,0)){
      const vecteur & v=*A._SYMBptr->feuille._VECTptr;
      for (unsigned k=0;k<v.size();++k){
        gen P,Q,R=0;
        const gen & s=v[k];
        for (unsigned j=0;j<v.size();++j)
          if (j!=k)
            R=R+v[j];
        // sqrt(P)+R with R decreasing (sqrt(P)-x+1: Q=x-1), or R-sqrt(P) with R increasing
        const bool flip=s.is_symb_of_sommet(at_neg) && sqrt_of(s._SYMBptr->feuille,P);
        if (!flip && !sqrt_of(s,P))
          continue;
        const gen a=dv(R,x),ae=evf(a);
        if (!free_of(a,x) || ae.type!=_DOUBLE_ || ae._DOUBLE_val==0 || (ae._DOUBLE_val>0)!=flip)
          break;
        Q=flip?R:-R;
        const gen c=ratn(P-Q*Q),ce=evf(c);
        if (is_zero(c) || !free_of(c,x) || ce.type!=_DOUBLE_)
          break;
        gen B=spl(Q,spw(P,fraction(1,2))); // Q+sqrt(P)
        if (ce._DOUBLE_val<0)
          B=sym1(at_abs,B);
        const gen L=ln(abs(c,contextptr),contextptr),m=sym1(at_neg,sym1(at_ln,B));
        return is_zero(L)?m:spl(L,m);
      }
    }
  }
  if (g._SYMBptr->sommet==at_neg && f.is_symb_of_sommet(at_neg)) // -(-ln(...))
    return f._SYMBptr->feuille;
  return sym1(&g._SYMBptr->sommet,f);
}

// Integration by parts where giac gives up (it left x*sec(x)^2, x*csc(x)^2, x*sec(x)*tan(x),
// x*tan(x)^2 as integrate(...)): f = P*h, P the polynomial factors (degree <= 3), h with an
// antiderivative H: int f = P*H - int P'*H, the last one by giac or by the same rule. undef if not.
static bool poly_in(const giac::gen & t,const giac::gen & x){
  using namespace giac;
  const vecteur lv=lvar(t);
  return lv.size()==1 && lv.front()==x && free_of(_denom(t,contextptr),x);
}
static giac::gen by_parts(const giac::gen & f,const giac::gen & x,int depth){
  using namespace giac;
  if (depth>3)
    return undef;
  const vecteur fac=isv(f,at_prod,0)?*f._SYMBptr->feuille._VECTptr:vecteur(1,f);
  gen P=1,h=1;
  for (unsigned i=0;i<fac.size();++i)
    if (poly_in(fac[i],x) || free_of(fac[i],x))
      P=P*fac[i];
    else
      h=h*fac[i];
  if (free_of(P,x) || is_one(h))
    return undef;
  const gen dg=ap2(_degree,P,x);
  if (dg.type!=_INT_ || dg.val>3)
    return undef;
  gen H=table_integral(sym2(at_integrate,h,x)); // sec(x)tan(x): sec(x) at once
  if (is_zero(H))
    H=ap2(_integrate,h,x);
  if (bad(H) || contains(H,at_integrate))
    return undef;
  const gen R=ratn(dv(P,x)*H);
  gen I=table_integral(sym2(at_integrate,R,x));
  if (is_zero(I))
    I=ap2(_integrate,R,x);
  if (bad(I) || contains(I,at_integrate))
    I=by_parts(R,x,depth+1);
  if (is_undef(I))
    return undef;
  return P*H-I;
}
// x*sec(x)^2, x^2*csc(x)^2...: a polynomial times a function of the table (sec(u)^2...), by parts
// at once (giac took 38 s on the calculator to give up); 0 for anything else
static __attribute__((noinline)) giac::gen parts_table(const giac::gen & g){
  using namespace giac;
  if (!(g.is_symb_of_sommet(at_integrate) || g.is_symb_of_sommet(at_int)) || g._SYMBptr->feuille.type!=_VECT || g._SYMBptr->feuille._VECTptr->size()!=2)
    return 0;
  const gen & x=(*g._SYMBptr->feuille._VECTptr)[1];
  if (x.type!=_IDNT)
    return 0;
  const gen f=evl((*g._SYMBptr->feuille._VECTptr)[0]);
  if (!isv(f,at_prod,0))
    return 0;
  gen P=1,h=1;
  const vecteur & fac=*f._SYMBptr->feuille._VECTptr;
  for (unsigned i=0;i<fac.size();++i)
    if (poly_in(fac[i],x) || free_of(fac[i],x))
      P=P*fac[i];
    else
      h=h*fac[i];
  gen c=1,v=0; // h with sec, csc, tan, cot (negative powers of sin, cos): x*sec(x)tan(x) took 75 s on
  int m=0,n=0; // the calculator; giac's for x^2*cos(x): (x^2-2)sin(x)+2x*cos(x)
  if (free_of(P,x) || (is_zero(table0(sym2(at_integrate,h,x)))
      && !(trig_factor(h,1,x,c,v,m,n) && (m<0 || n<0))))
    return 0;
  if (trig_residue(f,x,contextptr)) // (x*tan(x): none)
    return 0;
  const gen r=by_parts(f,x,0);
  return is_undef(r)?zero:r;
}
// e^(2x)cos(e^x): with t = e^x it is t cos(t), by parts; undef: not one of these
static __attribute__((noinline)) giac::gen by_exp(const giac::gen & f,const giac::gen & x){
  using namespace giac;
  vecteur es=lop(f,at_exp),ks(1,1);
  if (es.empty()) return undef;
  for (unsigned i=0;i<es.size();++i){ // e^x, then each e^(kx) there, e^(-kx) too (e^(4x) sin(e^(2x)): t=e^(2x))
    const gen a=es[i]._SYMBptr->feuille,k=evl(dv(a,x));
    if (!free_of(k,x)){ const vecteur in=lop(a,at_exp); for (const_iterateur it=in.begin();es.size()<12 && it!=in.end();++it) es.push_back(*it); }
    else if (!is_zero(k) && is_zero(sbs(a,x,0))){ ks.push_back(k); ks.push_back(evl(-k)); }
  }
  const gen t(identificateur("t_"));
  for (unsigned i=0;i<ks.size();++i){
    const gen & k=ks[i];
    if (std::find(ks.begin(),ks.begin()+i,k)!=ks.begin()+i) continue;
    const gen h=_simplify(evl(sbs(expexpand(f,contextptr),x,symbolic(at_ln,t)/k))/t,contextptr);
    if (!free_of(h,x) || lop(h,at_ln).size() || lop(h,at_exp).size()) continue;
    const gen F=by_parts(h,t,0);
    if (!is_undef(F) && !contains(F,at_integrate)) return evl(sbs(F,t,symbolic(at_exp,k*x))/k);
  }
  return undef;
}
// giac's integrate(...) left as is, done by parts: an antiderivative, or a definite integral
// (the antiderivative at the bounds, when it agrees with the integral computed numerically: a
// pole between the bounds makes it wrong; else the numeric value)
static __attribute__((noinline)) giac::gen integrate_by_parts(const giac::gen & in,const giac::gen & g){
  using namespace giac;
  if (!in.is_symb_of_sommet(at_integrate) && !in.is_symb_of_sommet(at_int))
    return g;
  const gen & a=in._SYMBptr->feuille;
  if (a.type!=_VECT || (a._VECTptr->size()!=2 && a._VECTptr->size()!=4) || (*a._VECTptr)[1].type!=_IDNT)
    return g;
  const vecteur & v=*a._VECTptr;
  const gen fe=evl(v[0]);
  gen F=trig_residue(fe,v[1],contextptr)?undef:by_parts(fe,v[1],0);
  if (is_undef(F)) F=by_exp(fe,v[1]);
  if (v.size()==2)
    return is_undef(F)?g:F;
  const gen lo=evl(v[2]),hi=evl(v[3]),le=evf(lo),he=evf(hi);
  if (le.type!=_DOUBLE_ || he.type!=_DOUBLE_)
    return g;
  const gen num=evf(_integrate(makesequence(evl(v[0]),v[1],le,he),contextptr));
  if (num.type!=_DOUBLE_)
    return g;
  if (!is_undef(F)){
    const gen ex=ratn(sbs(F,v[1],hi)-sbs(F,v[1],lo)),exe=evf(ex);
    if (exe.type==_DOUBLE_ && fabs(exe._DOUBLE_val-num._DOUBLE_val)<1e-4*(1+fabs(num._DOUBLE_val))) // (7-digit floats)
      return ex;
  }
  return num;
}

// A sum of fractional powers of x (the power rule's answers) in textbook form: -7x^(5/2)+4x^(1/3)/3
// +28/(9x^(5/9)), not -x^3/sqrt(x)-6x^(5/2)+28x^(1/3)/(9x^(8/9))+x/(3x^(2/3))+x^(1/3) (giac keeps
// x^(4/9) as (x^(1/9))^4 and never mixes roots; its normal does, slowly). x = t^L, L the lcm of
// the roots' indices, makes every power an integer power of t: expand collects them, and t^k is
// x^(k/L) again. pow_den: L, or 0 if g has more than numbers and powers of x
static int pow_den(const giac::gen & g,const giac::gen & x){
  using namespace giac;
  if (g==x || g.type==_INT_ || g.type==_ZINT || g.type==_FRAC)
    return 1;
  if (g.type==_VECT){
    int L=1;
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it){
      const int d=pow_den(*it,x);
      if (!d || (L=L/gcd(L,d)*d)>360)
        return 0;
    }
    return L;
  }
  if (g.type!=_SYMB)
    return 0;
  const unary_function_ptr & u=g._SYMBptr->sommet;
  const gen & f=g._SYMBptr->feuille;
  if (u==at_plus || u==at_prod || u==at_neg || u==at_inv)
    return pow_den(f,x);
  if (u==at_pow && f.type==_VECT && f._VECTptr->size()==2){
    const gen & b=f._VECTptr->front(),& e=f._VECTptr->back();
    if (e.type==_INT_)
      return pow_den(b,x);
    if (e.type==_FRAC && b==x && e._FRACptr->den.type==_INT_)
      return e._FRACptr->den.val;
  }
  return 0;
}
static giac::gen pow_to(const giac::gen & g,const giac::gen & x,const giac::gen & t,int L,bool back){
  using namespace giac;
  if (!back && g==x)
    return spw(t,L);
  if (back && g==t)
    return spw(x,fraction(1,L));
  if (g.type==_VECT){
    vecteur w(*g._VECTptr);
    for (iterateur it=w.begin();it!=w.end();++it)
      *it=pow_to(*it,x,t,L,back);
    return gen(w,g.subtype);
  }
  if (g.type!=_SYMB)
    return g;
  const gen & f=g._SYMBptr->feuille;
  if (isv(g,at_pow,2) && f._VECTptr->front()==(back?t:x)){
    const gen e=back?f._VECTptr->back()/L:f._VECTptr->back()*L; // x^(p/q) <-> t^(pL/q)
    return spw(back?x:t,e);
  }
  return sym1(&g._SYMBptr->sommet,pow_to(f,x,t,L,back));
}
static giac::gen power_sums(const giac::gen & g){
  using namespace giac;
  const vecteur v=lidnt(g);
  if (v.size()!=1 || !contains(g,at_pow))
    return g;
  const int L=pow_den(g,v.front());
  if (L<2)
    return g;
  const gen t=gen("t__p",contextptr),e=expand(pow_to(g,v.front(),t,L,false),contextptr);
  if (bad(e))
    return g;
  const gen r=evl(pow_to(e,v.front(),t,L,true));
  return taille(r,400)<=taille(g,400)?r:g;
}

// the terms of the sums in g
static int plus_terms(const giac::gen & g){
  using namespace giac;
  int n=0;
  if (g.type==_VECT)
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
      n+=plus_terms(*it);
  else if (g.type==_SYMB)
    n=(g._SYMBptr->sommet==at_plus && g._SYMBptr->feuille.type==_VECT?g._SYMBptr->feuille._VECTptr->size():0)+plus_terms(g._SYMBptr->feuille);
  return n;
}
// a rational number as giac's trees write it: 3, 2/3, inv(3), -inv(2), 2*inv(3)
static bool rat_number(const giac::gen & g){
  using namespace giac;
  if (g.type==_INT_ || g.type==_ZINT || g.type==_FRAC)
    return true;
  if (g.is_symb_of_sommet(at_neg))
    return rat_number(g._SYMBptr->feuille);
  if (g.is_symb_of_sommet(at_inv))
    return g._SYMBptr->feuille.type==_INT_ || g._SYMBptr->feuille.type==_ZINT;
  if (!isv(g,at_prod,0))
    return false;
  for (const_iterateur it=g._SYMBptr->feuille._VECTptr->begin();it!=g._SYMBptr->feuille._VECTptr->end();++it)
    if (!rat_number(*it))
      return false;
  return true;
}
// a number written with fewer terms than g's is not possible: g has no sum, or g is a fraction plus
// one term without a sum (2sqrt(2)+1/3, 4/3+2ln(2): normal over its radical took 0.22 s for nothing)
static bool fewest_terms(const giac::gen & g){
  using namespace giac;
  const int n=plus_terms(g);
  if (!n)
    return true;
  if (n!=2 || !isv(g,at_plus,2))
    return false;
  return rat_number((*g._SYMBptr->feuille._VECTptr)[0])!=rat_number((*g._SYMBptr->feuille._VECTptr)[1]);
}
// ln(4) as 2ln(2): ln of an integer that is a power (then 12ln(2)-6ln(4)+3 is 3)
// (DeltaCE) a root of a fraction whose top and bottom are powers: (81/16)^(1/4) is 3/2 (giac leaves
// it: solve(16x^4-81=0,x) answered x=(81/16)^(1/4))
static long exact_root(long v,int n){ // the n-th root of v when whole, else -1
  long r=(long)(exp(log((double)v)/n)+0.5);
  for (long u=r>1?r-1:0;u<=r+1;++u){
    long p=1;
    for (int k=0;k<n && p<=v;++k) p*=u;
    if (p==v) return u;
  }
  return -1;
}
static giac::gen frac_root(const giac::gen & g,const giac::gen & f,const giac::gen &){
  using namespace giac;
  if (isv(g,at_pow,2)){
    const gen & b=f._VECTptr->front(), & e=f._VECTptr->back();
    if (b.type==_FRAC && e.type==_FRAC && b._FRACptr->num.type==_INT_ && b._FRACptr->den.type==_INT_ && e._FRACptr->den.type==_INT_
        && b._FRACptr->num.val>0 && e._FRACptr->den.val>1 && e._FRACptr->den.val<=8){
      const int n=e._FRACptr->den.val;
      const long p=exact_root(b._FRACptr->num.val,n),q=exact_root(b._FRACptr->den.val,n);
      if (p>0 && q>0)
        return evl(pow(gen((int)p)/gen((int)q),e._FRACptr->num,contextptr));
    }
    if (b.type==_FRAC && e.type==_INT_ && !(b==g._SYMBptr->feuille._VECTptr->front())) // ((1/8)^(1/3))^-2: 4
      return pow(b,e,contextptr);
  }
  return symbolic(g._SYMBptr->sommet,f);
}
static giac::gen ln_power(const giac::gen & g,const giac::gen & f,const giac::gen &){
  using namespace giac;
  if (g._SYMBptr->sommet==at_ln && f.type==_INT_)
    for (long b=2;b*b<=f.val;++b){ // the smallest base: 64 is 2^6
      long p=b;
      int k=1;
      for (;p<f.val;++k)
        p*=b;
      if (p==f.val)
        return k*sym1(at_ln,int(b));
    }
  return sym1(&g._SYMBptr->sommet,f);
}

// The constant terms of an antiderivative go into + C: -sqrt(x^2+4)/(4x), not giac's
// -1/(x(sqrt(x^2+4)-x)), whose normal form is (-sqrt(x^2+4)-x)/(4x) = -sqrt(x^2+4)/(4x)-1/4;
// sqrt(x^2-1)/x, not (sqrt(x^2-1)+x)/x. The terms of g's numerator (or of its normal form's:
// a radical below a bar, rationalized) whose quotient by the denominator is constant are
// dropped; g is kept unless that makes it smaller. A floor counts as a constant (one between its
// jumps): x+4tan(x), not giac's x-pi*floor(x/pi+1/2)+4tan(x) (its atan(tan(x)), for
// (cos(x)^2+4)/cos(x)^2; giac's ceil(u) is -floor(-u)).
static bool floor_const(const giac::gen & g,const giac::gen & x){ // x in floors only
  if (g.type==giac::_VECT){
    for (unsigned i=0;i<g._VECTptr->size();++i)
      if (!floor_const((*g._VECTptr)[i],x))
        return false;
    return true;
  }
  return g.is_symb_of_sommet(giac::at_floor) || g.is_symb_of_sommet(giac::at_sign) || (g.type==giac::_SYMB?floor_const(g._SYMBptr->feuille,x):!(g==x)); // (DeltaCE: a sign too)
}
// k ln(c h) or k ln|c h| (k and c constants, c > 0) as k ln(h): k ln(c) goes into + C. The integral
// of 1/(5x) is ln|x|/5, as textbooks write it (giac: ln(5|x|)/5); x ln(5x) stays (x ln(5) varies)
static __attribute__((noinline)) giac::gen ln_split(const giac::gen & g,const giac::gen & x){
  using namespace giac;
  if (g.type!=_SYMB)
    return g;
  const gen & f=g._SYMBptr->feuille;
  if (g.is_symb_of_sommet(at_plus) && f.type==_VECT){
    vecteur v(*f._VECTptr);
    for (unsigned i=0;i<v.size();++i)
      v[i]=ln_split(v[i],x);
    return symbolic(g._SYMBptr->sommet,gen(v,f.subtype));
  }
  if (g.is_symb_of_sommet(at_neg))
    return -ln_split(f,x);
  if (g.is_symb_of_sommet(at_prod) && f.type==_VECT){ // a constant times one ln
    vecteur v(*f._VECTptr);
    int l=-1;
    for (unsigned i=0;i<v.size();++i)
      if (!free_of(v[i],x)){
        if (l>=0 || !v[i].is_symb_of_sommet(at_ln))
          return g;
        l=i;
      }
    if (l<0)
      return g;
    v[l]=ln_split(v[l],x);
    return symbolic(at_prod,gen(v,f.subtype));
  }
  if (!g.is_symb_of_sommet(at_ln))
    return g;
  const bool ab=f.is_symb_of_sommet(at_abs);
  const gen & a=ab?f._SYMBptr->feuille:f;
  if (!isv(a,at_prod,0))
    return g;
  vecteur h;
  bool c=false;
  const vecteur & w=*a._SYMBptr->feuille._VECTptr;
  for (unsigned i=0;i<w.size();++i){
    if (!free_of(w[i],x))
      h.push_back(w[i]);
    else if (!(ab || spos(w[i])))
      return g;
    else
      c=true;
  }
  if (!c || h.empty())
    return g;
  const gen r=join(h,at_prod);
  return sym1(at_ln,ab?sym1(at_abs,r):r);
}

static __attribute__((noinline)) giac::gen drop_constants(const giac::gen & g,const giac::gen & x){
  using namespace giac;
  if (g.type!=_SYMB || is_undef(g) || contains(g,at_integrate) || taille(g,200)>=200)
    return g;
  gen best=g;
  int bt=taille(g,400);
  // (a polynomial: normal gives the numerator and denominator its fxnd gives, the first pass did it)
  for (int k=0,nk=poly_like(g)?1:2;k<nk;++k){
    const gen h=k?safe_normal(g):g;
    if (bad(h))
      continue;
    gen n,d;
    num_den(h,n,d);
    if (!isv(n,at_plus,0) || is_zero(d))
      continue;
    const vecteur & t=*n._SYMBptr->feuille._VECTptr;
    vecteur keep;
    // (a denominator without x: a term of the normalized numerator, a monomial, has x as t/d has it;
    // its ratnormal, one per term of every antiderivative, is not needed then)
    const bool dc=free_of(d,x);
    for (unsigned i=0;i<t.size();++i)
      if (!floor_const(dc?t[i]:ratn(t[i]/d),x))
        keep.push_back(t[i]);
    if (keep.empty() || keep.size()==t.size())
      continue;
    const gen m=join(keep,at_plus);
    gen r=is_one(d)?m:symb_prod(m,symb_inv(d));
    const gen rn=ratn(r); // (4*ln(x)+1)/4 less 1/4: ln(x), not 4*ln(x)/4
    if (!bad(rn) && taille(rn,400)<taille(r,400))
      r=rn;
    const int rt=taille(r,400);
    if (rt<bt){
      best=r;
      bt=rt;
    }
  }
  return best;
}

// ---- do_run's steps ----
// the menu's applications leave their empty boxes as empty arguments (area(x^2,x+2,,): no
// bounds): dropped
static __attribute__((noinline)) void app_empties(char * buf){
  static const char * const names[]={"area(","volume(","arclength(","surfacearea(","average("};
  for (unsigned k=0;k<sizeof(names)/sizeof(*names);++k)
    for (char * p=strstr(buf,names[k]);p;p=strstr(p+1,names[k])){
      if (p>buf && word_char(p[-1])) continue;
      char * r=p+strlen(names[k]),* o=r; // read, write
      int d=0;
      for (;*r;++r){
        const char ch=*r;
        if (!d && ch==')'){ if (o[-1]==',') --o; *o++=')'; ++r; break; }
        if (!d && (ch==',' || ch==' ') && (o[-1]==',' || o[-1]=='(')) continue;
        if (ch=='(' || ch=='[' || ch=='{') ++d;
        else if (ch==')' || ch==']' || ch=='}') --d;
        *o++=ch;
      }
      memmove(o,r,strlen(r)+1);
    }
}

// f^(n)(a) for a function the user defined (f(x)=...), as on paper: its n-th derivative at a,
// subst(diff(f(x),x,n),x=a) (the course's f^(95)(0); giac read it as f to the power 95*0). The
// editor writes both power keys' powers as f^(n); sin^(2)(x) (no user function) stays a power
void deriv_notation(char * buf,int cap){
  using namespace giac;
  const auto put=[&](char * s,const char * e,const std::string & name,const std::string & n,const std::string & a)->char *{ // written over s..e: its end (0: no room)
    const std::string r="subst(diff("+name+"(x),x,"+n+"),x="+a+")";
    const int tail=strlen(e+1);
    if ((s-buf)+(int)r.size()+tail+1>cap) return 0;
    memmove(s+r.size(),e+1,tail+1);
    memcpy(s,r.c_str(),r.size());
    return s+r.size()-1;
  };
  for (char * p=buf;*p;++p){
    if (p[0]!='^' || p[1]!='(' || !isdigit((unsigned char)p[2])) continue;
    char * q=p+2;
    while (isdigit((unsigned char)*q)) ++q;
    if (q[0]!=')' || q[1]!='(') continue;
    char * s=p;
    while (s>buf && (isalnum((unsigned char)s[-1]) || s[-1]=='_')) --s;
    if (s==p || !isalpha((unsigned char)*s)) continue;
    const std::string name(s,p-s);
    if (!eval(gen(identificateur(name)),1,contextptr).is_symb_of_sommet(at_program)) continue;
    char * e=q+1; // its argument, the parentheses balanced
    for (int d=0;*e;++e) if (*e=='(') ++d; else if (*e==')' && !--d) break;
    if (!*e) continue;
    if (!(p=put(s,e,name,std::string(p+2,q-p-2),std::string(q+2,e-q-2)))) return;
  }
  // f'(a), f''(a) of f defined as a series (f(x)=sum(...)): the same, its derivative from the series
  for (char * p=buf;*p;++p){
    if (*p!='\'') continue;
    char * q=p+1; int nd=1;
    if (*q=='\'') { ++q; ++nd; }
    if (*q!='(') continue;
    char * s=p;
    while (s>buf && (isalnum((unsigned char)s[-1]) || s[-1]=='_')) --s;
    if (s==p || !isalpha((unsigned char)*s)) continue;
    const std::string name(s,p-s);
    const gen fv=eval(gen(identificateur(name)),1,contextptr);
    if (!fv.is_symb_of_sommet(at_program) || fv._SYMBptr->feuille.type!=_VECT || fv._SYMBptr->feuille._VECTptr->size()<3) continue;
    gen body=(*fv._SYMBptr->feuille._VECTptr)[2];
    if (body.is_symb_of_sommet(at_return)) body=body._SYMBptr->feuille;
    if (!body.is_symb_of_sommet(at_sum)) continue;
    char * e=q; // its argument, the parentheses balanced
    for (int d=0;*e;++e) if (*e=='(') ++d; else if (*e==')' && !--d) break;
    if (!*e) continue;
    if (!(p=put(s,e,name,nd==1?"1":"2",std::string(q+1,e-q-1)))) return;
  }
  // a one-sided limit typed as on paper, limit(f,x,0+): limit(f,x,0,1) (0- the left: -1)
  for (char * p=strstr(buf,"limit(");p;p=strstr(p+1,"limit(")){
    char * e=p+6,* c=0;
    for (int d=1;*e && d;++e){ if (*e=='(') ++d; else if (*e==')') --d; else if (*e==',' && d==1) c=e; }
    --e; // (its closing parenthesis)
    if (!c || *e!=')' || e-c<3 || (e[-1]!='+' && e[-1]!='-')) continue;
    const bool r=e[-1]=='+';
    const int tail=strlen(e);
    if ((e-buf)+tail+3>cap) return;
    memmove(e+(r?1:2),e,tail+1); // (A+) -> A,1)  A-) -> A,-1)
    memcpy(e-1,r?",1":",-1",r?2:3);
  }
}
#if defined FLOWCE_SERIES || defined HOSTGIAC
extern char ti_seq_names[4]; // (tiinput_glue.cc, steps.cc: the sequences' names)
// a_n, a_(n+1), a_12 (a subscript after one letter: the (-) key) as a(n), a(n+1), a(12); a line of a
// sequence, X(1)=3 or X(n+1)=X(n)+2n (X only before its parentheses, never in them), names X: its
// X(...) stay calls in the implicit products (steps.cc steps_seqdef)
static __attribute__((noinline)) void seq_subs(char * buf,int cap){
  int n=strlen(buf);
  for (int i=1;i+1<n;++i){
    if (buf[i]!='_' || !isalpha((unsigned char)buf[i-1]) || (i>1 && (isalpha((unsigned char)buf[i-2]) || buf[i-2]=='_'))) // (2a_n: 2 times a_n)
      continue;
    if (buf[i+1]=='('){ memmove(buf+i,buf+i+1,n-i); --n; continue; }
    int j=i+1;
    if (isdigit((unsigned char)buf[j])) while (j<n && isdigit((unsigned char)buf[j])) ++j;
    else if (isalpha((unsigned char)buf[j])) ++j;
    else continue;
    if (n+2>=cap) return;
    memmove(buf+j+1,buf+j,n-j+1);
    buf[j]=')'; buf[i]='('; ++n;
  }
  const char * s=buf;
  // one = in the line; a one-letter name X there only before "(": twice (a(n+1)-a(n)=4, a(n)=a(n-1)+2),
  // or once as X(k)= at its start (a(1)=3); never alone (x(x+1)=6: a product)
  const char * eq=strchr(s,'=');
  if (!eq || eq[1]=='=' || strchr(eq+1,'=')) return;
  for (int X='a';X<='z';++X){
    int calls=0;
    bool alone=false;
    for (const char * t=s;*t;++t)
      if (*t==X && (t==s || (!isalpha((unsigned char)t[-1]) && t[-1]!='_')) && !isalnum((unsigned char)t[1]) && t[1]!='_'){ if (t[1]=='(') ++calls; else alone=true; }
    if (alone || !calls || strchr(ti_seq_names,X)) continue;
    bool init=false;
    if (calls==1 && *s==X){ const char * t=s+2; if (*t=='-') ++t; while (isdigit((unsigned char)*t)) ++t; init=t>s+2 && *t==')'; }
    const int k=strlen(ti_seq_names);
    if ((calls>1 || init) && k<3){ ti_seq_names[k]=X; ti_seq_names[k+1]=0; }
  }
}
#endif
#if defined FLOWCE_VECTORS || defined HOSTGIAC
// (M3) the course's vector notation typed: u.v (U+00B7, the vectors card's dot) as u*v, giac's dot
// product; proj_v u and scal_v u (proj_(v)u: the (-) key's subscript) as proj(v,u), scal(v,u) (the
// steps' own: steps_m3_answer); u x v (U+00D7) as cross(u,v). An operand as the layout reads it: a
// name with its calls and indexes (abs(u), r(t), r'(t)), a group (..) or [..], a number.
static int m3_close(const char * b,int i){ // b[i] opens a group: after its closer (or the end)
  int d=0;
  for (;b[i];++i){
    const char c=b[i];
    if (c=='(' || c=='[' || c=='{') ++d;
    else if (c==')' || c==']' || c=='}'){ if (--d==0) return i+1; }
  }
  return i;
}
static int m3_open(const char * b,int i){ // b[i] closes a group: its opener (or 0)
  int d=0;
  for (;i>=0;--i){
    const char c=b[i];
    if (c==')' || c==']' || c=='}') ++d;
    else if (c=='(' || c=='[' || c=='{'){ if (--d==0) return i; }
  }
  return 0;
}
static bool m3_namec(char c){ return isalnum((unsigned char)c) || c=='_' || c=='.' || c=='\''; }
static int m3_right(const char * b,int i){ // the operand starting at i: its end
  while (b[i]==' ') ++i;
  if (b[i]=='-' || b[i]=='+') ++i;
  if (b[i]=='(' || b[i]=='[' || b[i]=='{') return m3_close(b,i);
  while (m3_namec(b[i])) ++i;
  while (b[i]=='(' || b[i]=='[') i=m3_close(b,i); // (a call, an index)
  return i;
}
static int m3_left(const char * b,int e){ // the operand ending before e: its start
  int i=e-1;
  while (i>=0 && b[i]==' ') --i;
  while (i>=0 && (b[i]==')' || b[i]==']' || b[i]=='}')) i=m3_open(b,i)-1; // (its groups, then its name)
  while (i>=0 && m3_namec(b[i])) --i;
  return i+1;
}
// b[a,e) replaced by r (0 if it does not fit)
static bool m3_put(char * b,int cap,int a,int e,const std::string & r){
  const int n=strlen(b);
  if (n-(e-a)+(int)r.size()+1>cap) return false;
  memmove(b+a+r.size(),b+e,n-e+1);
  memcpy(b+a,r.data(),r.size());
  return true;
}
static void m3_vec(std::string & s){ // a box's list 3,1,2 as the vector [3,1,2]
  int d=0;
  for (size_t j=0;j<s.size();++j){ const char c=s[j]; if (c=='(' || c=='[' || c=='{') ++d; else if (c==')' || c==']' || c=='}') --d; else if (!d && c==','){ s="["+s+"]"; return; } }
}
static __attribute__((noinline)) void m3_subs(char * b,int cap){
  // a point or vector typed with parentheses, (1,2,3) as the page writes it (the ( ) keys, no 2nd):
  // [1,2,3]. A group with a comma at its top that is no call's (after a letter, ) or ]) and none of
  // proj_'s boxes
  for (int i=0;b[i];++i){
    if (b[i]!='(') continue;
    int k=i-1;
    while (k>=0 && b[k]==' ') --k;
    if (k>=0){
      const unsigned char c=b[k];
      bool call=c=='_' || c==']' || c=='\'';
      int j=k;
      if (isalnum(c)){ while (j>=0 && isalnum((unsigned char)b[j])) { if (isalpha((unsigned char)b[j])) call=true; --j; } } // (2(1,2,3): a product; f2(1,2): a call)
      const bool par=k==j+1 && (c=='t' || c=='s') && (j<0 || !(isalnum((unsigned char)b[j]) || b[j]=='_')); // (P+t(4,4,2): t times the vector)
      if (par) call=false;
      if (c>=0x80 && !(k>0 && (((unsigned char)b[k-1]==0xc3 && c==0x97) || ((unsigned char)b[k-1]==0xc2 && c==0xb7)))) call=true; // (after x or .: a vector)
      if (call) continue;
    }
    const int e=m3_close(b,i)-1;
    if (e<=i || b[e]!=')') continue;
    int d=0; bool comma=false;
    for (int j=i+1;j<e;++j){ const char c=b[j]; if (c=='(' || c=='[' || c=='{') ++d; else if (c==')' || c==']' || c=='}') --d; else if (!d && c==',') comma=true; }
    if (comma){
      b[i]='['; b[e]=']';
      bool prod=k>=0 && (b[k]==')' || isalpha((unsigned char)b[k]));
      if (prod && b[k]==')'){ const int o=m3_open(b,k); if (o>=5 && (!strncmp(b+o-5,"proj_",5) || !strncmp(b+o-5,"scal_",5))) prod=false; } // (proj_(v)(3,1,2): its second box)
      if (prod && (int)strlen(b)+2<cap){ memmove(b+i+1,b+i,strlen(b+i)+1); b[i]='*'; ++i; } // ((u.w)[2,1,0], t[4,4,2]: products)
    }
  }
  for (char * p=strstr(b,"\xc2\xb7");p;p=strstr(b,"\xc2\xb7")){ *p='*'; memmove(p+1,p+2,strlen(p+2)+1); }
  for (int guard=0;guard<16;++guard){ // proj_(v)u, scal_v u
    char * p=strstr(b,"proj_"),* q=strstr(b,"scal_");
    if (!p || (q && q<p)) p=q;
    if (!p) break;
    const int a=p-b;
    if (a && (isalnum((unsigned char)b[a-1]) || b[a-1]=='_')) break;
    int i=a+5,j,k,l;
    std::string sub,arg;
    if (b[i]=='('){ j=m3_close(b,i); sub.assign(b+i+1,j-i-2>0?j-i-2:0); m3_vec(sub); }
    else { j=m3_right(b,i); sub.assign(b+i,j-i); }
    k=j; while (b[k]==' ') ++k;
    if (b[k]=='('){ l=m3_close(b,k); arg.assign(b+k+1,l-k-2>0?l-k-2:0); m3_vec(arg); }
    else { l=m3_right(b,k); arg.assign(b+k,l-k); }
    std::string r(b+a,4); r+="("; r+=sub; r+=","; r+=arg; r+=")";
    if (!m3_put(b,cap,a,l,r)) break;
  }
  for (char * p=strchr(b,'[');p;p=strchr(p+1,'[')) // (3[0,2,1] typed: 3*[0,2,1]; after proj_(v)[..]: proj(v,[..]))
    if (p>b && (isdigit((unsigned char)p[-1]) || p[-1]==')') && (int)strlen(b)+2<cap){ memmove(p+1,p,strlen(p)+1); *p='*'; ++p; }
  for (int guard=0;guard<16;++guard){ // u x v: cross(u,v), the first one first (left to right)
    char * p=strstr(b,"\xc3\x97");
    if (!p) break;
    const int o=p-b,s=m3_left(b,o),e=m3_right(b,o+2);
    std::string r("cross(");
    r.append(b+s,o-s); r+=","; r.append(b+o+2,e-o-2); r+=")";
    if (!m3_put(b,cap,s,e,r)) break;
  }
}
#endif
static bool sci_in; // (sci_exact) the line's numbers read exactly: the answer in E notation (answer_after)
// a line of numbers only (digits, ., E notation, + - * / ^ by whole powers, parentheses), one of them
// in E notation: each number written exactly (5.97E24: (597*10^22), 6.67E-11: (667/10^13), 0.5: (5/10)),
// so it is worked out in integers. The calculator's floats end at 3.4e38 and 1.2e-38: 1E40 was 2.35e-37,
// 5.97E24*7.35E22/(3.84E8)^2 overflowed in its product. A letter or a function: as before.
static __attribute__((noinline)) void sci_exact(char * buf,int cap){
  bool any=false;
  const bool dec=strchr(buf,'.'); // (3.5*10^50 as 3.5E50; 10^50 alone stays a whole number)
  for (const char * p=buf;*p;++p){
    const char c=*p;
    if (c=='^'){
      const char * q=p+1; while (*q=='(' || *q=='-') ++q;
      if (dec && p>buf+1 && p[-2]=='1' && p[-1]=='0' && atoi(q)>9) any=true;
      while (*q>='0' && *q<='9') ++q; if (*q=='.' || *q=='E') return; continue; } // (2^0.5: as before)
    if ((c>='0' && c<='9') || c=='.' || c=='+' || c=='-' || c=='*' || c=='/' || c=='(' || c==')' || c==' ') continue;
    if (c=='E' && p>buf && ((p[-1]>='0' && p[-1]<='9') || p[-1]=='.')){ any=true; continue; }
    return;
  }
  if (!any) return;
  std::string o;
  for (const char * p=buf;*p;){
    if ((*p>='0' && *p<='9') || (*p=='.' && p[1]>='0' && p[1]<='9')){
      std::string d;
      int sh=0;
      bool dot=false;
      for (;(*p>='0' && *p<='9') || (*p=='.' && !dot);++p){
        if (*p=='.') dot=true;
        else { if (!(d.empty() && *p=='0')) d+=*p; if (dot) --sh; }
      }
      if (*p=='E'){
        int s=1,x=0;
        ++p;
        if (*p=='+' || *p=='-'){ s=*p=='-'?-1:1; ++p; }
        while (*p>='0' && *p<='9'){ x=x*10+(*p-'0'); ++p; }
        sh+=s*x;
      }
      if (d.empty()){ o+="0"; continue; }
      char e[8];
      sprintf(e,"%d",sh<0?-sh:sh);
      o+="("; o+=d;
      if (sh>0){ o+="*10^"; o+=e; } else if (sh<0){ o+="/10^"; o+=e; }
      o+=")";
    }
    else o+=*p++;
  }
  if ((int)o.size()<cap){ strcpy(buf,o.c_str()); sci_in=true; }
}
// f (an integer or a fraction) to sig significant digits, rounded, by integer division (no float
// range): the digits as "1.4576" and the power of ten in e10; "" if f is not one
static __attribute__((noinline)) std::string exact_sci(const giac::gen & f,int sig,int & e10,const giac::context * contextptr){
  using namespace giac;
  gen p=f.type==_FRAC?f._FRACptr->num:f,q=f.type==_FRAC?f._FRACptr->den:gen(1);
  if ((p.type!=_INT_ && p.type!=_ZINT) || (q.type!=_INT_ && q.type!=_ZINT) || is_zero(p)) return "";
  const bool neg=is_strictly_positive(-p,contextptr)!=is_strictly_positive(-q,contextptr);
  p=abs(p,contextptr); q=abs(q,contextptr);
  int e=(int)p.print(contextptr).size()-(int)q.print(contextptr).size();
  gen m;
  for (int k=0;k<3;++k){ // (the digits' counts give e or e-1)
    const int s=sig-1-e;
    const gen n=s>=0?p*pow(gen(10),s,contextptr):p,d=s>=0?q:q*pow(gen(10),-s,contextptr);
    m=iquo(2*n+d,2*d);
    if (is_greater(m,pow(gen(10),sig,contextptr),contextptr)) ++e;
    else if (is_strictly_greater(pow(gen(10),sig-1,contextptr),m,contextptr)) --e;
    else break;
  }
  std::string t=m.print(contextptr);
  if ((int)t.size()>sig){ t=t.substr(0,sig); ++e; } // (9.999995 rounded up to 10.0000: 1e1)
  while (t.size()>1 && t[t.size()-1]=='0') t.resize(t.size()-1); // (uSTL's erase(pos) does not clamp its length)
  std::string r=neg?"-":"";
  r+=t[0];
  if (t.size()>1){ r+='.'; r+=t.substr(1,t.size()-1); } // (uSTL's substr does not clamp npos)
  e10=e;
  return r;
}
// a piecewise function as typed, cases(f1,c1,f2,c2), to giac's piecewise(c1,f1,c2,f2); a last piece without
// a condition is the others' (inner ones first)
static __attribute__((noinline)) std::string cond_in(const std::string & c){ // (x!=1: giac says true at once, x=1: false)
  for (int k=0;k<2;++k){ // (x>0 or x=-3: each part by itself, or before and)
    const char * const w=k?" and ":" or ";
    int d=0;
    for (size_t i=0;i<c.size();++i){
      if (c[i]=='(') ++d; else if (c[i]==')') --d;
      if (d || strncmp(c.c_str()+i,w,strlen(w))) continue;
      return "("+cond_in(std::string(c,0,i))+w+cond_in(c.c_str()+i+strlen(w))+")";
    }
  }
  if (c.size()>2 && c[0]=='(' && c[c.size()-1]==')' && c.find('(',1)==std::string::npos && c.find(')')==c.size()-1) return "("+cond_in(std::string(c,1,c.size()-2))+")";
  const size_t p=c.find("!=");
  if (p!=std::string::npos && p){ const std::string l(c,0,p),r(c.c_str()+p+2); return "(("+l+"<"+r+") or ("+l+">"+r+"))"; }
  const size_t q=c.find('=');
  if (q!=std::string::npos && q && !strchr("<>=",c[q-1]) && c[q+1]!='=') { const std::string l(c,0,q),r(c.c_str()+q+1); return "(("+l+">="+r+") and ("+l+"<="+r+"))"; }
  return c;
}
static bool cases_gap; // a piece without its value, or a condition missing before the last
static __attribute__((noinline)) void cases_in(char * buf,int cap){
  cases_gap=false;
  for (int i=strlen(buf)-6;i>=0;--i){
    if (strncmp(buf+i,"cases(",6) || (i && word_char(buf[i-1]))) continue;
    std::string out="piecewise(",v; // v: the piece's value, waiting for its condition
    int d=0,k=0,j=i+6,st=j;
    for (;buf[j];++j){
      const char c=buf[j];
      if (!d && (c==',' || c==')')){
        const std::string a(buf+st,j-st);
        st=j+1;
        if (!(k++&1)) v=a;
        else {
          if (!v.empty() || !a.empty()){ // (an empty piece: left out)
            if (v.empty() || (a.empty() && c==',')) cases_gap=true;
            if (out.size()>10) out+=',';
            if (!a.empty()){ out+=cond_in(a); out+=','; }
            out+=v;
          }
        }
        if (c==')') break;
      }
      else if (c=='(' || c=='[' || c=='{') ++d;
      else if (c==')' || c==']' || c=='}') --d;
    }
    if (!buf[j]) return;
    if (k&1){ if (v.empty()) cases_gap=true; if (out.size()>10) out+=','; out+=v; }
    out+=')';
    const int n=out.size(),tail=strlen(buf+j+1);
    if (i+n+tail+1>=cap) return;
    memmove(buf+i+n,buf+j+1,tail+1);
    memcpy(buf+i,out.c_str(),n);
  }
}
// A line's part [s,e) replaced by r; false when it does not fit
static __attribute__((noinline)) bool line_put(char * buf,int cap,char * s,const char * e,const char * r){
  const int n=strlen(r),tail=strlen(e);
  if ((s-buf)+n+tail+1>cap) return false;
  memmove(s+n,e,tail+1);
  memcpy(s,r,n);
  return true;
}
// one operand of an infix nCr, from p on (d=1) or ending before p (d=-1): (n+1), 10, k; its far end, 0 if none
static __attribute__((noinline)) char * operand(char * buf,char * p,int d){
  char * q=d>0?p:p-1;
  int k=0;
  if (q<buf) return 0;
  if (*q==(d>0?'(':')')){
    do {
      if (q<buf || !*q) return 0;
      if (*q=='(') ++k;
      if (*q==')') --k;
      q+=d;
    } while (k);
  }
  else while (q>=buf && word_char(*q)) q+=d;
  if (d<0) ++q;
  return q==p?0:q;
}
// Names as in books and other calculators: lim(, derivative(, integral(, arcsin(; 10 nCr 3; dy/dx=
static __attribute__((noinline)) void book_names(char * buf,int cap){
  static const char * const names[]={"lim(","limit(","derivative(","diff(","integral(","integrate(","arcsin(","asin(","arccos(","acos(","arctan(","atan(","cosec(","csc(","cotan(","cot(","inverse(","inv("};
  for (unsigned k=0;k<sizeof(names)/sizeof(*names);k+=2)
    for (char * p=strstr(buf,names[k]);p;p=strstr(p+1,names[k]))
      if ((p==buf || !(isalpha((unsigned char)p[-1]) || p[-1]=='_')) && !line_put(buf,cap,p,p+strlen(names[k]),names[k+1])) return;
  for (char * p=buf;*p;++p){
    if (p[0]!='n' || (p[1]!='C' && p[1]!='P') || p[2]!='r' || (p>buf && isalpha((unsigned char)p[-1])) || p[3]=='(') continue;
    char * l=p,* r=p+3;
    while (l>buf && l[-1]==' ') --l;
    while (*r==' ') ++r;
    char * const a=operand(buf,l,-1),* const b=operand(buf,r,1);
    if (!a || !b) continue;
    const std::string t=std::string(p[1]=='C'?"comb(":"perm(")+std::string(a,l-a)+","+std::string(r,b-r)+")";
    if (!line_put(buf,cap,a,b,t.c_str())) return;
    p=a+t.size()-1;
  }
}
// f(2)=cases(...), a piecewise function copied with a number for its letter: its value there (an equation otherwise)
static __attribute__((noinline)) void typed_piece(char * buf,int cap){
  char * c=strstr(buf,"=cases("),* o=strchr(buf,'(');
  if (!c || !o || o>c || o==buf || c[-1]!=')' || buf[strlen(buf)-1]!=')') return;
  for (const char * p=buf;p<o;++p) if (!isalpha((unsigned char)*p)) return;
  char let='x';
  int d=0,k=0;
  for (const char * p=c+7;*p;++p){ // its letter: the first one in a condition
    if (*p=='(' || *p=='[') ++d;
    else if (*p==')' || *p==']'){ if (!d--){ if (p[1]) return; break; } }
    else if (*p==',' && !d) ++k;
    else if ((k&1) && isalpha((unsigned char)*p) && !isalpha((unsigned char)p[-1]) && !word_char(p[1]) && p[1]!='(' && *p!='e' && *p!='i'){ let=*p; break; }
  }
  const std::string a(o+1,c-o-2);
  bool one=true; // (one name: a definition)
  d=0;
  for (unsigned i=0;i<a.size();++i){
    const char u=a[i];
    if (u=='(') ++d;
    else if (u==')'){ if (!d--) return; }
    if (u==',' || (u==let && (!i || !isalpha((unsigned char)a[i-1])) && (i+1==a.size() || !word_char(a[i+1])))) return;
    one=one && (i?word_char(u):isalpha((unsigned char)u)!=0);
  }
  if (one && a!="pi" && a!="e") return;
  const std::string r="subst("+std::string(c+1)+","+let+"="+a+")";
  if (int(r.size())<cap) strcpy(buf,r.c_str());
}
// dy/dt in an equation is y', d^2y/dt^2 y'' (giac read products); f, t: its letters
static __attribute__((noinline)) void leibniz(char * buf,int cap,char & f,char & t){
  for (char * p=buf;(p=strchr(p,'d'));++p){
    if (p>buf && isalpha((unsigned char)p[-1])) continue;
    const int two=!strncmp(p+1,"^2",2)?2:0;
    const char * q=p+1+two;
    if (!isalpha((unsigned char)q[0]) || q[1]!='/' || q[2]!='d' || !isalpha((unsigned char)q[3]) || q[0]==q[3]) continue;
    if (two?strncmp(q+4,"^2",2):isalnum((unsigned char)q[4])) continue;
    f=q[0]; t=q[3];
    const char r[4]={f,'\'',two?'\'':char(0),0};
    line_put(buf,cap,p,(char *)q+4+two,r);
  }
}
// desolve(y'=-k*(y-20)) without its letters: in x, or in t when that is there and x is not (giac took k)
static __attribute__((noinline)) void de_variable(char * buf,int cap,char f){
  const int n=strlen(buf);
  if (strncmp(buf,"desolve(",8) || buf[n-1]!=')' || n+5>cap) return;
  int d=0;
  bool t=false,other=false;
  for (const char * p=buf+8;*p;++p){
    if (*p=='(' || *p=='[') ++d;
    else if (*p==')' || *p==']') --d;
    else if (*p==',' && !d) return;
    if (!isalpha((unsigned char)*p)) continue;
    const char * q=p;
    while (isalnum((unsigned char)*q)) ++q;
    if (q==p+1 && *p!=f && *p!='e' && *p!='i'){ if (*p=='x') return; if (*p=='t') t=true; else other=true; }
    else if (q>p+1 && *q!='(' && memchr(p,'x',q-p)) return; // (xy)
    p=q-1;
  }
  if (!t && !other) return;
  const char e[6]={',',t?'t':'x',',',f,')',0};
  strcpy(buf+n-1,e);
}
// x'=y,y'=-x: a system, desolve([x'=y,y'=-x],t,[x,y]), x(t) in it as x (t0: dx/dt's letter; x: none seen)
static __attribute__((noinline)) bool typed_des(char * buf,int cap,char t0){
  char f[4]={0,0,0,0},t=t0;
  int n=0;
  bool letter=false;
  for (const char * p=buf;*p;++p){
    if (!isalpha((unsigned char)*p) || (p>buf && isalpha((unsigned char)p[-1]))) continue;
    if (*p=='t' && !isalpha((unsigned char)p[1])) letter=true;
    if (p[1]!='\'' || p[2]=='\'' || strchr(f,*p)) continue;
    if (n==3) return false;
    f[n++]=*p;
    if (p[2]=='(' && isalpha((unsigned char)p[3]) && p[4]==')') t=p[3];
  }
  if (n<2 && *f!='x') return false; // (x'=2x alone too: in t)
  if (t=='x' && (letter || strchr(f,'x'))) t='t';
  if (strchr(f,t)) return false;
  for (char * p=buf;*p;++p){ // x(t), x'(t): x, x'
    if (!strchr(f,*p) || (p>buf && isalpha((unsigned char)p[-1]))) continue;
    char * q=p+1;
    if (*q=='\'') ++q;
    if (q[0]=='(' && q[1]==t && q[2]==')') memmove(q,q+3,strlen(q+3)+1);
  }
  if (!strncmp(buf,"desolve(",8)) return true;
  std::string s=*buf=='['?std::string(buf):"["+std::string(buf)+"]";
  for (size_t i;(i=s.find(" and "))!=std::string::npos;) s.replace(i,5,",");
  if (n<2) s="desolve("+s+",t,x)"; else {
  s="desolve("+s+","+t+",["+f[0]+","+f[1];
  if (n==3){ s+=','; s+=f[2]; }
  s+="])"; }
  if (int(s.size())<cap) strcpy(buf,s.c_str());
  return true;
}
// y'=2y, y''+y=0, dy/dt=2y typed alone, y(0)=1 after it: desolve(...) (y' alone was the derivative of a constant, 0)
static __attribute__((noinline)) void typed_de(char * buf,int cap){
  if (!strchr(buf,'=') || strstr(buf,":=") || strchr(buf,'\n')) return;
  char f='y',t='x';
  leibniz(buf,cap,f,t);
  if (typed_des(buf,cap,t)) return;
  if (strstr(buf,"desolve(")){ de_variable(buf,cap,f); return; }
  const char y1[3]={f,'\'',0};
  char * p=strstr(buf,y1);
  if (!p || (p>buf && isalpha((unsigned char)p[-1]) && (p[-1]!=t || (p>buf+1 && isalpha((unsigned char)p[-2]))))) return; // (xy'=y)
  int d=0,list=0;
  for (const char * q=buf;*q;++q){
    if (*q=='(' || *q=='[') ++d;
    else if (*q==')' || *q==']') --d;
    else if (*q==',' && !d) list=1;
    if (q[0]=='\'' && q[1]=='(' && q[2]!=t) { if (!strchr(q,'=') || !list) return; } // (y'(3): a value; y'(0)=1 a condition)
  }
  if ((int)strlen(buf)+18>cap) return;
  char e[8]={']',',',t,',',f,')',0};
  strcat(buf,f=='y' && t=='x'?list?"])":")":list?e:e+1);
  line_put(buf,cap,buf,buf,list?"desolve([":"desolve(");
  de_variable(buf,cap,f);
}
// Equations typed one after the other, x+y=3,x-y=1 or x+y=3 and x-y=1, or solve([...]) without its letters: a
// system, solve([...],[x,y]); inequalities in two letters too. Not with more letters than equations, nor values alone (x=5,y=3), nor a sequence's line
static __attribute__((noinline)) void typed_system(char * buf,int cap){
  using namespace giac;
  const int n=strlen(buf);
  const bool sv=!strncmp(buf,"solve([",7) && n>9 && !strcmp(buf+n-2,"])");
  if (!strpbrk(buf,"=<>") || (!sv && !strchr(buf,',') && !strstr(buf," and ")) || (!sv && *buf=='[') || strstr(buf,"*(n+1)=")) return; // (a(1)=3,a(n+1)=...: a sequence)
  std::string t="[";
  int d=0,eqs=0,eq=0,ineq=0,plain=0;
  const char * const e=buf+n-(sv?2:0);
  for (const char * p=buf+(sv?7:0);p<e;++p){
    const char c=*p;
    if (strchr(":!'\"\n",c)) return;
    if (c=='(' || c=='[' || c=='{') ++d;
    if (c==')' || c==']' || c=='}') if (--d<0) return;
    const bool an=!d && !strncmp(p," and ",5);
    if (!d && (c=='<' || c=='>')){ ++eq; ineq=1; }
    if (!d && c=='=' && !(p>buf && (p[-1]=='<' || p[-1]=='>'))){ ++eq; plain=1; }
    if (an || (!d && c==',')){
      if (!eq || (eq>1 && !ineq)) return;
      ++eqs; eq=0;
      if (an) p+=4;
      t+=',';
    }
    else t+=c;
  }
  if (d || !eq || (eq>1 && !ineq) || (ineq && plain) || ++eqs<2) return;
  t+=']';
  const gen g(t,contextptr);
  if (g.type!=_VECT || int(g._VECTptr->size())!=eqs || contains(g,at_of)) return;
  bool values=true;
  for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it)
    if (ineq) values=false;
    else if (!isv(*it,at_equal,2)) return;
    else if (it->_SYMBptr->feuille[0].type!=_IDNT || !lidnt(it->_SYMBptr->feuille[1]).empty()) values=false;
  if (values && !sv) return;
  const vecteur ids=lidnt(g);
  vecteur all,open; // (open: those without a value)
  for (const_iterateur it=ids.begin();it!=ids.end();++it){
    if (*it==cst_pi || is_inf(*it) || is_undef(*it)) continue;
    const gen v=evl(*it);
    if (v.is_symb_of_sommet(at_program)) return;
    all.push_back(*it);
    if (v==*it) open.push_back(*it);
  }
  vecteur & u=int(all.size())>(ineq?2:eqs)?open:all;
  if (u.empty() || int(u.size())>(ineq?2:eqs) || (ineq && u.size()!=2)) return;
  for (unsigned i=1;i<u.size();++i) // (by name: x, y)
    for (unsigned j=i;j && strcmp(u[j]._IDNTptr->id_name,u[j-1]._IDNTptr->id_name)<0;--j){ const gen w=u[j]; u[j]=u[j-1]; u[j-1]=w; }
  t="solve("+t+","+gen(u).print(contextptr)+")";
  if (int(t.size())<cap) strcpy(buf,t.c_str());
}
// "Divide" of polynomials, iquorem(x^3+1,x-2), is the fraction (x^3+1)/(x-2), with its steps and forms: when a letter
// without a value is in it. Whole numbers stay (divide_call)
static __attribute__((noinline)) void typed_divide(char * buf){
  if (strncmp(buf,"iquorem(",8)) return;
  int d=0,comma=0,n=8;
  bool letter=false;
  for (;buf[n] && d>=0;++n){
    const char c=buf[n];
    d+=(c=='(' || c=='[')-(c==')' || c==']');
    if (c==',' && !d){ if (comma) return; comma=n; }
    if (isalpha((unsigned char)c) && !isalnum((unsigned char)buf[n-1]) && !isalnum((unsigned char)buf[n+1]) && buf[n+1]!='('){
      const char b[2]={c,0};
      letter=letter || !(c=='i' || c=='e' || holds(giac::gen(giac::identificateur(b))));
    }
  }
  const int e=d<0?n-1:n; // (its last parenthesis may be missing)
  if (!letter || comma<9 || d>0 || buf[n] || comma+1>=e) return;
  const std::string t="("+std::string(buf+8,comma-8)+")/("+std::string(buf+comma+1,e-comma-1)+")"; // (shorter than the call)
  strcpy(buf,t.c_str());
}
// for the steps' offer (focus_steps.cc): the call a typed equation, system or book name stands for
void typed_call(char * buf,int cap){
  typed_divide(buf);
  book_names(buf,cap);
  typed_piece(buf,cap);
  typed_de(buf,cap);
  if (strncmp(buf,"desolve(",8) && (strchr(buf,',') || strstr(buf," and "))){
    khicas_implicit_mult(buf,cap);
    typed_system(buf,cap);
  }
}
void answer_prepass(char * buf,int cap,bool focus){
  if (focus){ typed_divide(buf); book_names(buf,cap); typed_piece(buf,cap); typed_de(buf,cap); }
  cases_in(buf,cap);
  // paper notation and TI implicit multiplication (2sinx -> 2*sin(x), f(x)=... -> f(x):=...)
  // here and not in the console, so that the history keeps what the user typed
  sci_in=false;
  if (focus) sci_exact(buf,cap); // (5.97E24*7.35E22: worked out exactly, past the floats)
  app_empties(buf);
  if (focus) deriv_notation(buf,cap); // (before the implicit products: f^(95)*(0))
#if defined FLOWCE_VECTORS || defined HOSTGIAC
  m3_subs(buf,cap); // (before the subscripts of sequences: proj_v u)
#endif
#if defined FLOWCE_SERIES || defined HOSTGIAC
  if (focus) seq_subs(buf,cap);
#endif
  khicas_implicit_mult(buf,cap);
  for (char * c=buf;focus && (c=strstr(c,"-+"));) // (5-+3: giac read the function +)
    memmove(c+1,c+2,strlen(c+1));
  if (focus){ // TI and textbooks: log is base 10 (giac's log is ln): log(100) is 2
    ti_log10(buf,cap);
    sum_index_i(buf);
    typed_system(buf,cap);
  }
}

// nPr(n,k), perm(n,k) (TI's MATH PRB nPr; this giac has none): comb(n,k)*k!
static giac::gen perms(const giac::gen & g,const giac::gen & f,const giac::gen &){
  using namespace giac;
  if (isv(g,at_of,2) && f._VECTptr->front().type==_IDNT){
    const char * n=f._VECTptr->front()._IDNTptr->id_name;
    const gen & b=f._VECTptr->back();
    if ((!strcmp(n,"perm") || !strcmp(n,"nPr")) && b.type==_VECT && b._VECTptr->size()==2)
      return spr(sym1(at_comb,b),sym1(at_factorial,b._VECTptr->back()));
  }
  return sym1(&g._SYMBptr->sommet,f);
}
// a log with its base (logb: log(8,2) typed, the log key's log10(8,2), the math card's) of positive
// rationals: the exponent when the number is a power of the base, log_4(8) 3/2, log_2(1/8) -3 (giac's
// ln(2)/ln(4)+1, -ln(8)/ln(2)), else ln(a)/ln(b) (giac's log_2(10) was ln(5)/ln(2)+1); others giac's
static giac::gen exact_logb(const giac::gen & g,const giac::gen & f,const giac::gen &){
  using namespace giac;
  if (isv(g,at_logb,2)){
    const gen a=evl(f._VECTptr->front()),b=evl(f._VECTptr->back());
    if ((a.type==_INT_ || a.type==_ZINT || a.type==_FRAC) && (b.type==_INT_ || b.type==_ZINT || b.type==_FRAC)
        && spos(a) && spos(b) && !is_one(b)){
      const gen k=evalf_double(rdiv(ln(a,contextptr),ln(b,contextptr),contextptr),1,contextptr);
      if (k.type!=_DOUBLE_ || std::abs(k._DOUBLE_val)>=100) // (2^200 base 2: giac's exact 200)
        return sym1(&g._SYMBptr->sommet,f);
      for (int q=1;q<=12;++q){ // k=p/q: a^q=b^p, checked exactly (the estimate in floats)
        const int p=(int)std::floor(k._DOUBLE_val*q+0.5);
        if (std::abs(k._DOUBLE_val*q-p)<1e-3 && is_zero(pow(a,q)-pow(b,gen(p),contextptr)))
          return rdiv(gen(p),gen(q),contextptr);
      }
      return spr(sym1(at_ln,a),sym1(at_inv,sym1(at_ln,b)));
    }
  }
  return sym1(&g._SYMBptr->sommet,f);
}
// k/(a+b*sin(v)+c*cos(v)) (v=p*x+q) the textbook way: t=tan(v/2), sin(v)=2t/(1+t^2),
// cos(v)=(1-t^2)/(1+t^2), dx=2dt/(p(1+t^2)): k/(quadratic in t) integrated, t put back
// (1/(3-5sin(x)): (ln|tan(x/2)-3|-ln|3tan(x/2)-1|)/4; giac took 25 s on the calculator, 3 s so).
// Not with a numerator in t: sin(x)/(1+cos(x)) is -ln|cos(x)+1| (giac's u-substitution)
static __attribute__((noinline)) giac::gen weierstrass(const giac::gen & f0,const giac::gen & x){
  using namespace giac;
  if (!contains(f0,at_sin) && !contains(f0,at_cos))
    return 0; // (before eval: 1 s on the calculator for sec(x)^2/(tan(x)^2+5tan(x)+6))
  const gen f=evl(f0);
  // k/(...) only, checked on the tree first: the substitution left sin(x)^2*cos(x)^2 to giac after
  // 1.5 s on the calculator (its numerator in t)
  int ninv=f.is_symb_of_sommet(at_inv);
  if (!ninv && isv(f,at_prod,0)){
    const vecteur & u=*f._SYMBptr->feuille._VECTptr;
    for (const_iterateur it=u.begin();it!=u.end();++it){
      if (it->is_symb_of_sommet(at_inv))
        ++ninv;
      else if (!free_of(*it,x))
        return 0;
    }
  }
  if (ninv!=1)
    return 0;
  const vecteur l=lvarx(f,x);
  gen v=0;
  for (const_iterateur it=l.begin();it!=l.end();++it){
    if ((!it->is_symb_of_sommet(at_sin) && !it->is_symb_of_sommet(at_cos)) || (!is_zero(v) && !(it->_SYMBptr->feuille==v)))
      return 0;
    v=it->_SYMBptr->feuille;
  }
  const gen a=dv(v,x)*rad_unit();
  if (is_zero(a) || !free_of(a,x))
    return 0;
  // f(t)*dx/dt, parsed (as trees it took KBs): t__w for t, f__w, v__w, a__w for f, v, a
  const gen P=gen("[f__w,v__w,a__w,t__w]",contextptr),& t=P._VECTptr->back(),
    g=evl(subst(gen("ratnormal(subst(f__w,[sin(v__w),cos(v__w)],[2*t__w/(1+t__w^2),(1-t__w^2)/(1+t__w^2)])*2/(a__w*(1+t__w^2)))",contextptr),
                 vecteur(P._VECTptr->begin(),P._VECTptr->begin()+3),makevecteur(f,v,a),true,contextptr));
  if (!free_of(g,x) || !free_of(_numer(g,contextptr),t))
    return 0;
  const gen G=ap2(_integrate,g,t);
  if (contains(G,at_integrate) || is_undef(G))
    return 0;
  // normalized in t, where the sign of |t-3| is found at once (giac's own answer, normalized in
  // tan(x/2), spent most of its time on the signs of |tan(x/2)-3|); 2sqrt(3), not 6/sqrt(3)
  return quotesubst(normal_args(xcas::has_radical(G)?safe_normal(G):ratn(G)),t,symbolic(at_tan,v/2),contextptr);
}

bool answer_simplify_on=true;
bool answer_simplify(){ // as add_autosimplify, without parsing the setting (~30 ms on the calculator)
  const std::string s=giac::autosimplify(contextptr);
  return answer_simplify_on=!(s.empty() || s=="'nop'" || s=="Nop" || s=="nop");
}
// said in the status bar with the answer: "stored in x", or the values the letters of g hold, "with x = 5"; 0: nothing
const char * answer_note(const giac::gen & g0){
  using namespace giac;
  static char b[40];
  const gen & g=g0.type==_SYMB && g0._SYMBptr->feuille.is_symb_of_sommet(at_sto)?g0._SYMBptr->feuille:g0; // (in autosimplify)
  if (isv(g,at_sto,2)){
    const gen & n=g._SYMBptr->feuille[1];
    if (n.type!=_IDNT || g._SYMBptr->feuille[0].is_symb_of_sommet(at_program) || strlen(n._IDNTptr->id_name)>16) return 0;
    strcpy(b,"stored in ");
    strcat(b,n._IDNTptr->id_name);
    return b;
  }
  const vecteur ids=lidnt(g);
  *b=0;
  for (const_iterateur it=ids.begin();it!=ids.end();++it){
    if (!holds(*it)) continue;
    const std::string v=evl(*it).print(contextptr),n=it->print(contextptr);
    if (strlen(b)+n.size()+v.size()+10>sizeof(b)) break;
    strcat(b,*b?", ":"with ");
    strcat(b,n.c_str()); strcat(b," = "); strcat(b,v.c_str());
  }
  return *b?b:0;
}
void answer_set_simplify(bool on){
  giac::_autosimplify(giac::gen(on?1:0),contextptr); // giac's default (regroup), or none
  answer_simplify_on=on;
}
// where k is in the exponent of something without k (the ratio test: |x^(2k+2)/x^(2k)|,
// (-1)^(k+1)/(-1)^k): 1 in a numerator, 2 in a denominator (of a/b as typed, or of inv()), 3 both
static int expo(const giac::gen & g,const giac::gen & k,bool den){
  using namespace giac;
  if (g.type!=_SYMB)
    return 0;
  const gen & a=g._SYMBptr->feuille;
  if (g.is_symb_of_sommet(at_inv))
    return expo(a,k,!den);
  if (g.is_symb_of_sommet(at_division) && a.type==_VECT && a._VECTptr->size()==2)
    return expo(a[0],k,den)|expo(a[1],k,!den);
  if (g.is_symb_of_sommet(at_pow) && a.type==_VECT && a._VECTptr->size()==2 && free_of(a[0],k) && !free_of(a[1],k))
    return den?2:1;
  if (a.type!=_VECT)
    return expo(a,k,den);
  int r=0;
  for (const_iterateur it=a._VECTptr->begin();it!=a._VECTptr->end() && r!=3;++it)
    r|=expo(*it,k,den);
  return r;
}
// the limit of such a ratio simplified first, as students do: giac's limit was undef for the
// course's radius problems, lim |x^(2k+2)/sqrt(k+1) / (x^(2k)/sqrt(k))| is x^2 (the steps too).
// Only a ratio of such powers (the ratio test's a(k+1)/a(k)): with k in the exponents of one side
// only, simplify and factor gain nothing and took seconds on the calculator (lim (3^x-2^x)/x at 0:
// 1.6 -> 4.7 s, lim (3^x+2^x)^(1/x) at infinity 12.7 -> 15.5 s)
__attribute__((noinline)) giac::gen limit_simp(const giac::gen & g){ // (one copy: the steps call it too)
  using namespace giac;
  if (!isv(g,at_limit,0) || g._SYMBptr->feuille._VECTptr->size()<3)
    return g;
  vecteur v=*g._SYMBptr->feuille._VECTptr;
  const gen f=v[0];
  if (v[1].type!=_IDNT || expo(f,v[1],false)!=3)
    return g;
  const bool ab=f.is_symb_of_sommet(at_abs);
  // evaluated first: simplify of the parsed tree turned (x-2)^(k+1)/(x-2)^k into -x-2
  gen s=_simplify(evl(ab?f._SYMBptr->feuille:f),contextptr);
  if (bad(s))
    return g;
  const vecteur lv=lvar(s); // a rational function (sqrt(k)/sqrt(k+1) stays)
  bool rat=true;
  for (const_iterateur it=lv.begin();it!=lv.end();++it)
    rat=rat && it->type==_IDNT;
  const gen t=rat?_factor(s,contextptr):s; // (x-2)(2k+3)/(3(2k+1)): simplify expanded it, and the limit was undef
  if (!bad(t))
    s=t;
  v[0]=ab?sym1(at_abs,s):s;
  return seq(v,at_limit);
}
giac::gen steps_pw_value(const giac::gen & g,const giac::context * contextptr); // steps_pw.inc
giac::gen steps_lp_value(const giac::gen & g,const giac::context * contextptr); // steps_lp.inc
giac::gen steps_de_first(const giac::gen & input,const giac::context * contextptr);
giac::gen steps_de_value(const giac::gen & input,const giac::gen & s,const giac::context * contextptr); // steps_de.inc
giac::gen steps_nl_value(const giac::gen & g,const giac::context * contextptr); // steps_nl.inc: a system by substitution, its points; 0: not worked out
giac::gen steps_iq_points(const giac::gen & g,const giac::context * contextptr); // steps_iq.inc: two curves' common points; 0: not worked out
giac::gen steps_app(const giac::gen & g,const char ** msg,const giac::context * contextptr); // steps.cc
#if defined FLOWCE_VECTORS || defined HOSTGIAC
bool steps_m3_answer(giac::gen & g,const char ** msg,const giac::context * contextptr); // steps.cc (steps_m3.inc)
giac::gen steps_la_order(const giac::gen & A,const giac::gen & P,const giac::context * contextptr); // steps_la.inc: eigenvectors by their eigenvalues
#endif
giac::gen steps_series_value(const giac::gen & s,const giac::context * contextptr); // steps.cc
giac::gen steps_series_answer(const giac::gen & g,const giac::context * contextptr); // steps.cc
void steps_forget();
giac::gen steps_fixvar(const giac::gen & g,const giac::context * contextptr); // steps.cc
giac::gen steps_epow(const giac::gen & g,const giac::context * contextptr); // steps.cc
bool steps_seqdef(const giac::gen & g,const giac::context * contextptr); // steps.cc
giac::gen steps_seqval(const giac::gen & g,const giac::context * contextptr); // steps.cc
extern const char * steps_divmsg; // steps.cc: why the series diverges (steps_series_answer)
// (DeltaCE) solve(eq,x) with sin, cos or tan of x, in radians: the solutions in [0, 2pi), as
// textbooks ask (giac gives one period around 0: -2pi/3, 2pi/3; tan(x) = 1 only pi/4). One angle u =
// m x + c in all of them: giac's solutions (one of each class, the period of u's functions) and
// those plus periods (2pi/m, pi/m for tan alone); other angles: its general solutions
// (all_trig_solutions, x = pi/4 + n pi: 3 times slower on the calculator), each n giving one
static __attribute__((noinline)) void trig_of(const giac::gen & g,const giac::gen & x,giac::vecteur & v){
  using namespace giac;
  if (g.type!=_SYMB) return;
  const gen & f=g._SYMBptr->feuille;
  if ((g.is_symb_of_sommet(at_sin) || g.is_symb_of_sommet(at_cos) || g.is_symb_of_sommet(at_tan)) && !free_of(f,x)){ v.push_back(g); return; }
  if (f.type!=_VECT){ trig_of(f,x,v); return; }
  for (const_iterateur it=f._VECTptr->begin();it!=f._VECTptr->end();++it) trig_of(*it,x,v);
}
// f a rational function R(w) of w = sqrt(sin(u)) (or of cos(u)), u linear in x, and not of w^2: its integral is
// 2R(w)/sqrt(1-w^4) dw, elliptic (1/(1+sqrt(sin(x)))). giac never found one, after 50 s on the calculator
static __attribute__((noinline)) bool elliptic_trig(const giac::gen & f,const giac::gen & x){
  using namespace giac;
  const gen w(identificateur(" w"));
  vecteur fs,from,to;
  trig_of(f,x,fs);
  if (fs.empty() || fs[0].is_symb_of_sommet(at_tan) || !free_of(dv(fs[0]._SYMBptr->feuille,x),x)) return false;
  const vecteur ps=lop(f,at_pow);
  for (const_iterateur it=ps.begin();it!=ps.end();++it){
    const gen & e=it->_SYMBptr->feuille[1];
    if (it->_SYMBptr->feuille[0]==fs[0] && e.type==_FRAC && e._FRACptr->den==2){ from.push_back(*it); to.push_back(spw(w,e._FRACptr->num)); }
  }
  if (from.empty()) return false;
  from.push_back(fs[0]); to.push_back(spw(w,2));
  const gen R=subst(f,from,to,false,contextptr);
  if (!free_of(R,x) || !algebraic(R)) return false;
  const vecteur q=lop(R,at_pow);
  for (const_iterateur it=q.begin();it!=q.end();++it) if (it->_SYMBptr->feuille[1].type!=_INT_ && !free_of(*it,w)) return false;
  gen P,Q;
  num_den(ratn(R),P,Q); // (only over a sum: sqrt(sin(x))+2 is quick, and its 2x is given)
  return top_sum(Q) && !is_zero(ratn(R-sbs(R,w,-w)));
}
// b + k s in [0, 2pi) ([0, span) if given) for every whole k, in order in out (vals: their values), no copies
static __attribute__((noinline)) void trig_put(const giac::gen & b,const giac::gen & s,double bd,double sd,bool num,giac::vecteur & out,std::vector<double> & vals,double span){
  using namespace giac;
  const bool rd=angle_radian(contextptr);
  const double tp=span>0?span:rd?6.283185307179586:360,e=rd?1e-4:3e-3; // (the calculator's double is a float)
  int k=(int)ceil(-bd/sd-e);
  for (int i=0;i<64 && bd+k*sd<tp-e;++i,++k){
    const double v=bd+k*sd;
    unsigned j=0;
    while (j<vals.size() && vals[j]<v-e) ++j;
    if (j<vals.size() && fabs(vals[j]-v)<e) continue;
    gen r=k?evl(b+k*s):b; // (-pi/6+2pi: 11pi/6)
    if (num) r=evf(r);
    vals.insert(vals.begin()+j,v); out.insert(out.begin()+j,r);
  }
}
// A cos(u) + B sin(u) = 0, u = m x + c: tan(u) = -A/B, one solution [x] (they are pi/m apart); 0 if not
// that (giac's solve rewrote it in tan(u/2), a quadratic with roots: 20 s on the calculator)
static __attribute__((noinline)) giac::gen tan_equation(const giac::gen & eq,const giac::gen & u,const giac::gen & x,const giac::gen & m){
  using namespace giac;
  const gen f=eq.is_equal()?eq._SYMBptr->feuille[0]-eq._SYMBptr->feuille[1]:eq,c(identificateur(" c")),s(identificateur(" s"));
  const gen h=sbs(sbs(f,sym1(at_cos,u),c),sym1(at_sin,u),s);
  if (!free_of(h,x)) return 0;
  const gen A=ratn(sbs(sbs(h,c,1),s,0)),B=ratn(sbs(sbs(h,c,0),s,1));
  if (is_zero(A) || is_zero(B) || !lidnt(makevecteur(A,B)).empty() || !is_zero(ratn(h-A*c-B*s))) return 0;
  return gen(vecteur(1,ratn((atan(_simplify(-A/B,contextptr),contextptr)-ratn(u-m*x))/m)),0);
}
static __attribute__((noinline)) giac::gen trig_interval(const giac::gen & g,double span=0);
// the common period of the functions fs of x in f when it is longer than a turn (sin(x/2): 4pi, tan(x/3): 3pi), else a turn:
// also when an angle is not (a fraction) x + c
static __attribute__((noinline)) giac::gen long_period(const giac::gen & f,const giac::vecteur & fs,const giac::gen & x){
  using namespace giac;
  const gen h=half_turn(),turn=evl(2*h);
  gen a=0,b=0; // (in half turns: a/b)
  for (const_iterateur it=fs.begin();it!=fs.end();++it){
    const gen u=evl(it->_SYMBptr->feuille),m=exact(ratn(dv(u,x)),contextptr);
    if ((m.type!=_INT_ && m.type!=_FRAC) || is_zero(m)) return turn;
    const gen p=evl((it->is_symb_of_sommet(at_tan)?1:2)/abs(m,contextptr)),n=_numer(p,contextptr),d=_denom(p,contextptr);
    a=is_zero(a)?n:lcm(a,n); b=gcd(b,d);
  }
  gen p=evl(a/b);
  for (double hd,y0,y1;is_strictly_greater(p,2,contextptr);p=evl(p/2)){ // (sin(x/2)^2: the same after half of it)
    real_of(p*h/2,hd);
    int k=0;
    for (;k<7;++k){
      const bool d0=at(f,x,(0.11+0.13*k)*hd,y0),d1=at(f,x,(1.11+0.13*k)*hd,y1);
      if (d0!=d1 || (d0 && std::abs(y0-y1)>1e-4*(1+std::abs(y0)))) break;
    }
    if (k<7) return evl(p*h);
  }
  return turn;
}
// p, of value v, into the points q (vals: their values, on: a solution itself), in order; a pole wins over a zero
static __attribute__((noinline)) void ineq_point(const giac::gen & p,double v,bool holds,giac::vecteur & q,std::vector<double> & vals,std::vector<char> & on,double e){
  unsigned j=0;
  while (j<vals.size() && vals[j]<v-e) ++j;
  if (j<vals.size() && fabs(vals[j]-v)<e){ on[j]=on[j] && holds; return; }
  vals.insert(vals.begin()+j,v); on.insert(on.begin()+j,holds); q.insert(q.begin()+j,p);
}
// A or B, equations and inequalities in x: both solved, their bounds cut the line, and each piece and bound is in when a solution
// of either has it (giac: "all x" for x=2 or x=3); g itself when a solution is no number
static __attribute__((noinline)) bool in_piece(const giac::gen & s,const giac::gen & x,double v,double e){
  using namespace giac;
  if (s==x) return true;
  double a,b;
  if (s.is_symb_of_sommet(at_and)){
    const vecteur w=gen2vecteur(s._SYMBptr->feuille);
    for (const_iterateur it=w.begin();it!=w.end();++it) if (!in_piece(*it,x,v,e)) return false;
    return true;
  }
  if (!inequality(s) && !isv(s,at_equal,2)) return real_of(s,a) && fabs(a-v)<e;
  if (!real_of(evl(sbs(s._SYMBptr->feuille[0],x,v)),a) || !real_of(evl(sbs(s._SYMBptr->feuille[1],x,v)),b)) return false;
  if (fabs(a-b)<e) return !s.is_symb_of_sommet(at_inferieur_strict) && !s.is_symb_of_sommet(at_superieur_strict);
  if (isv(s,at_equal,2)) return false;
  return (s.is_symb_of_sommet(at_superieur_strict) || s.is_symb_of_sommet(at_superieur_egal))==(a>b);
}
static __attribute__((noinline)) giac::gen trig_inequality(const giac::gen & g);
static __attribute__((noinline)) giac::gen checked_solve(const giac::gen & g);
static __attribute__((noinline)) giac::gen whole(const giac::gen & v);
static __attribute__((noinline)) giac::gen trig_interval(const giac::gen & g,double span);
// the solutions of each part, a list each; turn: the period of the sines in them (0: none), one for all
static __attribute__((noinline)) bool or_parts(const giac::gen & c,const giac::gen & x,giac::vecteur & w,giac::gen & turn){
  using namespace giac;
  const bool both=two_inequalities(c);
  if (c.is_symb_of_sommet(at_ou) || both){
    const vecteur v=gen2vecteur(c._SYMBptr->feuille);
    if (both){ vecteur t; trig_of(c,x,t); if (t.empty()) goto one; }
    for (const_iterateur it=v.begin();it!=v.end();++it) if ((both && it->is_symb_of_sommet(at_and)) || !or_parts(*it,x,w,turn)) return false;
    return true;
  }
 one:
  if (!inequality(c) && !two_inequalities(c) && !isv(c,at_equal,2)) return false;
  vecteur t;
  trig_of(c,x,t); // (as typed: sin(x)>-2 itself is "true")
  const gen d=t.empty()?gen(0):long_period(evl(c._SYMBptr->feuille[0]-c._SYMBptr->feuille[1]),t,x);
  if (w.size() && !is_zero(ratn(d-turn))) return false; // (sin(x)>0 or x>1)
  turn=d;
  const gen s=t.empty()?eval(checked_solve(sym2(at_solve,c,x)),1,contextptr):inequality(c)?trig_inequality(sym2(at_solve,c,x)):ratn(trig_interval(sym2(at_solve,c,x),0)); // (3pi/2, not -pi/2+2pi)
  if (s.type!=_VECT) return false;
  w.push_back(s);
  return true;
}
static __attribute__((noinline)) void bounds_of(const giac::gen & s,const giac::gen & x,giac::vecteur & b){
  using namespace giac;
  if (s==x) return;
  if (!inequality(s) && !isv(s,at_equal,2) && !s.is_symb_of_sommet(at_and)){ b.push_back(s); return; }
  const vecteur w=gen2vecteur(s._SYMBptr->feuille);
  for (const_iterateur it=w.begin();it!=w.end();++it) bounds_of(*it,x,b);
}
// the pieces of the line cut at q that are in, and the points on, as solutions in x
static __attribute__((noinline)) giac::gen pieces_out(const std::vector<char> & in,const std::vector<char> & on,const giac::vecteur & q,const giac::gen & x){
  using namespace giac;
  vecteur r;
  const int n=q.size();
  for (int i=0;i<=n;++i){
    if (!in[i]){ if (i<n && on[i] && !in[i+1]) r.push_back(q[i]); continue; }
    const int a=i;
    while (i<n && on[i] && in[i+1]) ++i;
    if (!a && i==n) return gen(vecteur(1,x),0);
    const gen lo=a?rel_sym(true,on[a-1],x,q[a-1]):gen(0),hi=i<n?rel_sym(false,on[i],x,q[i]):gen(0);
    r.push_back(!a?hi:i==n?lo:symbolic(at_and,makesequence(lo,hi)));
  }
  return gen(r,0);
}
static __attribute__((noinline)) giac::gen any_of(const giac::gen & g,const giac::gen & c,const giac::gen & x){
  using namespace giac;
  vecteur w,b,q;
  gen turn=0;
  if (!or_parts(c,x,w,turn)) return g;
  const bool all=!c.is_symb_of_sommet(at_ou); // (0<sin(x)<1/2: where both hold)
  for (const_iterateur it=w.begin();it!=w.end();++it) for (const_iterateur jt=it->_VECTptr->begin();jt!=it->_VECTptr->end();++jt) bounds_of(*jt,x,b);
  std::vector<double> vals;
  std::vector<char> on;
  double y,m=1;
  for (const_iterateur it=b.begin();it!=b.end();++it){ if (is_inf(*it)) continue; if (!real_of(*it,y)) return g; if (fabs(y)>m) m=fabs(y); }
  const double e=m*1e-5;
  for (const_iterateur it=b.begin();it!=b.end();++it) if (!is_inf(*it) && real_of(*it,y)) ineq_point(*it,y,true,q,vals,on,e);
  const int n=vals.size();
  std::vector<char> in;
  for (int i=0;i<=n;++i){ // the piece before the bound i, and that bound
    const double v=!n?0:!i?vals[0]-1:i==n?vals[n-1]+1:(vals[i-1]+vals[i])/2;
    in.push_back(all);
    if (i<n) on[i]=all;
    for (const_iterateur it=w.begin();it!=w.end();++it){
      bool p=false,o=false;
      for (const_iterateur jt=it->_VECTptr->begin();jt!=it->_VECTptr->end();++jt){
        if (in_piece(*jt,x,v,e/4)) p=true;
        if (i<n && in_piece(*jt,x,vals[i],e/4)) o=true;
      }
      if (p!=all) in[i]=!all;
      if (i<n && o!=all) on[i]=!all;
    }
  }
  return pieces_out(in,on,q,x);
}
// c, f>g or f=g, at x=v: 1 true, 0 false (or not real), 2 both sides equal, 3 not known (too large). dom: what must not be negative
static __attribute__((noinline)) int rel_at(const giac::gen & c,const giac::gen & x,double v,const giac::vecteur & dom){
  using namespace giac;
  double y[2];
  for (const_iterateur it=dom.begin();it!=dom.end();++it) if (!at(*it,x,v,y[0]) || y[0]<0) return 0; // (ln(-1)-ln(-2) is real)
  int big=0;
  for (int k=0;k<2;++k){
    if (!at(c._SYMBptr->feuille[k],x,v,y[k]) || !(y[k]>=0 || y[k]<=0)) return 0;
    big+=!(y[k]<1e30 && y[k]>-1e30);
  }
  if (big==2) return 3;
  if (!big && fabs(y[0]-y[1])<=1e-5*(fabs(y[0])+fabs(y[1]))) return 2;
  return !isv(c,at_equal,2) && (c.is_symb_of_sommet(at_superieur_strict) || c.is_symb_of_sommet(at_superieur_egal))==(y[0]>y[1]);
}
static __attribute__((noinline)) bool outside(const giac::gen & eq,const giac::gen & x,const giac::gen & u);
// c at one of its bounds q: its sides are equal there up to rounding (sqrt(0) can be sqrt(-1e-7))
static __attribute__((noinline)) bool rel_on(const giac::gen & c,const giac::gen & x,const giac::gen & q){
  using namespace giac;
  if (outside(c,x,q)) return false;
  double y[2];
  for (int k=0;k<2;++k){
    gen v=evf(evl(sbs(c._SYMBptr->feuille[k],x,q)));
    double i;
    if (v.type==_CPLX && real_of(im(v,contextptr),i) && fabs(i)<2e-3) v=re(v,contextptr);
    if (!real_of(v,y[k]) || !(y[k]<1e30 && y[k]>-1e30)) return false;
  }
  if (fabs(y[0]-y[1])<1e-3*(1+fabs(y[0]))) return !c.is_symb_of_sommet(at_superieur_strict) && !c.is_symb_of_sommet(at_inferieur_strict);
  return !isv(c,at_equal,2) && c.is_symb_of_sommet(at_superieur_strict)+c.is_symb_of_sommet(at_superieur_egal)==(y[0]>y[1]);
}
// which pieces between the points vals hold c, by 5 values each; false: a piece where they differ, lo and hi around the place
static __attribute__((noinline)) bool rel_pieces(const giac::gen & c,const giac::gen & x,const giac::vecteur & dom,const std::vector<double> & vals,std::vector<char> & in,double & lo,double & hi){
  using namespace giac;
  static const double far[]={0.07,0.53,1.9,5.3,14.7};
  const int n=vals.size();
  const bool eq=!c.is_symb_of_sommet(at_superieur_strict) && !c.is_symb_of_sommet(at_inferieur_strict);
  in.clear();
  for (int i=0;i<=n;++i){
    int was=-1,k=n?0:-5,tie=0;
    double at0=0;
    for (;k<5;++k){
      double v;
      if (!n) v=k<0?-far[-k-1]:far[k];
      else if (i && i<n) v=vals[i-1]+(vals[i]-vals[i-1])*(0.11+0.19*k);
      else {
        const double b=vals[i?n-1:0],m=fabs(b)>1?fabs(b):1;
        v=i?b+m*far[k]:b-m*far[k];
      }
      const int t=rel_at(c,x,v,dom);
      if (t>1){ tie+=t==2; continue; }
      if (was>=0 && t!=was){ lo=at0; hi=v; return false; }
      was=t; at0=v;
    }
    if (isv(c,at_equal,2)) in.push_back(was<0 && tie>2);
    else in.push_back(was<0?eq && tie:was);
  }
  return true;
}
// the points where f has an edge of its domain or a corner: zeros under roots and in ||, of logarithms and below the bar (hold false)
static __attribute__((noinline)) void edges_of(const giac::gen & c,const giac::gen & x,giac::vecteur & q,std::vector<double> & vals,std::vector<char> & on,double e){
  using namespace giac;
  static const unary_function_ptr * const fs[]={at_sqrt,at_abs,at_pow,at_ln,at_log10,at_inv,at_division};
  double y;
  for (int k=0;k<7;++k){
    const vecteur w=lop(c,fs[k]);
    for (const_iterateur it=w.begin();it!=w.end();++it){
      gen f=it->_SYMBptr->feuille;
      bool hold=k<3;
      if (k==2 || k==6){
        if (f.type!=_VECT || f._VECTptr->size()!=2) continue;
        if (k==2){ hold=!isneg(f[1]); if (hold && f[1].type==_INT_) continue; }
        f=f[k==6];
      }
      if (free_of(f,x)) continue;
      const gen s=ap2(_solve,symb_equal(f,0),x);
      if (s.type!=_VECT) continue;
      for (const_iterateur jt=s._VECTptr->begin();jt!=s._VECTptr->end();++jt)
        if (real_of(*jt,y)) ineq_point(ratn(*jt),y,hold,q,vals,on,e);
    }
  }
}
// f is b^u, x in u and b a number above 1
static __attribute__((noinline)) bool exponent_of(const giac::gen & f,const giac::gen & x,giac::gen & b,giac::gen & u){
  using namespace giac;
  double y;
  if (f.is_symb_of_sommet(at_exp)){ u=f._SYMBptr->feuille; b=symbolic(at_exp,1); return !free_of(u,x); }
  if (!isv(f,at_pow,2) || !free_of(f._SYMBptr->feuille[0],x)) return false;
  b=evl(f._SYMBptr->feuille[0]); u=f._SYMBptr->feuille[1];
  return !free_of(u,x) && real_of(b,y) && y>1;
}
// the zeros of f in powers of one number, 4^x-7*2^x+8 or e^(2x)-e^x-2: those of a polynomial in t = 2^x (giac: 20 s on the
// calculator for each); 0: another kind
static __attribute__((noinline)) giac::gen power_zeros(const giac::gen & f,const giac::gen & x){
  using namespace giac;
  const vecteur w=mergevecteur(lop(f,at_pow),lop(f,at_exp));
  const gen t(identificateur(" t"));
  gen r=f,b0;
  double l,l0=0;
  for (int pass=0;pass<2;++pass) // (the smallest base first)
    for (const_iterateur it=w.begin();it!=w.end();++it){
      gen b,u;
      if (!exponent_of(*it,x,b,u)) continue;
      const gen k=ratn(u/x);
      if (k.type!=_INT_ || !real_of(ln(b,contextptr)*k,l) || l<=0) return 0;
      if (!pass){ if (l0==0 || l<l0){ l0=l; b0=is_one(k)?b:gen(symbolic(at_pow,makesequence(b,k))); } continue; }
      const int m=int(l/l0+0.5);
      if (fabs(l/l0-m)>1e-5) return 0; // (6^x and 2^x)
      r=sbs(r,*it,spw(t,m));
    }
  if (l0==0 || !free_of(r,x)) return 0;
  const gen s=ap2(_solve,symb_equal(evl(r),0),t);
  if (s.type!=_VECT) return 0;
  vecteur z;
  const gen lb=ln(evl(b0),contextptr);
  for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it) if (real_of(*it,l) && l>0) z.push_back(it->type==_SYMB?sym2(at_division,ln(ratn(*it),contextptr),lb):_simplify(ln(*it,contextptr)/lb,contextptr)); // (ln((7+sqrt(17))/2)/ln(2): simplify took 8 s)
  return gen(z,0);
}
// solve(c,x), c an inequality or an equation with ||, without sines: giac's solutions checked by values of c between them and at
// their ends. Where they fail (a domain left out, sqrt(x^2-2x-1)>=0; a branch lost, 4^x-3*2^x<-2; |x-2|+|x-5|=3, an interval) the
// line is cut at the zeros and the edges of the domain, and each piece is in by its values. g itself: letters besides x
static __attribute__((noinline)) giac::gen checked_solve(const giac::gen & g){
  using namespace giac;
  if (!isv(g,at_solve,2) || g._SYMBptr->feuille._VECTptr->back().type!=_IDNT) return g;
  gen c=g._SYMBptr->feuille[0];
  const gen x=g._SYMBptr->feuille[1];
  const bool ineq=inequality(c);
  if (!ineq && !isv(c,at_equal,2)) return g;
  c=symbolic(c._SYMBptr->sommet,makesequence(evl(c._SYMBptr->feuille[0]),evl(c._SYMBptr->feuille[1])));
  if (!ineq){
    bool look=contains(c,at_abs);
    const vecteur w=lop(c,at_pow); // sqrt(x^2-2x+1)=x-1: a square under the root
    for (const_iterateur it=w.begin();!look && it!=w.end();++it){
      gen A,B,C;
      look=(*it)._SYMBptr->feuille[1].type==_FRAC && is_quadratic_wrt((*it)._SYMBptr->feuille[0],x,A,B,C,contextptr) && !is_zero(A) && is_zero(ratn(B*B-4*A*C));
    }
    if (!look) return g;
  }
  if (contains(c,at_sin) || contains(c,at_cos) || contains(c,at_tan) || contains(c,at_piecewise) || free_of(c,x)) return g;
  { const vecteur l=lidnt(c); for (const_iterateur it=l.begin();it!=l.end();++it) if (!(*it==x) && free_name(*it)) return g; }
  if (ineq){ // e^u>e^v, 2^u<16: u>v, u<4
    gen b,u,b2,v;
    const gen L=g._SYMBptr->feuille[0]._SYMBptr->feuille[0],R=g._SYMBptr->feuille[0]._SYMBptr->feuille[1]; // (as typed: giac makes 2^u e^(u ln(2)))
    const bool l=exponent_of(L,x,b,u),r=exponent_of(R,x,b2,v);
    double y;
    if (l!=r && free_of(l?R:L,x) && real_of(l?R:L,y) && y>0){
      const gen k=_simplify(ln(evl(l?R:L),contextptr)/ln(l?b:b2,contextptr),contextptr);
      if (l){ v=k; b2=b; } else { u=k; b=b2; }
    }
    else if (!l || !r) b=0;
    if (!is_zero(b) && b==b2) c=symbolic(c._SYMBptr->sommet,makesequence(u,v));
  }
  vecteur dom;
  { static const unary_function_ptr * const fs[]={at_ln,at_log10,at_sqrt,at_pow};
    for (int k=0;k<4;++k){
      const vecteur w=lop(c,fs[k]);
      for (const_iterateur it=w.begin();it!=w.end();++it){
        const gen & f=it->_SYMBptr->feuille;
        if (k==3 && (f[1].type!=_FRAC || f[1]._FRACptr->den.type!=_INT_ || (f[1]._FRACptr->den.val&1))) continue;
        const gen & u=k==3?f[0]:f;
        if (!free_of(u,x)) dom.push_back(u);
      }
    }
    }
  const bool edged=!dom.empty();
  if (dom.size()<2) dom.clear(); // (alone it is not real there)
  gen z=0;
  if (ineq) z=power_zeros(g._SYMBptr->feuille[0]._SYMBptr->feuille[0]-g._SYMBptr->feuille[0]._SYMBptr->feuille[1],x);
  // (with a root, a logarithm or powers giac's own are slow and often wrong: cut at once)
  const bool own=ineq && (z.type==_VECT || edged);
  const gen s=own?gen(0):ap2(_solve,c,x);
  vecteur bs,q;
  std::vector<double> vals;
  std::vector<char> on,in;
  double y,lo,hi,m=1;
  bool ok=s.type==_VECT;
  if (ok) for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it) bounds_of(*it,x,bs);
  for (const_iterateur it=bs.begin();it!=bs.end();++it){
    if (is_inf(*it) || *it==x) continue;
    if (!real_of(*it,y)) { if (!ineq && lidnt(*it).empty()) return s; ok=false; continue; } // (complex solutions stay)
    if (fabs(y)>m) m=fabs(y);
    ineq_point(*it,y,true,q,vals,on,1e-5*(1+fabs(y)));
  }
  const int n=vals.size();
  if (ok && rel_pieces(c,x,dom,vals,in,lo,hi)){
    for (int i=0;ok && i<=n;++i){
      const double v=!n?0.07:!i?vals[0]-0.53*m:i==n?vals[n-1]+0.53*m:(vals[i-1]+vals[i])/2;
      bool p=false,o=false;
      for (const_iterateur jt=s._VECTptr->begin();jt!=s._VECTptr->end();++jt){
        p=p || in_piece(*jt,x,v,0);
        o=o || (i<n && in_piece(*jt,x,vals[i],2e-6*m));
      }
      ok=p==bool(in[i]) && (i==n || o==rel_on(c,x,q[i])) && !(i<n && in[i] && in[i+1] && o);
    }
    if (ok) return s;
  }
  const double e=m*1e-5;
  if (ineq && z.type!=_VECT) z=ap2(_solve,symb_equal(c._SYMBptr->feuille[0],c._SYMBptr->feuille[1]),x);
  if (z.type==_VECT){
    q.clear(); vals.clear(); on.clear(); // (giac's bounds: not needed)
    for (const_iterateur it=z._VECTptr->begin();it!=z._VECTptr->end();++it) if (real_of(*it,y)) ineq_point(nrm(*it),y,true,q,vals,on,e);
  }
  edges_of(g._SYMBptr->feuille[0],x,q,vals,on,e);
  for (int k=0;!rel_pieces(c,x,dom,vals,in,lo,hi);++k){ // a place giac has no name for: in decimals
    if (k==6) return string2gen("?",false);
    const int t=rel_at(c,x,lo,dom);
    for (int j=0;j<50;++j){
      const double v=(lo+hi)/2;
      if (v==lo || v==hi) break;
      if (rel_at(c,x,v,dom)==t) lo=v; else hi=v;
    }
    ineq_point(whole(gen(fabs((lo+hi)/2)<1e-6?0.0:(lo+hi)/2)),(lo+hi)/2,true,q,vals,on,1e-6*(1+fabs(lo)));
  }
  for (unsigned i=0;i<on.size();++i) on[i]=on[i] && rel_on(c,x,q[i]);
  return pieces_out(in,on,q,x);
}
// solve(f>g,x) (<, <=, >=) with x only in sin, cos and tan: the solutions in [0, 2pi) (one period if it is longer), as trig_interval's (giac: "could
// not be solved"). The zeros and the poles cut the turn, a value gives each piece its sign, and 48 more values (a turn) must agree
// (a zero giac missed); g itself if they do not, or if the equation is not solved
static __attribute__((noinline)) giac::gen trig_inequality(const giac::gen & g){
  using namespace giac;
  const gen & c=g._SYMBptr->feuille._VECTptr->front(), & x=g._SYMBptr->feuille._VECTptr->back();
  const bool up=c.is_symb_of_sommet(at_superieur_strict) || c.is_symb_of_sommet(at_superieur_egal);
  const bool eq=c.is_symb_of_sommet(at_inferieur_egal) || c.is_symb_of_sommet(at_superieur_egal);
  const gen f=evl(c._SYMBptr->feuille[0]-c._SYMBptr->feuille[1]);
  vecteur fs,cut(1,f),q;
  trig_of(f,x,fs);
  const gen turn=long_period(f,fs,x);
  double tp,y;
  if (!real_of(turn,tp)) return g;
  const double e=tp*2e-5;
  unsigned nz=1; // the parts whose zeros are f's
  { const gen l=evl(c._SYMBptr->feuille[0]),r=evl(c._SYMBptr->feuille[1]); // cos(u)-cos(v), sin(u)-sin(v) as a product (giac: 11 s on the calculator for cos(x/2)<cos(x))
    const bool cs=l.is_symb_of_sommet(at_cos) && r.is_symb_of_sommet(at_cos);
    if (cs || (l.is_symb_of_sommet(at_sin) && r.is_symb_of_sommet(at_sin))){
      const gen & u=l._SYMBptr->feuille, & v=r._SYMBptr->feuille;
      const gen p=ratn((u+v)/2),m=ratn((u-v)/2);
      if (!free_of(p,x) && !free_of(m,x)){ cut[0]=symbolic(cs?at_sin:at_cos,p); cut.push_back(symbolic(at_sin,m)); nz=2; }
    } }
  const gen d=_denom(f,contextptr);
  if (!free_of(d,x)) cut.push_back(d);
  for (const_iterateur it=fs.begin();it!=fs.end();++it)
    if (it->is_symb_of_sommet(at_tan)) cut.push_back(symbolic(at_cos,it->_SYMBptr->feuille));
  { const vecteur l=lop(f,at_ln); // (ln(sin(x)) < 0: where sin(x) is 0 too)
    for (const_iterateur it=l.begin();it!=l.end();++it) if (!free_of(*it,x)) cut.push_back(it->_SYMBptr->feuille); }
  std::vector<double> vals;
  std::vector<char> on,in;
  for (unsigned i=0;i<cut.size();++i){
    const gen s=trig_interval(sym2(at_solve,symb_equal(cut[i],0),x),tp);
    if (s.type!=_VECT) return g;
    for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it){
      if (!real_of(*it,y)) return g;
      if (y>tp-e) continue; // (the first solutions, past 2pi)
      ineq_point(ratn(*it),y,i<nz && eq,q,vals,on,e); // (5pi/3, not -pi/3+2pi)
    }
  }
  if (vals.empty() || vals[0]>e) ineq_point(0,0,at(f,x,0,y) && (up?y>0:y<0),q,vals,on,e);
  const int n=vals.size();
  for (int i=0;i<n;++i){ const double b=i+1<n?vals[i+1]:tp; in.push_back(at(f,x,vals[i]+(b-vals[i])*0.47,y) && (up?y>0:y<0)); }
  const double turns=fs.size()>1?tp/(angle_radian(contextptr)?6.283185307179586:360):1;
  const int N=turns<10?int(48*turns+0.5):480; // shortcut: 48 values a turn up to 10 turns, a missed zero shows less beyond
  for (int k=0,i=0;k<N;++k){
    const double t=(k+0.53)*tp/N;
    while (i+1<n && vals[i+1]<t) ++i;
    if (fabs(t-vals[i])>1e-3*tp && (i+1==n || fabs(t-vals[i+1])>1e-3*tp) && bool(in[i])!=(at(f,x,t,y) && (up?y>0:y<0))) return g;
  }
  int far=0; // (sin(pi*x): beyond 2pi, true 1, false 2)
  for (int k=0;k<96;++k) if (at(f,x,tp+(k+0.53)*tp/8,y)) far|=(up?y>0:y<0)?1:2;
  vecteur r;
  for (int i=0;i<n;++i){
    if (!in[i]){ if (on[i]) r.push_back(symb_equal(x,q[i])); continue; }
    const int a=i;
    while (i+1<n && on[i+1] && in[i+1]) ++i;
    const bool last=i+1==n;
    if (!a && last && on[0] && !(far&2)) return gen(vecteur(1,x),0); // (every x)
    const gen lo=symbolic(on[a]?at_superieur_egal:at_superieur_strict,makesequence(x,q[a]));
    const gen hi=symbolic(!last && on[i+1]?at_inferieur_egal:at_inferieur_strict,makesequence(x,last?turn:q[i+1]));
    r.push_back(symbolic(at_and,makesequence(lo,hi)));
    if (!last && on[i+1]) ++i; // (its end: written)
  }
  if (r.empty() && (far&1)) return g; // (its solutions past 2pi: giac's)
  return gen(r,0);
}
// sin(x)>0 or x>1, sin(x)=0 and x^2<100: conditions joined by and, or; those in sines repeat, the others have a last bound. The line
// is cut at all their bounds, a few turns past the outermost, and each piece and point is in by the conditions' own solutions
static bool mx_plain(const giac::gen & c){ // one of them without sines
  using namespace giac;
  if (!c.is_symb_of_sommet(at_ou) && !c.is_symb_of_sommet(at_and)) return !contains(c,at_sin) && !contains(c,at_cos) && !contains(c,at_tan);
  const vecteur v=gen2vecteur(c._SYMBptr->feuille);
  for (const_iterateur it=v.begin();it!=v.end();++it) if (mx_plain(*it)) return true;
  return false;
}
struct mx_leaf { giac::vecteur s; double T; }; // T: its period; 0: none
static __attribute__((noinline)) bool mx_read(const giac::gen & c,const giac::gen & x,std::vector<mx_leaf> & L,giac::vecteur & turns){
  using namespace giac;
  if (c.is_symb_of_sommet(at_ou) || c.is_symb_of_sommet(at_and)){
    const vecteur v=gen2vecteur(c._SYMBptr->feuille);
    for (const_iterateur it=v.begin();it!=v.end();++it) if (!mx_read(*it,x,L,turns)) return false;
    return true;
  }
  if (!inequality(c) && !isv(c,at_equal,2)) return false;
  mx_leaf l;
  vecteur t;
  trig_of(c,x,t);
  gen r=c,s;
  for (const_iterateur it=t.begin();it!=t.end();++it) r=sbs(r,*it,0);
  l.T=0;
  if (t.size() && free_of(r,x)){
    for (const_iterateur it=t.begin();it!=t.end();++it){ const gen m=exact(ratn(dv(evl(it->_SYMBptr->feuille),x)),contextptr); if (m.type!=_INT_ && m.type!=_FRAC) return false; } // (sin(pi*x): no turn in common)
    const gen p=long_period(evl(c._SYMBptr->feuille[0]-c._SYMBptr->feuille[1]),t,x);
    if (!real_of(p,l.T)) return false;
    turns.push_back(ratn(p/half_turn()));
    s=inequality(c)?trig_inequality(sym2(at_solve,c,x)):ratn(trig_interval(sym2(at_solve,c,x),0));
  }
  else s=eval(checked_solve(sym2(at_solve,c,x)),1,contextptr);
  if (s.type!=_VECT) return false;
  l.s=*s._VECTptr;
  L.push_back(l);
  return true;
}
static __attribute__((noinline)) bool mx_at(const giac::gen & c,const giac::gen & x,const std::vector<mx_leaf> & L,unsigned & k,double v,double e){
  using namespace giac;
  const bool any=c.is_symb_of_sommet(at_ou);
  if (any || c.is_symb_of_sommet(at_and)){
    const vecteur w=gen2vecteur(c._SYMBptr->feuille);
    bool r=!any;
    for (const_iterateur it=w.begin();it!=w.end();++it){ const bool b=mx_at(*it,x,L,k,v,e); r=any?r || b:r && b; }
    return r;
  }
  const mx_leaf & l=L[k++];
  if (l.T>0){ v-=l.T*std::floor(v/l.T); if (v>l.T-e) v=0; }
  for (const_iterateur it=l.s.begin();it!=l.s.end();++it) if (in_piece(*it,x,v,e)) return true;
  return false;
}
// the pieces from the point j to the point o (a gap at both), by taken off each bound and Kt put on
static __attribute__((noinline)) giac::gen mx_run(const std::vector<char> & in,const std::vector<char> & on,const giac::vecteur & q,int j,int o,const giac::gen & by,const giac::gen & Kt,const giac::gen & x){
  using namespace giac;
  std::vector<char> I(in.begin()+j,in.begin()+o+1),O(on.begin()+j,on.begin()+o);
  if (I.back()){ O.push_back(false); I.push_back(false); } // (cos(x)<1: up to the next point)
  I[0]=false;
  vecteur Q;
  for (unsigned i=0;i<O.size();++i){ const gen b=ratn(q[j+i]-by); Q.push_back(is_zero(b)?Kt:is_zero(Kt)?b:gen(symb_plus(Kt,b))); }
  return pieces_out(I,O,Q,x);
}
static __attribute__((noinline)) giac::gen mixed_solve(const giac::gen & c,const giac::gen & x){ // 0: another kind
  using namespace giac;
  static char why[40];
  std::vector<mx_leaf> L;
  vecteur turns,q;
  std::vector<double> vals;
  std::vector<char> on,in;
  if (!mx_read(c,x,L,turns) || turns.empty()) return 0;
  gen a=1,b=0;
  for (const_iterateur it=turns.begin();it!=turns.end();++it){ if (it->type!=_INT_ && it->type!=_FRAC) return 0; a=lcm(a,_numer(*it,contextptr)); b=gcd(b,_denom(*it,contextptr)); }
  const gen turn=ratn(a/b*half_turn());
  double T,y,lo=0,hi=0;
  if (!real_of(turn,T)) return 0;
  bool ends=false;
  double m=T;
  for (unsigned i=0;i<L.size();++i) if (L[i].T==0){
    vecteur w;
    for (const_iterateur it=L[i].s.begin();it!=L[i].s.end();++it) bounds_of(*it,x,w);
    for (const_iterateur it=w.begin();it!=w.end();++it){
      if (is_inf(*it)) continue;
      if (!real_of(*it,y)) return 0;
      if (!ends || y<lo) lo=y;
      if (!ends || y>hi) hi=y;
      ends=true;
      ineq_point(*it,y,true,q,vals,on,1e-5*T);
    }
  }
  if (fabs(lo)>m) m=fabs(lo);
  if (fabs(hi)>m) m=fabs(hi);
  const double e=m*2e-5;
  const int k0=ends?int(std::floor(lo/T+1e-5))-2:0,k1=ends?int(std::ceil(hi/T-1e-5))+2:0;
  if (k1-k0>16) return 0; // shortcut: 12 turns between the outer bounds, more would be a page of pieces
  for (unsigned i=0;i<L.size();++i) if (L[i].T>0){
    vecteur w;
    for (const_iterateur it=L[i].s.begin();it!=L[i].s.end();++it) bounds_of(*it,x,w);
    const int per=int(T/L[i].T+0.5);
    for (const_iterateur it=w.begin();it!=w.end();++it){
      if (!real_of(*it,y)) return 0;
      for (int k=k0*per;k<=k1*per+per-1;++k){
        const double v=y+k*L[i].T;
        if (!ends && v>T-e) continue;
        ineq_point(ratn(*it+turn*gen(k)/gen(per)),v,true,q,vals,on,e);
        if (vals.size()>160) return 0;
      }
    }
  }
  if (!ends) ineq_point(0,0,true,q,vals,on,e);
  int n=vals.size();
  if (!n) return 0;
  for (int i=0;i<=n;++i){
    unsigned k=0;
    in.push_back(!ends && !i?false:mx_at(c,x,L,k,!i?vals[0]-0.01*T:i==n?!ends?(vals[n-1]+T)/2:vals[n-1]+0.01*T:(vals[i-1]+vals[i])/2,e/4));
    k=0;
    if (i<n) on[i]=mx_at(c,x,L,k,vals[i],e/2);
  }
  if (!ends){ // (one turn, as sin(x)>0 alone)
    if (!in[n]) return pieces_out(in,on,q,x);
    ineq_point(turn,T,false,q,vals,on,e); in.push_back(false);
    if (n==1 && on[0]) return gen(vecteur(1,x),0);
    return pieces_out(in,on,q,x);
  }
  for (int i=n-1;i>=0;--i) if (in[i]==in[i+1] && bool(on[i])==bool(in[i])){ // (nothing changes there)
    vals.erase(vals.begin()+i); on.erase(on.begin()+i); q.erase(q.begin()+i); in.erase(in.begin()+i);
  }
  n=vals.size();
  // the ends of the line: nothing, all of it, or the same pieces each turn
  bool rep[2];
  for (int s=0;s<2;++s){
    bool all=true,none=true;
    for (int i=0;i<n;++i) if (s?vals[i]>hi+e:vals[i]<lo-e){ const bool p=in[s?i+1:i]; all=all && p && on[i]; none=none && !p && !on[i]; }
    rep[s]=!all && !none;
  }
  gen tn=turn;
  int per=1;
  for (int half=0;half<2 && (rep[0] || rep[1]);++half){ // (tan(x)=1: every pi)
    bool same=true;
    for (int i=0;same && i<n;++i) for (int s=0;s<2;++s){
      if (!rep[s] || (s?vals[i]<hi+e || vals[i]>vals[n-1]-T:vals[i]>lo-e || vals[i]<vals[0]+T)) continue;
      int o=0;
      while (o<n && fabs(vals[o]-vals[i]-(s?T/2:-T/2))>e) ++o;
      if (o==n || on[o]!=on[i] || in[o]!=in[i] || in[o+1]!=in[i+1]) same=false;
    }
    if (!same) break;
    T/=2; tn=ratn(tn/2); per*=2;
  }
  // where a turn begins: after a gap (one point: cos(x)<1), the first such place past a multiple of T
  double from=T;
  for (int i=0;i<n;++i) for (int s=0;s<2;++s)
    if (rep[s] && (s?vals[i]>hi+e:vals[i]<lo-e) && !(in[i] && on[i]) && (on[i] || in[i+1])){ double v=vals[i]-T*std::floor(vals[i]/T); if (v>T-e) v=0; if (v<from) from=v; }
  const gen K(identificateur("k"));
  if (K==x) return 0;
  const gen Kt=angle_radian(contextptr)?gen(ratn(tn/cst_pi)*K)*cst_pi:tn*K;
  gen shown=0;
  int cut[2]={0,n},first[2]={0,0},j0=0,m0=-1,k0r=0;
  for (int s=1;s>=0;--s) if (rep[s]){
    bool any=false;
    for (int k=int(std::floor((s?vals[n-1]:vals[0]-T)/T));;k+=s?-1:1){ // from the far end in, as long as the pieces are the same
      int j=0,o;
      while (j<n && vals[j]<from+k*T-e) ++j;
      for (o=j;o<n && vals[o]<from+(k+1)*T-e;) ++o;
      if (!any && (o==n || j==n || fabs(vals[j]-from-k*T)>e || fabs(vals[o]-from-(k+1)*T)>e)){ if (k<-99 || k>99) return 0; continue; }
      if (o==j || (in[j] && on[j]) || (in[o] && (o==n || on[o]))){ if (any) break; return 0; }
      const int w=vals[o-1]-k*T>T+e; // (-pi/2 to pi/2, not 3pi/2 to 5pi/2)
      if (m0<0){
        shown=mx_run(in,on,q,j,o,gen(k+w)*tn,Kt,x);
        if (shown.type!=_VECT || shown._VECTptr->empty()) return 0;
        j0=j; m0=o-j; k0r=k;
      }
      else { // (by their values: asin(...) is not written alike each turn)
        bool same=o-j==m0 && in[o]==in[j0+m0];
        for (int i=0;same && i<=m0;++i) if (i<m0 || in[o])
          same=fabs(vals[j+i]-vals[j0+i]-(k-k0r)*T)<e && (i==m0 || (on[j+i]==on[j0+i] && (!i || in[j+i]==in[j0+i])));
        if (!same){ if (any) break; return 0; }
      }
      any=true; first[s]=k+w; cut[s]=s?j:o;
    }
    if (!any) return 0;
  }
  vecteur r;
  std::vector<char> I,O;
  if (rep[0] && rep[1] && first[0]+1>=first[1]){ // (sin(x)>0 or x=2: one turn from 0, as sin(x)>0 alone)
    int j=0,o;
    while (j<n && vals[j]<-e) ++j;
    for (o=j;o<n && vals[o]<T*per-e;) ++o;
    I.assign(in.begin()+j,in.begin()+o+1); O.assign(on.begin()+j,on.begin()+o);
    vecteur Q(q.begin()+j,q.begin()+o);
    if (I[0] && (O.empty() || vals[j]>e)){ I.insert(I.begin(),false); O.insert(O.begin(),true); Q.insert(Q.begin(),0); }
    I[0]=false;
    if (I.back()){ I.push_back(false); O.push_back(false); Q.push_back(turn); }
    return pieces_out(I,O,Q,x);
  }
  I.assign(in.begin()+cut[0],in.begin()+cut[1]+1); O.assign(on.begin()+cut[0],on.begin()+cut[1]);
  vecteur Q(q.begin()+cut[0],q.begin()+cut[1]);
  if (rep[0]) I[0]=false;
  if (rep[1] && I.back()){ I.push_back(false); O.push_back(false); Q.push_back(q[cut[1]]); }
  if (O.size() || !(rep[0] || rep[1])){ const gen g=pieces_out(I,O,Q,x); if (g.type!=_VECT) return 0; r=*g._VECTptr; }
  if (!rep[0] && !rep[1]) return gen(r,0);
  if (r.size()+shown._VECTptr->size()>9) return 0;
  r.insert(r.end(),shown._VECTptr->begin(),shown._VECTptr->end());
  if (rep[0] && rep[1]) sprintf(why,"for k \xe2\x89\xa4 %d and k \xe2\x89\xa5 %d",first[0],first[1]);
  else sprintf(why,rep[0]?"for k \xe2\x89\xa4 %d":"for k \xe2\x89\xa5 %d",first[rep[1]]);
  steps_why=why;
  return gen(r,0);
}
static __attribute__((noinline)) giac::gen joined_of(const giac::gen & no,const giac::gen & c,const giac::gen & x){ // the pieces, a list; else no
  using namespace giac;
  const bool sines=contains(c,at_sin) || contains(c,at_cos) || contains(c,at_tan),mixed=sines && mx_plain(c);
  gen r=no;
  for (int k=0;k<2 && r.type!=_VECT;++k){ // (the likelier first: each solves them all)
    if ((k==0)==mixed){ if (sines){ const gen m=mixed_solve(c,x); if (m.type==_VECT) r=m; } }
    else if (c.is_symb_of_sommet(at_ou) || two_inequalities(c)){ const gen m=any_of(no,c,x); if (m.type==_VECT || !mixed) r=m; }
  }
  return r;
}
// the steps' (steps.cc): note is the turns' k, "k<=-1 or k>=1"
bool joined_solve(const giac::gen & c,const giac::gen & x,giac::gen & r,std::string & note){
  using namespace giac;
  const char * const old=steps_why;
  steps_why=0;
  r=joined_of(0,c,x);
  if (r.type!=_VECT && c.is_symb_of_sommet(at_and)) r=eval(checked_solve(sym2(at_solve,c,x)),1,contextptr);
  if (r.type==_VECT && steps_why) for (const char * p=steps_why+4;*p;){ // "for k \xe2\x89\xa4 -1 and k ..."
    if (!strncmp(p," and ",5)){ note+=" or "; p+=5; }
    else if (*p=='\xe2'){ note+=p[2]=='\xa4'?"<=":">="; p+=3; }
    else { if (*p!=' ') note+=*p; ++p; }
  }
  steps_why=old;
  return r.type==_VECT;
}
// solve(a^u=c,x), u of degree 2 or more in x, a and c numbers: u = ln(c)/ln(a) solved (giac: 24 s on the calculator for
// 3^(x^2-2)=4); g itself if it is not that, or if a solution is not real
static __attribute__((noinline)) giac::gen power_equation(const giac::gen & g){
  using namespace giac;
  if (!isv(g,at_solve,2)) return g;
  const gen & eq=g._SYMBptr->feuille._VECTptr->front(), & x=g._SYMBptr->feuille._VECTptr->back();
  if (x.type!=_IDNT || !isv(eq,at_equal,2)) return g;
  gen l=evl(eq._SYMBptr->feuille[0]),c=evl(eq._SYMBptr->feuille[1]);
  if (free_of(l,x)) swapgen(l,c);
  gen u,k;
  if (l.is_symb_of_sommet(at_exp)) u=l._SYMBptr->feuille;
  else if (isv(l,at_pow,2) && l._SYMBptr->feuille[0].type==_INT_ && l._SYMBptr->feuille[0].val>1){ u=l._SYMBptr->feuille[1]; k=ln(l._SYMBptr->feuille[0],contextptr); }
  else return g;
  if ((c.type!=_INT_ && c.type!=_FRAC) || !is_strictly_positive(c,contextptr) || lvarx(u,x)!=vecteur(1,x) || free_of(dv(u,x),x)) return g;
  const gen K=identificateur(" k"),s=ap2(_solve,symb_equal(u,K),x);
  k=is_zero(k)?ln(c,contextptr):_simplify(ln(c,contextptr)/k,contextptr);
  if (s.type!=_VECT || s._VECTptr->empty()) return g;
  vecteur r;
  std::vector<double> vals;
  std::vector<char> on;
  double y;
  for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it){
    const gen v=evl(sbs(*it,K,k));
    if (!real_of(v,y)) return g;
    ineq_point(v,y,true,r,vals,on,1e-5); // (in order)
  }
  return gen(r,0);
}
// solve(tan(x/2)=cos(x-pi/3),x): a tangent, angles of two speeds and one of them shifted (giac's solve went on forever
// on the calculator): none here, answer_after looks for the roots in decimals
static __attribute__((noinline)) bool endless_trig(const giac::gen & e,const giac::gen & x){
  using namespace giac;
  if (!contains(e,at_tan)) return false;
  const unary_function_ptr * const fs[]={at_sin,at_cos,at_tan};
  gen speed=0;
  bool two=false,shift=false;
  for (int k=0;k<3;++k){
    const vecteur l=lop(e,fs[k]);
    for (const_iterateur it=l.begin();it!=l.end();++it){
      gen a,b;
      if (!is_linear_wrt(it->_SYMBptr->feuille,x,a,b,contextptr)) return false;
      if (is_zero(a)) continue;
      two=two || (!is_zero(speed) && !is_zero(ratn(a*a-speed*speed)));
      shift=shift || !is_zero(b);
      speed=a;
    }
  }
  return two && shift;
}
static __attribute__((noinline)) giac::gen trig_interval(const giac::gen & g,double span){
  using namespace giac;
  if (!isv(g,at_solve,2)) return g;
  gen eq0=g._SYMBptr->feuille._VECTptr->front();
  const gen x=g._SYMBptr->feuille._VECTptr->back(),h=half_turn();
  vecteur fs;
  if (contains(eq0,at_sec) || contains(eq0,at_csc) || contains(eq0,at_cot)) eq0=evl(eq0); // (in sin and cos)
  trig_of(eq0,x,fs);
  if (x.type!=_IDNT || fs.empty()) return g;
  if (two_inequalities(eq0)) return any_of(string2gen("?",false),eq0,x); // (0<sin(x)<1/2: giac said "no solution")
  gen t=eq0; // (x only inside them: sin(x) = x/2 is not periodic)
  for (const_iterateur it=fs.begin();it!=fs.end();++it) t=sbs(t,*it,0);
  if (!free_of(t,x)) return g;
  if (isv(eq0,at_inferieur_strict,2) || isv(eq0,at_inferieur_egal,2) || isv(eq0,at_superieur_strict,2) || isv(eq0,at_superieur_egal,2)){
    const gen r=trig_inequality(g); // (not solved: said so; giac's own were wrong, sin(x)+sin(x/2)>1 was x<pi)
    return r==g?string2gen("?",false):r;
  }
  if (!angle_radian(contextptr) && eq0.is_equal()) // two angles in degrees (sin(2x)=cos(x)): solved in radians, giac's own were wrong
    for (unsigned i=1;i<fs.size();++i){
      if (evl(fs[i]._SYMBptr->feuille)==evl(fs[0]._SYMBptr->feuille)) continue;
      vecteur to;
      for (const_iterateur it=fs.begin();it!=fs.end();++it) to.push_back(sym1(&it->_SYMBptr->sommet,ratn(evl(sbs(it->_SYMBptr->feuille,x,x*180/cst_pi)*cst_pi/180))));
      const gen e=subst(eq0,fs,to,true,contextptr);
      angle_radian(true,contextptr);
      const gen r=trig_interval(sym2(at_solve,e,x),span*0.0174532925);
      angle_radian(false,contextptr);
      return r.type==_VECT?ratn(r*180/cst_pi):string2gen("?",false);
    }
  const bool num=has_num_coeff(eq0);
  const gen eq=evl(num?exact(eq0,contextptr):eq0);
  if (eq.is_equal() && endless_trig(eq,x)) return vecteur();
  if (span==0){ // cos(x/2) = 1/2: 2pi/3 and 10pi/3, one period
    double turn=0;
    const gen T=long_period(eq.is_equal()?eq._SYMBptr->feuille[0]-eq._SYMBptr->feuille[1]:eq,fs,x);
    if (!(T==evl(2*h)) && real_of(T,turn)) span=turn;
  }
  // one angle u = m x + c (m a fraction): its period
  gen u=evl(fs[0]._SYMBptr->feuille),P=0;
  bool sc=false,one=true;
  for (const_iterateur it=fs.begin();it!=fs.end();++it){
    one=one && evl(it->_SYMBptr->feuille)==u;
    sc=sc || !it->is_symb_of_sommet(at_tan);
  }
  const gen m=dv(u,x);
  if (one && (m.type==_INT_ || m.type==_FRAC) && !is_zero(m) && free_of(ratn(u-m*x),x))
    P=evl((sc?2*h:h)/abs(m,contextptr));
  gen s=is_zero(P) || !sc?gen(0):tan_equation(eq,fs[0]._SYMBptr->feuille,x,m);
  if (s.type==_VECT) P=evl(h/abs(m,contextptr));
  const bool old=all_trig_sol(contextptr);
  if (is_zero(P)) all_trig_sol(true,contextptr);
  if (s.type!=_VECT) s=ap2(_solve,eq,x);
  all_trig_sol(old,contextptr);
  if (s.type!=_VECT) return g;
  if (s._VECTptr->empty()) return s; // (no solution: not solved again)
  vecteur out;
  std::vector<double> vals;
  double bd,sd;
  if (!is_zero(P) && real_of(P,sd)){
    if (sc && eq.is_equal()){ // sin(x)cos(x), cos(x)/sin(x): the same after half of it, where giac's solutions can miss one
      const gen f=eq._SYMBptr->feuille[0]-eq._SYMBptr->feuille[1];
      double y0,y1;
      int k=0;
      while (k<3 && at(f,x,(0.11+0.13*k)*sd,y0) && at(f,x,(0.61+0.13*k)*sd,y1) && std::abs(y0-y1)<=1e-4*(1+std::abs(y0))) ++k;
      if (k==3){ P=evl(P/2); sd/=2; }
    }
    for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it){
      if (!real_of(*it,bd)) return g;
      trig_put(*it,P,bd,sd,num,out,vals,span);
    }
    if (out.empty()){ // none in [0, 2pi): those of the first period, as the steps (sin(x/2) = -1/2: 7pi/3, 11pi/3)
      for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it){
        real_of(*it,bd);
        const int n=(int)floor(bd/sd+1e-4);
        const double w=bd-n*sd;
        unsigned j=0;
        while (j<vals.size() && vals[j]<w-1e-3) ++j;
        if (j<vals.size() && fabs(vals[j]-w)<1e-3) continue;
        const gen b=ratn(*it-n*P);
        out.insert(out.begin()+j,num?evf(b):b);
        vals.insert(vals.begin()+j,w);
      }
    }
    return out.empty()?g:gen(out,0);
  }
  for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it){
    if (has_i(*it)) return g;
    const vecteur ids=lidnt(*it);
    gen n=0;
    for (const_iterateur j=ids.begin();j!=ids.end();++j)
      if (evf(*j).type!=_DOUBLE_){ if (!is_zero(n) || *j==x) return g; n=*j; } // (pi is a number)
    if (is_zero(n)) return g; // (not periodic)
    const gen b=ratn(sbs(*it,n,0)),st=ratn(sbs(*it,n,1)-b);
    if (!real_of(b,bd) || !real_of(st,sd) || sd==0) return g;
    trig_put(b,sd<0?-st:st,bd,fabs(sd),num,out,vals,span);
  }
  return out.empty()?g:gen(out,0); // (none in [0, 2pi): sin(x/4) = 1, giac's)
}
// integrate(c*t^E,t,0,U), E with another name in it (a series' term, 4k+2): c U^(E+1)/(E+1), the
// course's term by term integration (giac had no value: "diverges" was said); 0 if not that
static giac::gen term_integral(const giac::gen & g){
  using namespace giac;
  if (!g.is_symb_of_sommet(at_integrate) || g._SYMBptr->feuille.type!=_VECT || g._SYMBptr->feuille._VECTptr->size()!=4)
    return 0;
  const vecteur & v=*g._SYMBptr->feuille._VECTptr;
  const gen & t=v[1];
  if (t.type!=_IDNT || !is_zero(eval(v[2],1,contextptr)))
    return 0;
  const gen f=eval(v[0],1,contextptr);
  vecteur w=f.is_symb_of_sommet(at_prod) && f._SYMBptr->feuille.type==_VECT?*f._SYMBptr->feuille._VECTptr:vecteur(1,f);
  gen E=undef,c=1;
  for (const_iterateur it=w.begin();it!=w.end();++it){
    if (it->is_symb_of_sommet(at_pow) && it->_SYMBptr->feuille._VECTptr->front()==t && lidnt(it->_SYMBptr->feuille._VECTptr->back()).size() && free_of(it->_SYMBptr->feuille._VECTptr->back(),t) && is_undef(E))
      E=it->_SYMBptr->feuille._VECTptr->back();
    else if (free_of(*it,t))
      c=c*(*it);
    else
      return 0;
  }
  if (is_undef(E))
    return 0;
  const gen E1=normal(E+1,contextptr);
  return c*sym2(at_pow,v[3],E1)/E1;
}
#if defined FLOWCE_SERIES || defined HOSTGIAC
// does the power series' term f converge at x=c, an end of its interval? There f = q r^n, r 1 or -1, q like n^-p
// (n q'/q goes to -p): p > 1, or p > 0 when it alternates; with ln(n), a limit gives p, and alternating it is q
// that goes to 0. False also when q is of another kind
// shortcut: with n! left in q, or 1/(n*ln(n)^2) (p = 1), the end stays open, untested
static __attribute__((noinline)) bool converges_at(const giac::gen & f,const giac::gen & n,const giac::gen & x,const giac::gen & c){
  using namespace giac;
  gen r=1,q=1,P,Q;
  split_geo(sbs(f,evl(sym1(at_cos,n*cst_pi)),pow(minus_one,n,contextptr)),n,r,q,1); // (before x=c: (-2)^(2n) came as ((-1)^n 2^n)^2)
  r=nrm(sbs(r,x,c));
  q=sbs(q,x,c);
  if ((!is_one(r) && !is_minus_one(r)) || free_of(q,n)) return false;
  double p=0;
  if (contains(q,at_ln)){
    gen h=q;
    const vecteur lq=lop(q,at_ln);
    for (const_iterateur it=lq.begin();it!=lq.end();++it) h=sbs(h,*it,n); // (ln(n+1) too)
    if (!algebraic(h)) return false;
    const gen l=_limit(makesequence(is_one(r)?-n*dv(q,n)/q:q,n,plus_inf),contextptr);
    return real_of(l,p) && (is_one(r)?p>1.0001:p==0);
  }
  if (!algebraic(q)) return false;
  num_den(ratn(n*dv(q,n)/q),P,Q);
  const gen dp=ap2(_degree,P,n),dq=ap2(_degree,Q,n);
  if (dp.type!=_INT_ || dq.type!=_INT_ || dp.val>dq.val || (dp.val==dq.val && !real_of(-ap2(_lcoeff,P,n)/ap2(_lcoeff,Q,n),p))) return false;
  return is_one(r)?p>1.0001:p>1e-4;
}
// the steps' interval of a power series (the name "0<x<2", open), its ends tested: 0<=x<2 for the sum of (x-1)^n/n
static __attribute__((noinline)) giac::gen series_interval(const giac::gen & g){
  using namespace giac;
  const gen r=steps_series_value(g,contextptr);
  if (r.type!=_IDNT) return r;
  const char * s=r._IDNTptr->id_name,* a=strchr(s,'<'),* b=a?strchr(a+1,'<'):0;
  if (!b || strstr(s,"oo") || a[1]=='=' || b[1]=='=') return r;
  const std::string lo(s,a-s),nm(a+1,b-a-1),hi(b+1);
  const vecteur & v=*g._SYMBptr->feuille._VECTptr;
  const gen f=evl(v[0]),x(nm,contextptr);
  if (x.type!=_IDNT) return r;
  std::string t=lo;
  t+=converges_at(f,v[1],x,evl(gen(lo,contextptr)))?"<=":"<";
  t+=nm;
  t+=converges_at(f,v[1],x,evl(gen(hi,contextptr)))?"<=":"<";
  t+=hi;
  return gen(identificateur(t));
}
// Degrees, with a function of an angle: the known series are in radians
static bool needs_radians(const giac::gen & g){
  using namespace giac;
  return !angle_radian(contextptr) && (contains(g,at_sin) || contains(g,at_cos) || contains(g,at_tan) || contains(g,at_atan) || contains(g,at_asin) || contains(g,at_acos));
}
// p_n about a != 0 written in powers of x-a, as on paper: c_0 + c_1 (x-a) + ..., -(x-1) kept whole
// (giac's sum made it 1-x+1); P itself if not a polynomial
static giac::gen taylor_form(const giac::gen & P,const giac::gen & tin){
  using namespace giac;
  if (!tin.is_symb_of_sommet(at_series) && !tin.is_symb_of_sommet(at_taylor)) return P;
  const vecteur & v=*tin._SYMBptr->feuille._VECTptr;
  const unsigned at=tin.is_symb_of_sommet(at_taylor)?3:2; // (taylor(f,x,n,a) as on the TI-89, series(f,x,a,n))
  gen x=v[1],a=v.size()>at?v[at]:gen(0);
  if (x.is_symb_of_sommet(at_equal)){ a=x._SYMBptr->feuille[1]; x=x._SYMBptr->feuille[0]; }
  a=eval(a,1,contextptr);
  if (x.type!=_IDNT || is_zero(a) || !lidnt(a).empty() || P.type!=_SYMB || !lop(P,at_order_size).empty()) return P;
  { const vecteur ids=lidnt(P); if (ids.size()!=1 || !(ids.front()==x)) return P; }
  const gen t(identificateur(" t"));
  const gen Q=expand(subst(P,x,t+a,false,contextptr),contextptr),d=_degree(makesequence(Q,t),contextptr);
  if (d.type!=_INT_ || d.val<1 || d.val>40 || !is_zero(_degree(makesequence(_denom(Q,contextptr),t),contextptr))) return P;
  const gen h=symbolic(at_plus,gen(makevecteur(x,is_strictly_positive(a,contextptr)?symbolic(at_neg,a):-a),_SEQ__VECT)); // (x-1, x+2)
  vecteur ts;
  for (int k=0;k<=d.val;++k){
    const gen c=ratnormal(_coeff(makesequence(Q,t,k),contextptr),contextptr);
    if (is_zero(c)) continue;
    const gen hk=k==1?h:symbolic(at_pow,gen(makevecteur(h,k),_SEQ__VECT));
    const bool ng=c.is_symb_of_sommet(at_plus)?is_strictly_positive(-c,contextptr):c.print(contextptr)[0]=='-'; // (cos(3) < 0 has no sign to take out)
    const gen ac=ng?-c:c;
    gen term;
    if (!k) term=ac;
    else if (is_one(ac)) term=hk;
    else if (ac.type==_FRAC){ const gen nu=ac._FRACptr->num,de=ac._FRACptr->den; term=symbolic(at_prod,gen(makevecteur(is_one(nu)?hk:symbolic(at_prod,gen(makevecteur(nu,hk),_SEQ__VECT)),symbolic(at_inv,de)),_SEQ__VECT)); } // ((x-2)/4, 3*(x+2)^2/2)
    else term=symbolic(at_prod,gen(makevecteur(ac,hk),_SEQ__VECT));
    ts.push_back(ng?symbolic(at_neg,term):term);
  }
  if (ts.empty()) return 0;
  return ts.size()==1?ts[0]:symbolic(at_plus,gen(ts,_SEQ__VECT)); // (after eval: printed as built)
}
#endif
// degrees: sin(u) is sin(u*pi/180) in radians, asin(u) 180/pi of it (back: of a result, the other way)
static giac::gen degree_node(const giac::gen & g,const giac::gen & f,const giac::gen & back){
  using namespace giac;
  const unary_function_ptr & s=g._SYMBptr->sommet;
  const gen k=is_zero(back)?cst_pi/180:180/cst_pi;
  if (s==at_sin || s==at_cos || s==at_tan) return sym1(&s,f*k);
  if (s==at_asin || s==at_acos || s==at_atan) return sym1(&s,f)/k;
  return sym1(&s,f);
}
giac::gen steps_pw_join(const giac::gen & g,const giac::gen & x,const giac::context * contextptr); // steps_pw.inc
// solve(eq,x) with piecewise functions in eq: each piece's solutions, those its condition (and none before it)
// lets through; giac lost them all when no piece is without a condition. "?": could not be solved
static __attribute__((noinline)) giac::gen cases_solve(const giac::gen & g){
  using namespace giac;
  gen eq=g._SYMBptr->feuille[0];
  const gen x=g._SYMBptr->feuille[1],no=string2gen("?",false);
  vecteur p=lop(eq,at_piecewise);
  const bool two=p.size()>1 && x.type==_IDNT && isv(eq,at_equal,2);
  if (two){ // (several: left minus right as one, each condition whole)
    const gen j=steps_pw_join(eq._SYMBptr->feuille[0]-eq._SYMBptr->feuille[1],x,contextptr);
    if (!is_undef(j)){ eq=symb_equal(j,0); p=vecteur(1,j); }
  }
  if (p.size()!=1 || x.type!=_IDNT || inequality(eq)) return g;
  const vecteur v=gen2vecteur(p[0]._SYMBptr->feuille);
  vecteur r;
  for (unsigned i=0;i<v.size();i+=2){
    const bool last=i+1==v.size();
    const gen ei=subst(eq,p[0],v[last?i:i+1],false,contextptr);
    if (free_of(ei,x)){ // (4 = 4 where x < 0: all of that piece)
      const gen t=isv(ei,at_equal,2)?ratnormal(ei._SYMBptr->feuille[0]-ei._SYMBptr->feuille[1],contextptr):ratnormal(ei,contextptr);
      if (!is_zero(t)) continue;
      if (two && isv(v[i],at_equal,2)){ if (!equalposcomp(r,v[i]._SYMBptr->feuille[1])) r.push_back(v[i]._SYMBptr->feuille[1]); continue; } // (one point)
      if (!two && (last || i)) return no; // (its condition alone does not say where it holds)
      r.push_back(v[i]);
      continue;
    }
    const gen s=eval(sym2(at_solve,ei,x),1,contextptr);
    if (s.type!=_VECT) return no;
    for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it){
      gen u=isv(*it,at_equal,2)?it->_SYMBptr->feuille[1]:*it;
      if (!lidnt(evalf(u,1,contextptr)).empty()) return no; // (sin(x)=0's n, or every x of the piece)
      bool ok=true;
      for (unsigned k=0;ok && k<=i && k+1<v.size();k+=2){
        gen t=eval(subst(v[k],x,u,false,contextptr),1,contextptr);
        if (isv(t,at_equal,2)) t=is_zero(ratnormal(t._SYMBptr->feuille[0]-t._SYMBptr->feuille[1],contextptr))?1:0;
        if (!is_zero(t) && !is_one(t)) t=eval(subst(v[k],x,evalf_double(u,1,contextptr),false,contextptr),1,contextptr);
        if (!is_zero(t) && !is_one(t)) return no;
        ok=is_one(t)==(k==i);
      }
      if (ok && !equalposcomp(r,u)) r.push_back(u);
    }
  }
  return r;
}
// csolve, a polynomial by each of its rational factors (together: giac's decimals were off in the 5th digit, and it took longer,
// 8x^7+12x^6-136x^5-...)
int prob_call(const char * h, const float * a, int n, float & r); // prob_math.h (focus_stats.cc)
// normalcdf(-1,1), binompdf(10,0.5,3), ...: their values, in decimals; mode([1,1,2]): 1; anywhere in g. msg: numbers one cannot take
static __attribute__((noinline)) giac::gen prob_calls(const giac::gen & g,const char * & msg){
  using namespace giac;
  if (g.type==_VECT){
    vecteur v(*g._VECTptr);
    for (iterateur it=v.begin();it!=v.end();++it) *it=prob_calls(*it,msg);
    return gen(v,g.subtype);
  }
  if (g.type!=_SYMB) return g;
  const gen f=prob_calls(g._SYMBptr->feuille,msg);
  if (msg) return g;
  if (g.is_symb_of_sommet(at_of) && f.type==_VECT && f._VECTptr->size()==2 && (*f._VECTptr)[0].type==_IDNT){
    const char * const h=(*f._VECTptr)[0]._IDNTptr->id_name;
    const gen & a=(*f._VECTptr)[1];
    if (evl((*f._VECTptr)[0]).type==_IDNT){ // (not a function of the user's)
      if (!strcmp(h,"mode")){
        const gen l=eval(a,1,contextptr);
        if (l.type!=_VECT || l._VECTptr->empty()){ msg="mode: a list, as mode([1,1,2])"; return g; }
        const vecteur & w=*l._VECTptr;
        vecteur r;
        unsigned best=1,distinct=0;
        for (unsigned i=0;i<w.size();++i){
          unsigned n=0,j=0;
          while (j<i && !(w[j]==w[i])) ++j;
          if (j<i) continue; // (counted already)
          for (;j<w.size();++j) n+=w[j]==w[i];
          ++distinct;
          if (n>best){ best=n; r.clear(); }
          if (n==best) r.push_back(w[i]);
        }
        if (distinct>1 && r.size()==distinct){ msg="No mode: each is there equally often"; return g; }
        return r.size()==1?r[0]:_sort(r,contextptr);
      }
      float q[5],r;
      if (prob_call(h,q,0,r)){
        const vecteur v=a.type==_VECT?*a._VECTptr:vecteur(1,a);
        int n=v.size();
        bool ok=n<5;
        for (int i=0;i<n && ok;++i){
          const gen e=eval(v[i],1,contextptr),d=evalf_double(e,1,contextptr);
          if (is_inf(e)) q[i]=e==plus_inf?1e30f:-1e30f;
          else if (d.type!=_DOUBLE_) return g; // (a letter: as typed)
          else { q[i]=d._DOUBLE_val; if (q[i]>1e30f) q[i]=1e30f; else if (q[i]<-1e30f) q[i]=-1e30f; } // (1E99, past the floats)
        }
        if (!ok || prob_call(h,q,n,r)<0){ msg="These numbers do not fit it"; return g; }
        return gen(double(r));
      }
    }
  }
  return symbolic(g._SYMBptr->sommet,f);
}
static __attribute__((noinline)) giac::gen csolve_all(const giac::gen & eq,const giac::gen & x){
  using namespace giac;
  const gen e=evl(isv(eq,at_equal,2)?eq._SYMBptr->feuille[0]-eq._SYMBptr->feuille[1]:eq);
  if (lvar(e)==vecteur(1,x) && !has_num_coeff(e)){
    const gen d=ap2(_degree,e,x),f=d.type==_INT_ && d.val>4?_factors(e,contextptr):gen(0); // (4 and less: exact as a whole, or one factor)
    vecteur r;
    int n=0;
    if (f.type==_VECT)
      for (unsigned i=0;i<f._VECTptr->size();i+=2) n+=!free_of(f[i],x);
    for (unsigned i=0;n>1 && i<f._VECTptr->size();i+=2){
      if (free_of(f[i],x)) continue;
      const gen s=ap2(_cSolve,f[i],x);
      if (s.type!=_VECT) n=0;
      else r=mergevecteur(r,*s._VECTptr);
    }
    if (n>1) return gen(r,_LIST__VECT);
  }
  return ap2(_cSolve,eq,x);
}
static bool not_square(const giac::gen & g); // (below)
static bool sizes_clash(const giac::gen & g);
// iquorem(a,b), "Divide" in the menus: whole numbers go to giac (proper writes 17=5*3+2), anything else with letters is a fraction
static __attribute__((noinline)) giac::gen divide_call(const giac::gen & g,const char * & msg){
  using namespace giac;
  const vecteur & v=*g._SYMBptr->feuille._VECTptr;
  const gen a=eval(v[0],1,contextptr),b=eval(v[1],1,contextptr);
  const bool whole=is_integer(a) && is_integer(b);
  if (whole && !is_zero(b)) return g;
  if (!whole && lidnt(makevecteur(a,b)).empty()) msg="Type whole numbers or polynomials";
  return symbolic(at_prod,makesequence(v[0],symbolic(at_inv,v[1])));
}
// egcd(a,b), "Bezout": a u+b v=gcd; egcd(a,b,c): a u+b v=c. Polynomials in the letter they have (giac: in x)
static __attribute__((noinline)) giac::gen bezout_call(const giac::gen & g,const char * & msg){
  using namespace giac;
  const gen f=eval(g._SYMBptr->feuille,1,contextptr);
  if (f.type!=_VECT) return g;
  vecteur v(*f._VECTptr);
  const unsigned n=v.size();
  if (n<2 || n>3) return g;
  bool whole=true;
  for (unsigned i=0;i<n;++i) whole=whole && is_integer(v[i]);
  const vecteur l=lidnt(makevecteur(v[0],v[1]));
  const gen x(identificateur("x")),t=l.empty() || equalposcomp(l,x)?x:l[0];
  if (n==3){
    const gen d=gcd(v[0],v[1],contextptr);
    if (is_zero(d) || !is_zero(whole?smod(v[2],d):_rem(makesequence(v[2],d,t),contextptr))){
      static char b[80];
      const std::string s=d.print(contextptr);
      snprintf(b,sizeof(b),s.size()<40?"no solution: the gcd is %s":"no solution",s.c_str());
      msg=b;
      return g;
    }
  }
  if (whole && n==2) v.push_back(gcd(v[0],v[1],contextptr)); // (egcd(-2,-3) in giac: -1)
  if (whole && is_zero(v[2]) && n==2) return g; // egcd(0,0)
  if (!whole) v.push_back(t);
  return symbolic(!whole && n==2?at_egcd:whole?at_iabcuv:at_abcuv,gen(v,_SEQ__VECT));
}
// solve(z+2*conj(z)=3+i,z): z=u+vi, the real and the imaginary part apart (giac took conj(z) for z); g if it is another kind
static giac::gen conj_node(const giac::gen & g,const giac::gen & f,const giac::gen & z){ // z: the letter, u, v
  using namespace giac;
  const vecteur & v=*z._VECTptr;
  if (!(f==v[0])) return symbolic(g._SYMBptr->sommet,f);
  return g.is_symb_of_sommet(at_conj)?v[1]-cst_i*v[2]:g.is_symb_of_sommet(at_re)?v[1]:g.is_symb_of_sommet(at_im)?v[2]:g.is_symb_of_sommet(at_abs)?sym1(at_sqrt,v[1]*v[1]+v[2]*v[2]):g;
}
static __attribute__((noinline)) giac::gen conj_solve(const giac::gen & g){
  using namespace giac;
  const gen e=g._SYMBptr->feuille[0],z=g._SYMBptr->feuille[1];
  if (z.type!=_IDNT || !isv(e,at_equal,2) || !(contains(e,at_conj) || contains(e,at_re) || contains(e,at_im))) return g;
  const gen u(identificateur(" u")),v(identificateur(" v"));
  const gen d=evl(sbs(map_nodes(symb_plus(e._SYMBptr->feuille[0],symb_neg(e._SYMBptr->feuille[1])),conj_node,makevecteur(z,u,v)),z,u+cst_i*v));
  gen r,i;
  reim(d,r,i,contextptr);
  r=ratn(r); i=ratn(i);
  vecteur q;
  if (!is_zero(r)) q.push_back(symb_equal(r,0));
  if (!is_zero(i)) q.push_back(symb_equal(i,0));
  if (q.size()==1){ // z*conj(z)=4: the circle |z|=2 (re(z)=2, a line: "?")
    const gen & p=is_zero(r)?i:r,a=ratn(dv(dv(p,u),u)/2);
    if (free_of(a,u) && free_of(a,v) && !is_zero(a) && lidnt(evf(p)).size()==2){
      const gen b=ratn(evl(sbs(sbs(dv(p,u),u,0),v,0))/(2*a)),c=ratn(evl(sbs(sbs(dv(p,v),u,0),v,0))/(2*a));
      const gen k=ratn(evl(sbs(sbs(p,u,0),v,0))/a),R=ratn(b*b+c*c-k);
      if (is_zero(ratn(p-a*(u*u+v*v+2*b*u+2*c*v+k)))){
        if (is_zero(R)) return gen(vecteur(1,evl(-b-cst_i*c)),_LIST__VECT);
        if (is_strictly_positive(-R,contextptr)) return gen(vecteur(0),_LIST__VECT);
        return string2gen("every "+z.print(contextptr)+" with "+"|"+evl(z+b+cst_i*c).print(contextptr)+"|="+evl(sym1(at_sqrt,R)).print(contextptr),false);
      }
    }
  }
  if (q.size()<2) return string2gen("?",false);
  const gen s=_solve(makesequence(q,makevecteur(u,v)),contextptr);
  if (s.type!=_VECT) return string2gen("?",false);
  vecteur w;
  for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it){
    if (it->type!=_VECT || it->_VECTptr->size()!=2 || !free_of(*it,u) || !free_of(*it,v)) return string2gen("?",false);
    if (!has_i((*it)[0]) && !has_i((*it)[1])) w.push_back((*it)[0]+cst_i*(*it)[1]);
  }
  return gen(w,_LIST__VECT);
}
// a system linear in 1/x and 1/y (1/x+1/y=1/2, 1/x-1/y=1/6): solved for those (giac: none); g: another kind
static __attribute__((noinline)) giac::gen bars_system(const giac::gen & g){
  using namespace giac;
  if (g._SYMBptr->feuille[0].type!=_VECT || g._SYMBptr->feuille[1].type!=_VECT) return g;
  const vecteur & e=*g._SYMBptr->feuille[0]._VECTptr,& x=*g._SYMBptr->feuille[1]._VECTptr;
  vecteur d,in,u;
  for (const_iterateur it=x.begin();it!=x.end();++it){ if (it->type!=_IDNT) return g; u.push_back(identificateur(" u"+it->print(contextptr))); in.push_back(symb_inv(u.back())); }
  bool bar=false;
  for (const_iterateur it=e.begin();it!=e.end();++it){
    if (!isv(*it,at_equal,2)) return g;
    const gen f=evl(it->_SYMBptr->feuille[0]-it->_SYMBptr->feuille[1]);
    if (lvar(f).size()!=lidnt(f).size()) return g; // (sin(x), a root)
    bar=bar || !lidnt(_denom(f,contextptr)).empty();
    d.push_back(f);
  }
  if (!bar) return g;
  for (iterateur it=d.begin();it!=d.end();++it){
    *it=ratn(evl(subst(*it,x,in,false,contextptr)));
    for (const_iterateur jt=u.begin();jt!=u.end();++jt){ const vecteur l=lidnt(ratn(dv(*it,*jt))); for (const_iterateur kt=u.begin();kt!=u.end();++kt) if (equalposcomp(l,*kt)) return g; }
    *it=symb_equal(*it,0);
  }
  const gen r=_linsolve(makesequence(d,u),contextptr);
  if (r.type!=_VECT || r._VECTptr->size()!=u.size()) return g;
  vecteur w;
  for (const_iterateur it=r._VECTptr->begin();it!=r._VECTptr->end();++it){
    if (is_zero(*it)) return gen(vecteur(),_LIST__VECT);
    for (const_iterateur kt=u.begin();kt!=u.end();++kt) if (!free_of(*it,*kt)) return g;
    w.push_back(ratn(symb_inv(*it)));
  }
  return gen(vecteur(1,w),_LIST__VECT);
}
// n! past the line's length: its first digits (1000!: 25 s on the calculator, then "Too long to show")
static __attribute__((noinline)) giac::gen large_factorial(const giac::gen & g){
  using namespace giac;
  if (!g.is_symb_of_sommet(at_factorial) || g._SYMBptr->feuille.type!=_INT_) return g;
  const int n=g._SYMBptr->feuille.val;
  if (n<450 || n>20000) return g;
  double m=1;
  int e=0;
  for (int k=2;k<=n;++k) for (m*=k;m>=10;m/=10) ++e;
  const int r=int(m*1000+0.5);
  steps_why="its first digits, it is too long to show";
  return sym1(at_quote,symb_prod(gen(r/1000.0),symbolic(at_pow,makesequence(10,e))));
}
// x+sec(x): each term by itself, those of the tables as there (giac: ln|sin(x)+1/sin(x)+2|); w: their antiderivatives, rest: the others
static void sum_terms(const giac::gen & f,const giac::gen & x,bool neg,giac::vecteur & w,giac::gen & rest){
  using namespace giac;
  if (f.is_symb_of_sommet(at_neg)){ sum_terms(f._SYMBptr->feuille,x,!neg,w,rest); return; }
  if (isv(f,at_plus,0) || isv(f,at_binary_minus,2)){
    const vecteur & v=*f._SYMBptr->feuille._VECTptr;
    for (unsigned i=0;i<v.size();++i) sum_terms(v[i],x,neg!=(i && f.is_symb_of_sommet(at_binary_minus)),w,rest);
    return;
  }
  const gen r=contains(f,at_sec) || contains(f,at_csc)?table_integral(sym2(at_integrate,f,x)):gen(0);
  if (is_zero(r)) rest=neg?rest-f:rest+f; else w.push_back(neg?symb_neg(r):r);
}
static __attribute__((noinline)) giac::gen sum_table(const giac::gen & g){
  using namespace giac;
  if (!isv(g,at_integrate,2)) return 0;
  const gen & x=g._SYMBptr->feuille[1];
  gen rest=0;
  vecteur w;
  sum_terms(g._SYMBptr->feuille[0],x,false,w,rest);
  if (w.empty() || (w.size()==1 && is_zero(rest))) return 0;
  const gen r=evl(sym2(at_integrate,rest,x));
  if (contains(r,at_integrate)) return 0;
  if (!is_zero(r)) w.insert(w.begin(),r);
  return symbolic(at_plus,gen(w,_SEQ__VECT));
}
// f at p+x, its logarithms' arguments multiplied out, so that they are 0 at x=0 exactly (analyze.cc too)
giac::gen root_shift(const giac::gen & f,const giac::gen & x,const giac::gen & p,const giac::context * contextptr){
  using namespace giac;
  gen g=evl(sbs(f,x,p+x));
  const vecteur l=lop(g,at_ln);
  for (const_iterateur it=l.begin();it!=l.end();++it) g=sbs(g,*it,sym1(at_ln,normal(it->_SYMBptr->feuille,contextptr)));
  return g;
}
void answer_before(giac::gen & g,answer_ctx & a,const char * buf,bool focus){
  using namespace giac;
  steps_why=0;
  a.near=false;
  normal_in=0; // (a calculation stopped by ON)
  giac::int_failed.clear();
  steps_forget();
  if (focus) g=hold_vars(g);
#ifdef WITH_DESOLVE
  if (g.type==_SYMB && !strcmp(g._SYMBptr->sommet.ptr()->s,"desolve") && has_num_coeff(g._SYMBptr->feuille)) g=symbolic(g._SYMBptr->sommet,exact(g._SYMBptr->feuille,contextptr)); // (0.1y: y/10; giac found nothing)
#endif
  a.taylor=(g.is_symb_of_sommet(at_series) || g.is_symb_of_sommet(at_taylor)) && g._SYMBptr->feuille.type==_VECT && g._SYMBptr->feuille._VECTptr->size()>=3
    && !is_inf(eval(g._SYMBptr->feuille._VECTptr->back(),1,contextptr));
  if (a.taylor && isv(g,at_taylor,4) && is_zero((*g._SYMBptr->feuille._VECTptr)[2])){ // (taylor(f,x,0,4): around 0 to order 4, as series; order 0 is nobody's question)
    vecteur v=*g._SYMBptr->feuille._VECTptr;
    swapgen(v[2],v[3]);
    g=seq(v,at_taylor);
  }
  if (a.taylor) a.tin=g;
  trace_time("before answer_before");
  const gen app=hold_vars(steps_app(g,&a.appmsg,contextptr)); // area(...) and the other applications: their integral
  trace_time("steps_app");
  if (!is_zero(app)) g=app;
  if (is_zero(app)){
    const gen h=steps_pw_value(g,contextptr);
    if (g.is_symb_of_sommet(at_limit) && h.type==_VECT){ // (its two sides)
      static char b[128];
      const std::string l=h[0].print(contextptr),r=h[1].print(contextptr);
      if (l.size()+r.size()<70){ dne_text(b,l.c_str(),l.size(),r.c_str(),r.size()); a.appmsg=b; }
    }
    else if (!is_undef(h)) g=sym1(at_quote,h);
  }
  if (focus && !a.appmsg) g=prob_calls(g,a.appmsg);
  if (!a.appmsg && isv(g,at_iquorem,2)) g=divide_call(g,a.appmsg);
  if (!a.appmsg && isv(g,at_egcd,0)) g=bezout_call(g,a.appmsg);
  if (!a.appmsg && g.is_symb_of_sommet(at_canonical_form)){ const gen r=completed_square(evl(g._SYMBptr->feuille)); if (!is_undef(r)) g=sym1(at_quote,r); } // (an equation or a root too, as F4 and the steps do)
  if (!a.appmsg && not_square(g)) a.appmsg="The matrix must be square";
  if (!a.appmsg && sizes_clash(g)) a.appmsg="The sizes do not match";
  if (const char * m=gone_command(buf)) a.appmsg=m;
  if (cases_gap) a.appmsg="Fill in every piece and its condition";
  if (!a.appmsg && (is_undef(g) || g.type==_STRNG) && first_error_line(contextptr)) a.appmsg="syntax error"; // (sin(1+, 2+*3; a text: apply('+',[1,2]))
  if (a.appmsg) g=0; // (a call it cannot read: its message instead of an answer)
#if defined FLOWCE_VECTORS || defined HOSTGIAC
  if (!a.appmsg){ // (M3: proj_v u, scal_v u, the angle, u = P+N: the steps' own values)
    if (steps_m3_answer(g,&a.appmsg,contextptr) && a.appmsg) g=0;
  }
#endif
  if (focus){ const gen ti=term_integral(g); if (!is_zero(ti)) g=ti; } // (integrate((-1)^k*t^(4k+2)/(2k+1)!,t,0,2x))
#if defined FLOWCE_SERIES || defined HOSTGIAC
  if (focus && ti_seq_names[0]){
    if (steps_seqdef(g,contextptr)){ // a(1)=3, a(n+1)=a(n)+2n: kept, shown back
      a.tabled=true;
      const gen r=g._SYMBptr->feuille._VECTptr->back(),k=eval(g._SYMBptr->feuille._VECTptr->front()._SYMBptr->feuille._VECTptr->back(),1,contextptr);
      if (k.type==_INT_) g=symbolic(at_equal,makesequence(g._SYMBptr->feuille._VECTptr->front(),eval(r,1,contextptr)));
      return;
    }
    g=steps_seqval(g,contextptr); // (a(3): 9, sum(a(k),k,1,3): a(1)+a(2)+a(3))
  }
#endif
  trace_time("term_integral");
  if (focus) g=steps_fixvar(g,contextptr); // (a sequence's limit typed in the x template: its n)
  if (focus && (g.is_symb_of_sommet(at_solve) || g.is_symb_of_sommet(at_csolve) || g.is_symb_of_sommet(at_fsolve)) && g._SYMBptr->feuille.type!=_VECT){
    const vecteur ids=lidnt(g._SYMBptr->feuille); // solve(k*t=2): giac's x is not in it
    int n=0;
    for (const_iterateur it=ids.begin();it!=ids.end();++it){ if (has_name(*it,"x")){ n=0; break; } n+=free_name(*it); }
    if (n>1){ a.appmsg="Write the letter to solve for: solve(k*t=2,t)"; g=0; }
  }
  trace_time("steps_fixvar");
  // the course's Taylor series in summation notation (series(f,x,a,inf)) and f^(n)(a) from the
  // series' coefficient (-3*95!/30!), by the steps' known series; shown as the steps write them
  // (giac summed the series back to f, worked the 140-digit integer out or differentiated 2025 times)
#ifdef FLOWCE_SERIES // (the series and sequences pack)
  if (focus && (g.is_symb_of_sommet(at_series) || g.is_symb_of_sommet(at_taylor) || g.is_symb_of_sommet(at_subst) || g.is_symb_of_sommet(at_sum) || g.is_symb_of_sommet(at_of) || g.is_symb_of_sommet(at_limit))){
    steps_divmsg=0;
    const gen r=needs_radians(g)?undef:steps_series_answer(g.is_symb_of_sommet(at_sum)?exact(g,contextptr):g,contextptr); // (0.9^n n^2 "diverged")
    trace_time("steps_series_answer");
    if (steps_divmsg){ a.appmsg=steps_divmsg; g=0; } // (a divergent series: the steps' test says so, giac's sum not run)
    else if (!is_undef(r)) // (0 is an answer; a polynomial p_n as itself: Ans in Value at x = ...)
      g=r.type<_IDNT || r.type==_FRAC || a.taylor || steps_why?r:gen(identificateur(r.print(contextptr)));
  }
  // a power series (a name besides the index): its closed form by the known patterns (c r^n, c/n,
  // c n, c/n!), else its interval by the steps' ratio test; never giac's sum (minutes on the
  // calculator for the course's sum((k^2+1)/8^k*(x-1)^(3k),k,0,inf), to no value)
  if (focus && g.is_symb_of_sommet(at_sum) && g._SYMBptr->feuille.type==_VECT && g._SYMBptr->feuille._VECTptr->size()==4){
    const vecteur & v=*g._SYMBptr->feuille._VECTptr;
    const gen f=eval(v[0],1,contextptr),a0=eval(v[2],1,contextptr);
    bool px=false; // (a name besides the index that is no number: x, not pi)
    { const vecteur ids=lidnt(f); for (const_iterateur it=ids.begin();it!=ids.end();++it) if (!(*it==v[1]) && evalf(*it,1,contextptr).type!=_DOUBLE_) px=true; }
    if (v[1].type==_IDNT && is_inf(eval(v[3],1,contextptr)) && a0.type==_INT_ && px){
      gen r=series_interval(g); // (the course asks its interval: the function it adds up to is the steps' last line)
      if (is_zero(r))
        r=steps_power_closed(f,v[1],a0.val);
      if (!is_zero(r))
        g=r.type==_IDNT || r.type<_IDNT?r:sym1(at_quote,r);
    }
  }
#endif
  if (strstr(buf,"perm(") || strstr(buf,"nPr("))
    g=map_nodes(g,perms,0);
  if (focus && strstr(buf,"logb("))
    g=map_nodes(g,exact_logb,0);
  a.typed_sum=strstr(buf,"sum(");
  a.typed_sec=strstr(buf,"sec(") || strstr(buf,"csc(") || strstr(buf,"cot(");
  a.typed_limit=strstr(buf,"limit(");
  trace_time("hooks");
  g=limit_simp(g);
  if (isv(g,at_limit,0) && g._SYMBptr->feuille._VECTptr->size()>2 && contains(g,at_ln)){ // ln(x^2-2) at -sqrt(2): from there, x=-sqrt(2)+x (giac's was ln(2-2))
    vecteur v=*g._SYMBptr->feuille._VECTptr;
    const gen p=evl(v[2]);
    if (v[1].type==_IDNT && p.type==_SYMB && contains(p,at_pow)){
      v[0]=root_shift(v[0],v[1],p,contextptr); v[2]=0;
      g=seq(v,at_limit);
    }
  }
  trace_time("limit_simp");
  if (isv(g,at_sum,4)
      && g._SYMBptr->feuille._VECTptr->at(1).type==_IDNT){ // (-1)^n (-2)^n/(n 2^n): 1/n (numpows)
    vecteur v=*g._SYMBptr->feuille._VECTptr;
    const gen f=evl(v[0]),h=numpows(f,v[1]);
    if (!(h==f)){
      v[0]=h;
      g=seq(v,at_sum);
    }
  }
  a.real_in=focus && !has_i(g); // (-8)^(1/3) is -2
  if (a.real_in)
    g=real_roots(g,g.is_symb_of_sommet(at_plot) || g.is_symb_of_sommet(at_plotfunc)?1:0);
  // x=a stores a in x (equaltosto), but x=(-x/2)^2 has x on both sides: an equation to solve
  const bool selfref=isv(g,at_equal,2) && g._SYMBptr->feuille._VECTptr->front().type==_IDNT && !free_of(g._SYMBptr->feuille._VECTptr->back(),g._SYMBptr->feuille._VECTptr->front());
  if (!selfref)
    g=equaltosto(g,contextptr);
  const gen joined=isv(g,at_solve,2)?g._SYMBptr->feuille[0]:g;
  if (focus && (joined.is_symb_of_sommet(at_ou) || (joined.is_symb_of_sommet(at_and) && (contains(joined,at_sin) || contains(joined,at_cos) || contains(joined,at_tan))))){ // x<-2 or x>5
    const bool so=g.is_symb_of_sommet(at_solve);
    const gen c=so?g._SYMBptr->feuille[0]:g;
    vecteur ids;
    { const vecteur l=lidnt(c); for (const_iterateur it=l.begin();it!=l.end();++it) if (free_name(*it)) ids.push_back(*it); } // (not evaluated: t<1 or t=3 is "true")
    const gen x=so?g._SYMBptr->feuille[1]:ids.size()==1?ids[0]:gen(0);
    const gen no=(so || ids.size()) && contains(c,at_equal)?string2gen("?",false):g; // (giac: x=2 is "true")
    const gen r=x.type==_IDNT?joined_of(no,c,x):no;
    if (r.type==_VECT || r.type==_STRNG){
      g=r;
      a.var=r.type==_STRNG?gen(identificateur("x")):x; a.sol_eq=r.type==_STRNG?gen(0):c; a.vars=a.ivar=0;
      a.definite=false; a.tabled=true; a.simp=a.autosimp=false;
      a.gin=g;
      return;
    }
  }
  const gen unknown=equation_unknown(g);
  a.definite=false;
  const bool sv=isv(g,at_solve,2);
  if (focus && is_zero(unknown) && inequality(sv?g._SYMBptr->feuille[0]:g)){ // letters besides the unknown (a*x>1)
    const gen q=sv?g._SYMBptr->feuille[0]:g,x=sv?g._SYMBptr->feuille[1]:gen(identificateur("x")),e=evl(q);
    const bool lost=!inequality(e) && edge_lost(q,e);
    const vecteur ids=lidnt(lost?evl(q._SYMBptr->feuille):e);
    int n=0;
    for (const_iterateur it=ids.begin();it!=ids.end();++it) n+=!(*it==x) && free_name(*it);
    if (n && (lost || inequality(e)) && x.type==_IDNT){
      gen as;
      const bool alone=!sv && q._SYMBptr->feuille[0].type==_IDNT; // (y<2x+1, x<a*b)
      const gen r=letter_inequality(q,x,as,a.cases);
      if (!is_zero(r) || (lost?sides_meet(q,x):!sv || !free_of(as,x))){
        g=!is_zero(r) && !alone?r:sv?string2gen("?",false):as; // (solve: could not be solved; giac's said "no solution")
        a.var=x; a.sol_eq=a.vars=a.ivar=0;
        a.tabled=true; a.simp=a.autosimp=false;
        a.gin=g;
        return;
      }
    }
  }
  if (focus && unknown.type==_IDNT) // (an equation alone is solved: not in KhiCAS's reading)
    g=sym2(at_solve,g,unknown);
  a.var=unknown; // solve(eq,x) typed explicitly: its solutions are shown as x=... too
  a.sol_eq=0;
  a.vars=0;      // solve(eqs,[x,y]): x=2, y=1
  if (isv(g,at_solve,2) && g._SYMBptr->feuille._VECTptr->back().type==_VECT)
    a.vars=g._SYMBptr->feuille._VECTptr->back();
  if (a.var.type!=_IDNT && (g.is_symb_of_sommet(at_solve) || g.is_symb_of_sommet(at_csolve) || g.is_symb_of_sommet(at_fsolve))){
    if (g._SYMBptr->feuille.type==_VECT && g._SYMBptr->feuille._VECTptr->size()==2 && g._SYMBptr->feuille._VECTptr->back().type==_IDNT)
      a.var=g._SYMBptr->feuille._VECTptr->back();
    else if (g.is_symb_of_sommet(at_fsolve) && g._SYMBptr->feuille.type==_VECT && g._SYMBptr->feuille._VECTptr->size()>1){ // fsolve(eq,x=0..3), fsolve(eq,x,1)
      const gen & v=(*g._SYMBptr->feuille._VECTptr)[1],& x=v.is_equal()?v._SYMBptr->feuille[0]:v;
      if (x.type==_IDNT){ a.var=x; a.near=true; }
    }
    else if (g._SYMBptr->feuille.type!=_VECT) // solve(expr): giac solves for x
      a.var=gen("x",contextptr);
  }
  if (focus && holds(a.var)){ // an equation typed alone, solve(eq): hold_vars has done solve(eq,x)
    if (g._SYMBptr->feuille.type!=_VECT) g=sym2(&g._SYMBptr->sommet,g._SYMBptr->feuille,a.var);
    g=renamed(g,a.var);
    a.var=held_name(a.var);
  }
  if (a.var.type==_IDNT && isv(g,at_solve,2))
    a.sol_eq=g._SYMBptr->feuille._VECTptr->front();
  if (a.real_in && a.var.type==_IDNT && isv(g,at_solve,2))
    g=real_roots(g,a.var);
  if (focus && isv(a.sol_eq,at_equal,2) && isv(g,at_solve,2)){ // |x-a|=b: x-a=b or x-a=-b (giac: none)
    const gen & l=a.sol_eq._SYMBptr->feuille[0],& r=a.sol_eq._SYMBptr->feuille[1];
    if (l.is_symb_of_sommet(at_abs) && !free_of(l,a.var) && free_of(r,a.var) && free_name(evl(r))){
      const gen u=evl(l._SYMBptr->feuille),p=ap2(_solve,symb_equal(u,r),a.var),m=ap2(_solve,symb_equal(u,-r),a.var);
      if (p.type==_VECT && m.type==_VECT) g=mergevecteur(*m._VECTptr,*p._VECTptr);
    }
  }
  g=power_equation(trig_interval(g)); // (DeltaCE) sin(x) = 1/2: pi/6, 5pi/6
  if (isv(g,at_solve,2) && contains(g,at_piecewise)) g=cases_solve(g);
  if (focus && isv(g,at_solve,2)) g=conj_solve(g);
  if (focus && isv(g,at_solve,2)) g=bars_system(g);
  if (focus) g=large_factorial(g);
  if (focus && isv(g,at_solve,2) && !has_num_coeff(g._SYMBptr->feuille[0])) g=checked_solve(g);
  if (focus && isv(g,at_csolve,2) && a.var.type==_IDNT && g._SYMBptr->feuille[0].type==_SYMB) g=csolve_all(g._SYMBptr->feuille[0],a.var);
  // decimals: giac's solve fails (solve(x^2=0.5,x): "Bad Argument Value"): solved exactly, the
  // solutions in decimals
  if (isv(g,at_solve,2) && has_num_coeff(g._SYMBptr->feuille._VECTptr->front()))
    g=sym1(at_evalf,checked_solve(sym2(at_solve,exact(g._SYMBptr->feuille._VECTptr->front(),contextptr),g._SYMBptr->feuille._VECTptr->back())));
  // a definite integral (integrate(f,x,a,b)): undef means it diverges
  a.definite=(g.is_symb_of_sommet(at_integrate) || g.is_symb_of_sommet(at_int)) && g._SYMBptr->feuille.type==_VECT && g._SYMBptr->feuille._VECTptr->size()==4;
  a.ivar=0;
  if ((g.is_symb_of_sommet(at_integrate) || g.is_symb_of_sommet(at_int)) && g._SYMBptr->feuille.type==_VECT && g._SYMBptr->feuille._VECTptr->size()==2 && g._SYMBptr->feuille._VECTptr->back().type==_IDNT)
    a.ivar=g._SYMBptr->feuille._VECTptr->back();
  a.gin=g;
#ifdef WITH_DESOLVE
  if (g.type==_SYMB && !strcmp(g._SYMBptr->sommet.ptr()->s,"desolve")){ // (the kinds giac has not, or slower)
    const gen d=steps_de_first(g,contextptr);
    if (d.type==_VECT){ g=d; a.tabled=true; return; }
  }
  if (g.is_symb_of_sommet(at_laplace) || g.is_symb_of_sommet(at_ilaplace)){
    const gen d=steps_lp_value(g,contextptr);
    if (!is_undef(d)){ g=d; a.tabled=true; return; }
    if (contains(g,at_piecewise) || contains(g,at_abs) || contains(g,at_Heaviside)){ a.appmsg="no formula found"; g=0; a.tabled=true; return; } // (giac: 0, or the first piece alone)
  }
#endif
  if (!is_zero(app)){ // pi*integrate(...): undef or infinity, it diverges (not an area in pieces)
    const gen in=app.is_symb_of_sommet(at_prod)?app._SYMBptr->feuille[1]:app;
    if (isv(in,at_integrate,4)){
      a.definite=true;
      a.gin=in;
    }
  }
  trace_time("to ftc");
  if (a.ivar.type==_IDNT && (contains(g,at_sin) || contains(g,at_cos))){
    const gen f=evl(g._SYMBptr->feuille[0]);
    if (elliptic_trig(f,a.ivar)){ // left as it is, at once
      g=sym2(at_integrate,f,a.ivar);
      a.tabled=true; a.simp=a.autosimp=false;
      return;
    }
  }
  if (a.real_in) g=limit_sides(g);
  g=ftc(g);
  g=numeric_hard_integrals(g);
  trace_time("ftc");
  gen tab=table_integral(g); // sec, csc, sin(x)^3*cos(x)^2: the textbook form, at once
  trace_time("table_integral");
  if (is_zero(tab))
    tab=power_sum(g); // sum(1/sqrt(n),n,1,inf)
  if (is_zero(tab) && (contains(g,at_sec) || contains(g,at_csc)))
    tab=sum_table(g);
  if (is_zero(tab) && isv(g,at_integrate,0) && g._SYMBptr->feuille._VECTptr->size()>=2 && root_kinds(g._SYMBptr->feuille[0])){
    vecteur w=*g._SYMBptr->feuille._VECTptr;
    const gen f=evl(w[0]),h=square_roots(f,w[1]);
    if (!(h==f)){ w[0]=h; g=symbolic(at_integrate,gen(w,_SEQ__VECT)); }
    else if (w.size()==2 || (w.size()==4 && lidnt(evf(evl(w[2]))).empty() && lidnt(evf(evl(w[3]))).empty() && !is_inf(evl(w[2])) && !is_inf(evl(w[3])))) tab=letter_arcsine(g);
  }
  if (is_zero(tab) && a.ivar.type==_IDNT)
    tab=weierstrass(g._SYMBptr->feuille._VECTptr->front(),a.ivar); // 1/(3-5sin(x)) by tan(x/2)
  gen parts=is_zero(tab)?parts_table(g):zero; // x*sec(x)^2 by parts
  if (is_zero(tab) && is_zero(parts) && a.definite && pole_first(g)){
    a.appmsg="diverges (the integrand is unbounded on the interval)";
    a.tabled=true; a.simp=a.autosimp=false;
    return;
  }
  if (is_zero(tab) && is_zero(parts) && a.definite){
    tab=letters_integral(g,a.appmsg);
    if (a.appmsg){ a.tabled=true; a.simp=a.autosimp=false; return; }
  }
  if (is_zero(tab) && is_zero(parts) && a.definite)
    parts=dirichlet(g);
  if (is_zero(tab) && is_zero(parts) && a.definite)
    parts=table_definite(g); // sec(x)^3 from 0 to pi/4 (normalized as giac's: sqrt(2), not 2/sqrt(2))
  if (!angle_radian(contextptr) && (g.is_symb_of_sommet(at_limit) || g.is_symb_of_sommet(at_series) || g.is_symb_of_sommet(at_taylor))
      && (contains(g,at_sin) || contains(g,at_cos) || contains(g,at_tan) || contains(g,at_asin) || contains(g,at_acos) || contains(g,at_atan))){
    // giac's limits and series are in radians only
    const gen in=map_nodes(g,degree_node,0);
    angle_radian(true,contextptr);
    gen r=evl(in);
    angle_radian(false,contextptr);
    if (r.type!=_STRNG){
      tab=map_nodes(r,degree_node,1);
      a.tabled=true;
      a.simp=a.autosimp=false;
      g=tab;
      return;
    }
  }
  a.tabled=!is_zero(tab);
  trace_time("tables");
  const gen ga=add_autosimplify(g,contextptr);
  trace_time("add_autosimplify");
  // unchanged for programs and explicit forms (factor, expand, diff...); derivatives are
  // simplified anyway: diff(sqrt(y/4),y) is 1/(4*sqrt(y)), not (sqrt(y/4))^-1/8. Simplify
  // answers off: ga is g, nothing is simplified
  a.simp=answer_simplify();
  a.autosimp=(!(ga==g) || (a.simp && g.is_symb_of_sommet(at_diff)))
    && !g.is_symb_of_sommet(at_convert); // (its form is the answer)
  g=a.tabled?tab:is_zero(parts)?ga:parts; // (parts: evaluated and normalized as giac's answers)
}

// in has a pole inside its bounds that its value does not show: tan(x)*sec(x)^3 from 0 to 2pi, 1/(x*ln(x)^2) from 0 to infinity.
// Only with something else than a polynomial below the bar, or tan (giac's own are right for the others)
static __attribute__((noinline)) bool hidden_pole(const giac::gen & in){
  using namespace giac;
  const vecteur & w=*in._SYMBptr->feuille._VECTptr;
  if (w[1].type!=_IDNT) return false;
  const gen & x=w[1];
  bool look=contains(w[0],at_tan) || contains(w[0],at_sec) || contains(w[0],at_csc) || contains(w[0],at_cot);
  vecteur v,ev;
  pow_factors(w[0],1,v,ev);
  for (unsigned i=0;i<v.size() && !look;++i) look=isneg(ev[i]) && !free_of(v[i],x) && !v[i].is_symb_of_sommet(at_exp) && (contains(v[i],at_ln) || contains(v[i],at_exp) || contains(v[i],at_sin) || contains(v[i],at_cos));
  if (!look) return false;
  gen a=evl(w[2]),b=evl(w[3]);
  double lo,hi;
  const bool il=is_inf(a),ih=is_inf(b);
  if ((!il && !real_of(a,lo)) || (!ih && !real_of(b,hi))) return false;
  if (is_greater(a,b,contextptr)){ swapgen(a,b); const double t=lo; lo=hi; hi=t; }
  const gen f=evl(w[0]);
  std::vector<double> weak;
  if (exact_pole(f,x,a,b,weak)) return true;
  return !il && !ih && pole_inside(f,x,lo,hi,weak);
}
// A definite integral without a value. undef: through an asymptote (int(2x/(x^2-4),x,0,4)) or to
// infinity (int(x/(x^2+1),x,-inf,inf)). +-infinity over finite bounds: the integrand is unbounded;
// over an infinite one, unbounded too if its denominator vanishes inside (3/(2x-8) from 0 to
// infinity said +infinity: from 0 to 4 it is -infinity), else it diverges to that infinity.
const char * answer_diverges(const giac::gen & g,const answer_ctx & a){
  using namespace giac;
  if (!a.definite || !(is_undef(g) || g==plus_inf || g==minus_inf))
    return 0;
  const vecteur & v=*a.gin._SYMBptr->feuille._VECTptr; // f, x, a, b
  const gen lo=evl(v[2]),hi=evl(v[3]);
  const bool imp=is_inf(lo) || is_inf(hi);
  const char * const unb="diverges (the integrand is unbounded on the interval)";
  if (is_undef(g))
    return imp?"diverges (the improper integral does not converge)":unb;
  if (!imp)
    return unb;
  if (v[1].type==_IDNT){
    const gen s=ap2(_solve,_denom(evl(v[0]),contextptr),v[1]);
    if (s.type==_VECT)
      for (const_iterateur it=s._VECTptr->begin();it!=s._VECTptr->end();++it){
        const gen r=evf(*it);
        if (r.type==_DOUBLE_ && (is_inf(lo) || is_greater(r,lo,contextptr)) && (is_inf(hi) || is_greater(hi,r,contextptr)) && !(r==lo) && !(r==hi))
          return unb;
      }
  }
  return g==plus_inf?"diverges (to +infinity)":"diverges (to -infinity)";
}

giac::gen steps_derivative(const giac::gen & f,const giac::gen & x,const giac::context * contextptr); // steps.cc
// the complex solutions of eq in x when it has no real one: csolve's, kept only as numbers with an i
// (a polynomial's: e^x = -1 has n_1 in its, more than six is not a polynomial the course solves); 0 if none
static __attribute__((noinline)) giac::gen complex_solutions(const giac::gen & eq,const giac::gen & x,const giac::context * contextptr){
  using namespace giac;
  if (is_zero(eq) || x.type!=_IDNT) return 0;
  // (cos(x)=2: 1.31696i is one of infinitely many, and the steps say "no real solution"; csolve gives it)
  static const unary_function_ptr * const fs[]={at_sin,at_cos,at_sec,at_csc,at_tan,at_cot};
  const vecteur k=rlvarx(eq,x);
  for (unsigned j=0;j<k.size();++j)
    for (int i=0;i<6;++i)
      if (k[j].is_symb_of_sommet(fs[i])) return 0;
  gen c;
#ifndef NO_STDEXCEPT
  try {
#endif
    c=csolve_all(eq,x);
#ifndef NO_STDEXCEPT
  } catch (std::runtime_error &) { return 0; }
#endif
  if (c.type!=_VECT || c._VECTptr->empty() || c._VECTptr->size()>6) return 0;
  for (unsigned i=0;i<c._VECTptr->size();++i){
    const gen & v=(*c._VECTptr)[i];
    if (!lidnt(v).empty() || !has_i(v) || is_undef(v) || taille(v,100)>60) return 0;
  }
  return c;
}
// a piece's condition: x<0 (giac: 0>x), -3<x<-1 (((x>-3) and ((-1)>x)))
struct pbound { giac::gen x,v; bool low,eq; };
static __attribute__((noinline)) bool bound_of(const giac::gen & c,pbound & b){
  using namespace giac;
  const bool gs=isv(c,at_superieur_strict,2),ge=isv(c,at_superieur_egal,2),ls=isv(c,at_inferieur_strict,2),le=isv(c,at_inferieur_egal,2);
  if (!gs && !ge && !ls && !le) return false;
  b.x=c._SYMBptr->feuille[0]; b.v=c._SYMBptr->feuille[1]; b.low=gs || ge; b.eq=ge || le;
  if (lidnt(b.x).empty()){ swapgen(b.x,b.v); b.low=!b.low; }
  return true;
}
static __attribute__((noinline)) std::string cond_text(const giac::gen & c){
  using namespace giac;
  pbound a,b;
  if (bound_of(c,a)) return a.x.print(contextptr)+(a.low?">":"<")+(a.eq?"=":"")+a.v.print(contextptr);
  const bool o=isv(c,at_ou,2);
  if ((o || c.is_symb_of_sommet(at_and)) && c._SYMBptr->feuille.type==_VECT){
    const vecteur & v=*c._SYMBptr->feuille._VECTptr;
    if (v.size()==2 && bound_of(v[0],a) && bound_of(v[1],b) && a.low!=b.low && a.x==b.x && (!o || (a.v==b.v && !a.eq && !b.eq))){
      if (o) return a.x.print(contextptr)+"!="+a.v.print(contextptr);
      const pbound & l=a.low?a:b,& h=a.low?b:a;
      if (l.eq && h.eq && l.v==h.v) return l.x.print(contextptr)+"="+l.v.print(contextptr);
      return l.v.print(contextptr)+(l.eq?"<=":"<")+l.x.print(contextptr)+(h.eq?"<=":"<")+h.v.print(contextptr);
    }
    std::string s;
    for (unsigned i=0;i<v.size();++i){ if (i) s+=o?" or ":" and "; s+=cond_text(v[i]); }
    return s;
  }
  return c.print(contextptr);
}
// giac's piecewise(c1,f1,...) in g: the pieces that can hold (settle: a number put in, the one that does; none:
// undefined), or as the line shows it, cases(f1,c1,...)
static __attribute__((noinline)) giac::gen cases_out(const giac::gen & g,bool settle){
  using namespace giac;
  if (g.type==_VECT){ vecteur v(*g._VECTptr); for (iterateur it=v.begin();it!=v.end();++it) *it=cases_out(*it,settle); return gen(v,g.subtype); }
  if (g.type!=_SYMB || !contains(g,at_piecewise)) return g;
  const gen f=cases_out(g._SYMBptr->feuille,settle);
  if (!g.is_symb_of_sommet(at_piecewise) || f.type!=_VECT) return symbolic(g._SYMBptr->sommet,f);
  const vecteur & v=*f._VECTptr;
  vecteur w;
  for (unsigned i=0;i<v.size();i+=2){
    if (i+1==v.size()){ if (settle && w.empty()) return v[i]; w.push_back(v[i]); break; }
    if (!settle){ w.push_back(v[i+1]); w.push_back(string2gen(cond_text(v[i]),false)); continue; }
    if (lidnt(v[i]).empty()){
      const gen t=isv(v[i],at_equal,2)?gen(is_zero(ratnormal(v[i]._SYMBptr->feuille[0]-v[i]._SYMBptr->feuille[1],contextptr))?1:0):eval(v[i],1,contextptr); // (0=0: true)
      if (is_zero(t)) continue;
      if (is_one(t)){ if (w.empty()) return v[i+1]; w.push_back(v[i+1]); break; }
    }
    w.push_back(v[i]); w.push_back(v[i+1]);
  }
  if (settle) return w.empty()?undef:symbolic(at_piecewise,gen(w,_SEQ__VECT));
  return symbolic(at_of,makesequence(identificateur("cases"),gen(w,_SEQ__VECT)));
}
static __attribute__((noinline)) std::string unquoted(const std::string & s){ // (the conditions are texts: without their quotes, nor the spaces after the commas)
  std::string t;
  for (size_t i=0;i<s.size();++i) if (s[i]!='"' && !(s[i]==' ' && i && s[i-1]==',')) t+=s[i];
  return t;
}
std::string cases_text(const giac::gen & g){ // g printed, a piecewise function as the line shows it (the steps')
  return giac::contains(g,giac::at_piecewise)?unquoted(cases_out(g,false).print(contextptr)):g.print(contextptr);
}
static const char * error_text(const giac::gen & g){ // giac's error in g, or in the lists it came in; 0: none
  if (g.type==giac::_VECT) return g._VECTptr->empty()?0:error_text(g._VECTptr->front());
  return g.type==giac::_STRNG && strstr(g._STRNGptr->c_str(),"Error")?g._STRNGptr->c_str():0;
}
// det, inv or a power of a matrix that is not square: giac gave numbers for them
static bool not_square(const giac::gen & g){
  using namespace giac;
  if (g.type==_VECT){
    for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it) if (not_square(*it)) return true;
    return false;
  }
  if (g.type!=_SYMB) return false;
  const gen & f=g._SYMBptr->feuille;
  if ((g.is_symb_of_sommet(at_det) || g.is_symb_of_sommet(at_inv)) && f.type==_VECT && f.subtype!=_SEQ__VECT && !f._VECTptr->empty() && !ckmatrix(f)) return true; // (det([1,2]))
  if (g.is_symb_of_sommet(at_det) || g.is_symb_of_sommet(at_inv) || g.is_symb_of_sommet(at_pow)){
    gen m=g.is_symb_of_sommet(at_pow) && f.type==_VECT && !f._VECTptr->empty()?f[0]:f;
    if (m.type==_IDNT || m.type==_VECT){ m=evl(m); if (ckmatrix(m) && !is_squarematrix(m)) return true; }
  }
  return not_square(f);
}
// x=u is no solution of eq: a logarithm or an even root of a negative number there (ln(x^2-4)=ln(3x) at -1: both sides complex, equal)
// The rows and columns of g, a matrix or a vector (c 0) in products and sums; false: neither, or not known.
// clash: two in it whose sizes do not fit (giac multiplied [1,2]*[1,2,3] and added a 2x2 and a 1x3)
static __attribute__((noinline)) bool mat_size(const giac::gen & g0,int & r,int & c,bool & clash){
  using namespace giac;
  const gen g=g0.type==_IDNT?evl(g0):g0;
  if (g.type==_VECT && g.subtype!=_SEQ__VECT){
    if (g._VECTptr->empty()) return false;
    r=g._VECTptr->size();
    c=ckmatrix(g)?g._VECTptr->front()._VECTptr->size():0;
    return true;
  }
  if (g.type!=_SYMB) return false;
  const gen & f=g._SYMBptr->feuille;
  if (g.is_symb_of_sommet(at_neg)) return mat_size(f,r,c,clash);
  const bool mul=g.is_symb_of_sommet(at_prod);
  if (f.type!=_VECT || (!mul && !g.is_symb_of_sommet(at_plus) && !g.is_symb_of_sommet(at_binary_minus))) return false;
  bool have=false;
  for (const_iterateur it=f._VECTptr->begin();it!=f._VECTptr->end();++it){
    int r1=0,c1=0;
    if (!mat_size(*it,r1,c1,clash)){ if (it->type==_SYMB && mul && !lidnt(*it).empty()) return false; continue; }
    if (!have){ have=true; r=r1; c=c1; continue; }
    if (!mul){ if (r!=r1 || c!=c1) clash=true; continue; }
    if ((c?c:r)!=r1) clash=true;
    if (!c && !c1) have=false; // (a dot product: a number)
    else if (!c) r=c1;
    c=c?c1:0;
  }
  return have;
}
static __attribute__((noinline)) bool sizes_clash(const giac::gen & g){
  int r=0,c=0;
  bool clash=false;
  mat_size(g,r,c,clash);
  return clash;
}
static __attribute__((noinline)) bool outside(const giac::gen & eq,const giac::gen & x,const giac::gen & u){
  using namespace giac;
  static const unary_function_ptr * const fs[]={at_ln,at_log10,at_sqrt,at_pow};
  for (int k=0;k<4;++k){
    const vecteur w=lop(eq,fs[k]);
    for (const_iterateur it=w.begin();it!=w.end();++it){
      gen f=it->_SYMBptr->feuille;
      if (k==3){
        if (f.type!=_VECT || f._VECTptr->size()!=2) continue;
        const gen e=evl(f[1]);
        if (e.type!=_FRAC || e._FRACptr->den.type!=_INT_ || (e._FRACptr->den.val&1)) continue;
        f=f[0];
      }
      double y;
      if (!free_of(f,x) && real_of(evl(sbs(f,x,u)),y) && y<-1e-5) return true;
    }
  }
  return false;
}
// the inequalities w for x without the points where a denominator of eq is 0: x<2 without 1 is x<1, 1<x<2 (giac cancels them)
static __attribute__((noinline)) void without_holes(giac::vecteur & w,const giac::gen & eq,const giac::gen & x){
  using namespace giac;
  vecteur ds=lop(eq,at_division);
  for (iterateur d=ds.begin();d!=ds.end();++d) *d=(*d)._SYMBptr->feuille[1];
  const vecteur in=lop(eq,at_inv);
  for (const_iterateur d=in.begin();d!=in.end();++d) ds.push_back(d->_SYMBptr->feuille);
  for (const_iterateur d=ds.begin();d!=ds.end();++d){
    if (free_of(*d,x)) continue;
    const gen s=ap2(_solve,evl(*d),x);
    if (s.type!=_VECT) continue;
    for (const_iterateur r=s._VECTptr->begin();r!=s._VECTptr->end();++r){
      double c;
      if (!real_of(*r,c)) continue;
      for (unsigned i=0;i<w.size();++i){
        const vecteur q=w[i].is_symb_of_sommet(at_and)?gen2vecteur(w[i]._SYMBptr->feuille):vecteur(1,w[i]);
        gen lo,hi; // the bounds: x>lo, x<hi, 0 without one
        bool ok=true;
        double l=-1e30,h=1e30;
        for (const_iterateur t=q.begin();ok && t!=q.end();++t){
          ok=inequality(*t);
          if (!ok) break;
          const gen & a=t->_SYMBptr->feuille[0],& b=t->_SYMBptr->feuille[1];
          const bool up=t->is_symb_of_sommet(at_inferieur_strict) || t->is_symb_of_sommet(at_inferieur_egal);
          ok=(a==x) != (b==x) && real_of(a==x?b:a,(a==x)==up?h:l);
          ((a==x)==up?hi:lo)=*t;
        }
        const double e=1e-6*(1+std::abs(c));
        if (!ok || c<l-e || c>h+e) continue;
        const gen L=sym2(at_inferieur_strict,x,*r),R=sym2(at_superieur_strict,x,*r);
        gen A=c>l+e?is_zero(lo)?L:sym2(at_and,lo,L):gen(0),B=c<h-e?is_zero(hi)?R:sym2(at_and,R,hi):gen(0);
        w[i]=is_zero(A)?B:A;
        if (!is_zero(A) && !is_zero(B)) w.insert(w.begin()+ ++i,B);
      }
    }
  }
}
static giac::gen open_power(const giac::gen & g,const giac::gen & f,const giac::gen &){ // (-3*y)^2: 9*y^2 (expand left it)
  using namespace giac;
  if (isv(g,at_pow,2) && f[1].type==_INT_ && f[1].val>1 && (f[0].is_symb_of_sommet(at_prod) || f[0].is_symb_of_sommet(at_neg))){
    const gen & b=f[0]._SYMBptr->feuille;
    if (b.type!=_VECT){
      const gen p=spw(b,f[1]);
      return spr(f[1].val%2?minus_one:plus_one,b.is_symb_of_sommet(at_prod)?open_power(p,p._SYMBptr->feuille,0):p);
    }
    gen r=1;
    for (const_iterateur it=b._VECTptr->begin();it!=b._VECTptr->end();++it) r=spr(r,spw(*it,f[1]));
    return r;
  }
  return symbolic(g._SYMBptr->sommet,f);
}
// an equation in sin, cos and tan of x only: its solutions v are those of one turn (a period further there are more)
static __attribute__((noinline)) bool one_turn(const giac::gen & e,const giac::gen & x,const giac::gen & v){
  using namespace giac;
  if (!isv(e,at_equal,2)) return false;
  const vecteur l=lvarx(evl(e._SYMBptr->feuille[0]-e._SYMBptr->feuille[1]),x),w=v.type==_VECT?*v._VECTptr:vecteur(1,v);
  if (l.empty() || w.empty()) return false;
  for (const_iterateur it=l.begin();it!=l.end();++it)
    if (!(it->is_symb_of_sommet(at_sin) || it->is_symb_of_sommet(at_cos) || it->is_symb_of_sommet(at_tan)) || lvarx(it->_SYMBptr->feuille,x)!=vecteur(1,x) || !free_of(dv(it->_SYMBptr->feuille,x),x)) return false;
  const double top=angle_radian(contextptr)?6.2831853:359.99999;
  for (const_iterateur it=w.begin();it!=w.end();++it){
    if (!isv(*it,at_equal,2)) return false;
    const gen d=evf(it->_SYMBptr->feuille[1]);
    if (d.type!=_DOUBLE_ || d._DOUBLE_val<0 || d._DOUBLE_val>=top) return false;
  }
  return true;
}
static const char * turn_text(const giac::gen & x){ // for 0 <= x < 2pi
  static char b[40];
  strcpy(b,"for 0 \xe2\x89\xa4 ");
  strncat(b,x._IDNTptr->id_name,12);
  strcat(b,angle_radian(contextptr)?" < 2\xcf\x80":" < 360");
  return b;
}
static __attribute__((noinline)) giac::gen whole(const giac::gen & v){ // 3.0: 3
  if (v.type!=giac::_DOUBLE_ || !(fabs(v._DOUBLE_val)<1e6)) return v;
  const double d=v._DOUBLE_val<0?-v._DOUBLE_val:v._DOUBLE_val;
  const int k=int(d+0.5);
  return d==k?giac::gen(v._DOUBLE_val<0?-k:k):v;
}
static __attribute__((noinline)) giac::gen named(const char * n,const giac::gen & v){ return giac::symb_equal(giac::gen(giac::identificateur(n)),v); }
static __attribute__((noinline)) giac::gen poly_of(const giac::gen & c,const giac::gen & x){ // its coefficients, the highest power first: as a sum
  using namespace giac;
  const vecteur & v=*c._VECTptr;
  vecteur t;
  for (unsigned i=0;i<v.size();++i){
    if (is_zero(v[i])) continue;
    const int e=v.size()-1-i;
    const gen p=e>1?spw(x,e):x;
    t.push_back(!e?v[i]:is_one(v[i])?p:is_minus_one(v[i])?sym1(at_neg,p):spr(v[i],p));
  }
  return t.empty()?gen(0):join(t,at_plus);
}
// giac's bare lists and types as a textbook has them (the user, build 44): the polynomial of pcoeff, the
// curve of a regression, a u+b v = d, the matrices of lu named
static __attribute__((noinline)) void proper(giac::gen & g,const giac::gen & in,std::string & msg){
  using namespace giac;
  if (g.type==_MOD){ // 17 mod 5: 2
    static char b[24];
    const gen m=*(g._MODptr+1);
    g=*g._MODptr;
    if (is_strictly_positive(-g,contextptr)) g=g+m;
    const std::string n=m.print(contextptr);
    if (n.size()<16){ strcpy(b,"mod "); strcat(b,n.c_str()); steps_why=b; }
    return;
  }
  static char h[12]; // the function's name (0: none)
  h[0]=0;
  if (in.type==_SYMB) strncpy(h,in._SYMBptr->sommet.ptr()->s,11);
  const gen f=in.type==_SYMB?in._SYMBptr->feuille:gen(0);
  if (g.type==_STRNG){
    const std::string t=*g._STRNGptr;
    const char * const e=!strcmp(h,"hex")?"base 16":!strcmp(h,"bin")?"base 2":!strcmp(h,"oct")?"base 8":0;
    const size_t z=t.find('0');
    if (!e || z==std::string::npos || z>1 || t.size()<z+2) return;
    const bool pre=isalpha((unsigned char)t[z+1]) && t.size()>z+2;
    std::string o=t.substr(0,z)+t.substr(z+(pre?2:0),t.size()-z-(pre?2:0));
    for (unsigned i=0;i<o.size();++i) o[i]=toupper(o[i]);
    g=gen(identificateur(o));
    steps_why=e;
    return;
  }
  if (g.type!=_VECT) return;
  const vecteur v=*g._VECTptr;
  const unsigned n=v.size();
  const gen x=gen(identificateur("x"));
  if (!strcmp(h,"pcoeff") && n) g=poly_of(g,x);
  else if (!strcmp(h,"charpoly") && n>1 && g.subtype!=_SEQ__VECT) g=poly_of(g,x);
  else if (g.subtype==_POLY1__VECT){ g.subtype=0; steps_why="highest power first"; }
  else if ((!strcmp(h,"egcd") || !strcmp(h,"abcuv") || !strcmp(h,"iabcuv")) && n>1 && f.type==_VECT && f._VECTptr->size()>1){ // a u+b v = d
    const vecteur w=*eval(f,1,contextptr)._VECTptr;
    if (n==2 && w.size()<3) return;
    std::string t; // (as text: giac's product would lose the parentheses of 12(-1))
    for (int i=0;i<2;++i){
      const std::string p=w[i].print(contextptr);
      t+=i?"+":"";
      t+=p.find_first_not_of("0123456789")==std::string::npos?p:"("+p+")";
      t+="*("+v[i].print(contextptr)+")";
    }
    g=gen(identificateur(t+"="+(n>2?v[2]:w[2]).print(contextptr)));
  }
  else if (!strcmp(h,"iquorem") && n==2){ // 17=5*3+2
    const vecteur w=*eval(f,1,contextptr)._VECTptr;
    std::string t=w[0].print(contextptr)+"=";
    for (int i=0;i<2;++i){
      const gen & u=i?v[0]:w[1];
      const std::string p=u.print(contextptr);
      t+=i?"*":"";
      t+=isneg(u)?"("+p+")":p;
    }
    g=gen(identificateur(is_zero(v[1])?t:t+"+"+v[1].print(contextptr)));
  }
  else if (strstr(in.type==_SYMB?in._SYMBptr->sommet.ptr()->s:"","_regression") && n>1){
    vecteur c(v);
    for (iterateur it=c.begin();it!=c.end();++it) if (it->type==_SYMB) *it=evf(*it); // (logarithms by the line: decimals)
    const char k=h[0];
    if (k=='p' && h[2]=='l') g=poly_of(gen(c),x);
    else if (n!=2) return;
    else if (k=='l' && h[1]=='i') g=poly_of(gen(c),x);
    else g=k=='l'?spl(spr(c[0],sym1(at_ln,x)),c[1]):spr(c[1],k=='e'?spw(c[0],x):spw(x,c[0])); // y = a ln(x)+b, b a^x, b x^m
    g=named("y",g);
  }
  else if (!strcmp(h,"quartiles") && n==5){
    static const char * const q[]={"min","Q_1","median","Q_3","max"};
    vecteur w;
    for (int i=0;i<5;++i) w.push_back(named(q[i],whole(v[i].type==_VECT && !v[i]._VECTptr->empty()?v[i]._VECTptr->front():v[i])));
    g=gen(w,_SEQ__VECT);
  }
  else if (!strcmp(h,"lu") && n==3 && v[0].type==_VECT){ // (its rows' order as a matrix: P A = L U)
    const vecteur & p=*v[0]._VECTptr;
    vecteur P;
    for (unsigned i=0;i<p.size();++i){
      vecteur r(p.size(),0);
      if (p[i].type==_INT_ && unsigned(p[i].val)<p.size()) r[p[i].val]=1;
      P.push_back(r);
    }
    g=makesequence(named("P",gen(P)),named("L",v[1]),named("U",v[2]));
    steps_why="P A = L U";
  }
  else if (!strcmp(h,"jordan") && n==2 && ckmatrix(v[0])){ g=makesequence(named("P",v[0]),named("J",v[1])); steps_why="A = P J P^(-1)"; }
  else if (!strcmp(h,"egv") && !n) msg="not enough eigenvectors for a matrix of them";
#if defined FLOWCE_VECTORS || defined HOSTGIAC
  else if ((!strcmp(h,"egv") || !strcmp(h,"eigenvects")) && ckmatrix(g)) g=steps_la_order(eval(f,1,contextptr),g,contextptr);
#endif
  else if (!strcmp(h,"eigenvals") && n>1){ // (the smallest first: giac's order changes)
    vecteur w(v);
    double p,q;
    for (unsigned i=1;i<n;++i) for (unsigned j=i;j && real_of(w[j-1],p) && real_of(w[j],q) && p>q;--j) swapgen(w[j-1],w[j]);
    g=gen(w,g.subtype);
  }
  else if (!strcmp(h,"egvl") && ckmatrix(g)){ // (giac: on the diagonal of a matrix)
    vecteur w;
    std::vector<double> d; // (the smallest first: giac's order changes from one time to the next)
    for (unsigned i=0;i<n;++i){
      double y=0;
      unsigned j=i;
      if (real_of(v[i][i],y)) for (j=0;j<i && d[j]<=y;) ++j;
      d.insert(d.begin()+j,y);
      w.insert(w.begin()+j,named("lambda",v[i][i]));
    }
    g=gen(w,_SEQ__VECT);
  }
  else if (!strcmp(h,"linsolve") && f.type==_VECT && f._VECTptr->size()==2 && f[1].type==_VECT && f[1]._VECTptr->size()==n){
    vecteur w;
    for (unsigned i=0;i<n;++i) w.push_back(symb_equal(f[1][i],v[i]));
    g=gen(w,_SEQ__VECT);
  }
}
// the equation's difference changes sign from 0 to a full turn, not across a pole
static __attribute__((noinline)) bool crosses(const giac::gen & eq,const giac::gen & x){
  using namespace giac;
  const gen f=evl(eq._SYMBptr->feuille[0]-eq._SYMBptr->feuille[1]);
  const double w=(angle_radian(contextptr)?6.2831853:360)/48;
  double y0=0,y;
  bool was=false;
  for (int k=0;k<=48;++k){
    const bool is=at(f,x,k*w,y) && std::abs(y)<3;
    if (is && was && (y0<0)!=(y<0)) return true;
    was=is; y0=y;
  }
  return false;
}
void answer_after(giac::gen & g,const answer_ctx & a,std::string & msg,giac::gen & graw){
  using namespace giac;
#if defined FLOWCE_SERIES || defined HOSTGIAC
  if (ti_seq_names[0] && !a.tabled) g=steps_seqval(g,contextptr); // (s(3), s(n) = sum(a(k),k,1,n): a's terms)
#endif
  if (a.appmsg){ // area(x^2): how to call it
    msg=a.appmsg;
    return;
  }
  bool de_done=a.tabled;
  if (const char * e=error_text(g)){ // (giac's own words are for its programmers)
    if (strstr(e,"Not invertible")){ msg="no inverse (the determinant is 0)"; return; }
    if (strstr(e,"Index outside")){ msg="No such entry (the first one is number 0)"; return; }
    if (strstr(e,"dotvecteur")){ msg="The sizes do not match"; return; }
    const bool de=a.gin.type==_SYMB && !strcmp(a.gin._SYMBptr->sommet.ptr()->s,"desolve");
    if (a.vars.type==_VECT || de){
#ifdef WITH_DESOLVE
      if (de) g=steps_de_value(a.gin,0,contextptr); // (exact, Bernoulli: giac gave up)
      else
#endif
      g=steps_iq_points(a.gin,contextptr); // (two circles: where they cross)
      if (g.type!=_VECT && !de) g=steps_nl_value(a.gin,contextptr); // (Lagrange: y=2kx, x=2ky, x^2+y^2=8)
      if (g.type!=_VECT){ msg="could not be solved"; return; }
      de_done=de;
    }
    else if (a.gin.is_symb_of_sommet(at_laplace)){ msg="no formula found"; return; }
    else if ((strstr(e,"Bad Argument Value") || strstr(e,"Bad Argument Type")) && !a.definite && !strstr(e,"units")){ msg="This does not work with these values"; return; }
  }
  if (!a.cases.empty()){
    msg=cases_math(a.cases);
    return;
  }
#if defined FLOWCE_SERIES || defined HOSTGIAC
  // the Taylor polynomial p_n (series(f,x,a,n)): its terms as on paper, no O(x^5); p_4 of 4x^5/5+... is 0
  if (a.taylor && contains(g,at_order_size)){
    vecteur t=g.is_symb_of_sommet(at_plus) && g._SYMBptr->feuille.type==_VECT?*g._SYMBptr->feuille._VECTptr:vecteur(1,g),q;
    for (const_iterateur it=t.begin();it!=t.end();++it)
      if (!contains(*it,at_order_size))
        q.push_back(*it);
    g=q.empty()?gen(0):q.size()==1?q[0]:symbolic(at_plus,gen(q,_SEQ__VECT));
  }
  if (a.taylor) g=taylor_form(g,a.tin); // (1-(x-1)-(x-1)^2/2: giac's sum distributed -(x-1) as 1-x+1)
#endif
  if (a.gin.is_symb_of_sommet(at_expand)) g=evl(map_nodes(g,open_power,0));
  if (contains(g,at_piecewise)) g=cases_out(g,true);
  if ((is_undef(g) && contains(a.gin,at_piecewise)) || (g.type==_STRNG && !strncmp(g._STRNGptr->c_str(),"// No case",10))){
    msg="undefined (no piece holds there)";
    return;
  }
  answer_simplify(); // autosimplify(0) typed: the status bar shows it with this answer
  if (sci_in && (g.type==_INT_ || g.type==_ZINT || g.type==_FRAC)){ // (numbers in E notation, worked out exactly)
    int e10=0;
    const std::string m=exact_sci(g,6,e10,contextptr);
    char e[8];
    sprintf(e,"%d",e10);
    if (!m.empty())
      g=e10>-30 && e10<30?gen(m+"e"+e,contextptr):gen(identificateur((m=="1"?std::string():m=="-1"?std::string("-"):m+"*")+"10^("+e+")")); // (in the floats' range: a decimal, as before; past it: as on paper, 1.4576*10^(-49))
  }
  sci_in=false;
#ifdef WITH_DESOLVE
  if (a.gin.type==_SYMB && !strcmp(a.gin._SYMBptr->sommet.ptr()->s,"desolve") && !de_done) g=steps_de_value(a.gin,g,contextptr);
#endif
  if (g.type==_VECT && a.gin.type==_SYMB && !strcmp(a.gin._SYMBptr->sommet.ptr()->s,"desolve")){ // [1/(C1-x)]: the solution; two: y=..., y=...
    const gen & f=a.gin._SYMBptr->feuille;
    const gen y=f.type==_VECT && f.subtype==_SEQ__VECT && f._VECTptr->size()==3?f._VECTptr->back():gen(identificateur("y"));
    vecteur v=*g._VECTptr;
    if (v.empty()){ msg="could not be solved"; return; }
    if (v.size()==1) g=v[0];
    else if (y.type==_IDNT || is_equal(v[0])){ // (a system: x=..., y=...)
      for (iterateur it=v.begin();it!=v.end();++it) if (!is_equal(*it)) *it=symb_equal(y,*it);
      g=gen(v,_SEQ__VECT);
    }
  }
  if (a.definite && a.real_in && has_i(g) && !has_inf_or_undef(g))
    g=real_ftc(a.gin,g); // x^(-1/3) from -1 to 8: 9/2
  if (interrupted) // ON (main.cc says Interrupted): none of the steps below on giac's errors
    return;
  if (contains(g,at_bounded_function)) // lim sin(x) at infinity, sum((-1)^n)
    msg=a.typed_sum?"diverges (the terms do not go to 0)":a.typed_limit?"no limit (it oscillates)":"";
  else if (g.is_symb_of_sommet(at_sum)) // an infinite sum giac could not do (every build: 2.4's sum(1/n^2) = pi^2/6)
    g=known_sum(g,msg);
  else if (is_undef(g) && isv(a.gin,at_sum,4)){
    vecteur w(*a.gin._SYMBptr->feuille._VECTptr); // sum(n*x^n,n,1,inf): giac's undef
    for (unsigned i=0;i<w.size();++i)
      if (i!=1)
        w[i]=evl(w[i]);
    const gen s=seq(w,at_sum);
    const gen h=known_sum(s,msg);
    if (!(h==s))
      g=h;
  }
  else
    limit_dne(a.gin,g,msg); // lim 1/x at 0: does not exist (giac: an unsigned infinity)
  if (msg.empty() && !a.typed_limit && !a.typed_sum && !a.definite && (is_undef(g) || is_inf(g)) && too_large(a.gin))
    msg="Too long to show";
  if (msg.empty() && a.typed_limit && (is_undef(g) || g.type==_STRNG) && swings(a.gin))
    msg="no limit (it oscillates)";
  if (msg.empty() && g==unsigned_inf && !a.typed_limit && !a.typed_sum) // (DeltaCE) 1/0, x/0: giac's unsigned infinity
    msg="undefined (a division by 0)";
  if (msg.empty() && is_undef(g) && g.type!=_STRNG && g.type!=_VECT && !a.definite && !a.typed_sum) // (DeltaCE) 0/0: giac's undef (not its errors)
    msg=a.typed_limit?"no limit found":a.near?"no solution found there":a.gin.is_symb_of_sommet(at_fsolve)?"no solution found":"undefined"; // (x*cos(x) at infinity)
#if defined FLOWCE_SERIES || defined HOSTGIAC
  // a power series giac has no value for (undef, the sum left): its interval of convergence, by
  // the steps' ratio test (the course's sum((k^2+1)/8^k*(x-1)^(3k),k,0,inf): -1 < x < 3)
  if (msg.empty() && (is_undef(g) || g.is_symb_of_sommet(at_sum)) && a.gin.is_symb_of_sommet(at_sum)){
    const gen r=series_interval(a.gin);
    if (!is_zero(r))
      g=r;
  }
#endif
  if (msg.empty() && (g==plus_inf || g==minus_inf) && a.gin.is_symb_of_sommet(at_sum)) // a series
    msg=g==plus_inf?"diverges (to +infinity)":"diverges (to -infinity)"; // that diverges says so
  if (!msg.empty()) // "diverges": g is not shown (evalf below re-ran giac's sum of it: 40 s)
    return;
  // a finite sum: over more than 800 terms giac stops ("Invalid dimension", its list limit), and
  // sum(1/k^2,k,1,100) is a fraction of 80 digits: decimal values (the terms added in floats; ON
  // or CLEAR stops)
  if (isv(a.gin,at_sum,4)
      && (g.type==_STRNG || (g.type==_FRAC && g.print(contextptr).size()>40))){
    const vecteur & v=*a.gin._SYMBptr->feuille._VECTptr;
    const gen lo=evl(v[2]),hi=evl(v[3]),f=evl(v[0]);
    if (g.type==_FRAC){
      msg=exact_dec(g,10,contextptr); // (its digits exact: 7.999999829, not the floats' 8.0)
      if (!msg.empty())
        return;
      g=evf(g);
    }
    else if (lo.type==_INT_ && hi.type==_INT_ && hi.val-lo.val<1000000 && v[1].type==_IDNT){
      double s=0;
      for (int k=lo.val;k<=hi.val;++k){
        control_c();
        const gen y=evf(sbs(f,v[1],k));
        if (interrupted || y.type!=_DOUBLE_ || y._DOUBLE_val!=y._DOUBLE_val) // (NaN: overflow)
          break;
        s+=y._DOUBLE_val;
        if (k==hi.val)
          g=gen(s);
      }
    }
  }
  if (g.type==_FRAC && is_positive(-g._FRACptr->den,contextptr)) // -3/-4 (telescoping sums)
    g=(-g._FRACptr->num)/(-g._FRACptr->den);
  if (a.definite && (g.type==_STRNG || is_undef(g) || (g.type==_DOUBLE_ && is_inf(g))) && isv(a.gin,at_integrate,4) && !is_inf(evl(a.gin._SYMBptr->feuille[2])) && !is_inf(evl(a.gin._SYMBptr->feuille[3])))
    g=a.gin; // (giac's numeric integration failed or met a pole: not said to diverge unless a pole is found below)
  focus_phase=83;
  trace_step("eval",g);
  if (contains(g,at_integrate) && !a.tabled){ // x*sec(x)^2: by parts
    g=integrate_by_parts(a.gin,g);
    if (a.definite && g.type==_DOUBLE_ && is_inf(g)) g=a.gin; // (cos(x)/x from 0 to 2 was "infinity")
    trace_step("by parts",g);
    double lo,hi;
    if (a.definite && contains(g,at_integrate)){ // no value: x/cos(x)^2 from -pi to pi diverges
      const vecteur & v=*a.gin._SYMBptr->feuille._VECTptr;
      const gen f=evl(v[0]);
      if (v[1].type==_IDNT && !contains(f,at_integrate) && real_of(evl(v[2]),lo) && real_of(evl(v[3]),hi) && lo<hi){
        std::vector<double> weak;
        if (exact_pole(f,v[1],evl(v[2]),evl(v[3]),weak) || pole_inside(f,v[1],lo,hi,weak)){
          msg="diverges (the integrand is unbounded on the interval)";
          return;
        }
      }
    }
    if (a.ivar.type==_IDNT && !g.is_symb_of_sommet(at_integrate) && !same_slope(g,a.gin._SYMBptr->feuille[0],a.ivar))
      g=a.gin; // (1/(1+sqrt(sin(x))): giac's half done integral mixed x and tan(x/2))
  }
  if (a.definite && isv(a.gin,at_integrate,4) && !steps_why && !is_undef(g) && !is_inf(g) && hidden_pole(a.gin)){
    msg=is_inf(evl(a.gin._SYMBptr->feuille[2])) || is_inf(evl(a.gin._SYMBptr->feuille[3]))?"diverges (the improper integral does not converge)":"diverges (the integrand is unbounded on the interval)";
    return;
  }
  if (interrupted)
    return;
  // a derivative of tan, cot, sec or csc: the steps' form (sec(x)^2, not 1/cos(x)^2), unless giac's
  // simplified one is shorter (sec(x) for ln(sec(x)+tan(x)))
  gen rs=undef;
  if (isv(a.gin,at_derive,2)
      && a.gin._SYMBptr->feuille._VECTptr->back().type==_IDNT && (a.typed_sec || contains(a.gin,at_tan))
      && !contains(a.gin._SYMBptr->feuille._VECTptr->front(),at_derive))
    rs=steps_derivative(a.gin._SYMBptr->feuille._VECTptr->front(),a.gin._SYMBptr->feuille._VECTptr->back(),contextptr); // (as typed: cot stays cot)
  gen nin=0,nout=0;
  normal_in=&nin; normal_out=&nout; // (safe_normal's memory, to drop_constants)
  if (a.autosimp && !a.tabled){
    g=auto_simplify(g);
#if defined FLOWCE_SERIES || defined HOSTGIAC
    g=steps_epow(g,contextptr); // ((2e^2-2)/(e^3-e^2): (2e+2)/e^2)
#endif
    focus_phase=112;
    g=collect_rational(power_sums(g)); // -7x^(5/2)+4x^(1/3)/3+28/(9x^(5/9))
  }
  focus_phase=113;
  trace_step("auto_simplify",g);
  if (g.type==_SYMB && taille(g,200)<200){
    if (has_name(g,"c_0") && !g.is_symb_of_sommet(at_plus)){ // desolve's constants
      const gen e=expand(g,contextptr);
      if (!bad(e))
        g=e;
    }
    if (a.gin.is_symb_of_sommet(at_sum) && lidnt(g).size()==1 && lvar(g).size()==1 && !has_inf_or_undef(g)){ // to n: factored
      const gen f=_factor(g,contextptr);
      if (!bad(f) && taille(f,200)<=taille(g,200))
        g=f;
    }
    if (a.gin.is_symb_of_sommet(at_simplify) && contains(g,at_tan) && !contains(a.gin,at_tan)){
      const gen in=evl(a.gin._SYMBptr->feuille); // sin(x)^4-cos(x)^4: -cos(2x)
      const gen sc=_tan2sincos(in,contextptr);
      for (int k=0;k<3;++k){
        const gen t=k==2?_tlin(in,contextptr):ratn(k?_trigcos(sc,contextptr):_trigsin(sc,contextptr));
        if (!bad(t) && (contains(g,at_tan) || taille(t,200)<taille(g,200)))
          g=t;
      }
    }
  }
  focus_phase=114;
  if (a.autosimp && !a.tabled && g.type==_SYMB && taille(g,200)<200){
    focus_phase=110;
    g=textbook_powers(normal_args(g));
    trace_step("normal_args",g);
  }
  if (a.ivar.type==_IDNT && !a.tabled){
    focus_phase=111;
    g=drop_constants(map_nodes(g,ln_conjugate,a.ivar),a.ivar);
    focus_phase=117;
    if (contains(g,at_exp) && top_sum(_numer(g,contextptr))){ // e^x(sin(x)+cos(x))/2, not
      focus_phase=118;
      const gen fg=form_op(FORM_FACT,g);                       // (e^x*cos(x)+e^x*sin(x))/2
      focus_phase=119;
      if (!bad(fg) && taille(fg,400)<taille(g,400) && !xcas::has_radical(fg))
        g=fg;
    }
    trace_step("drop_constants",g);
  }
  normal_in=0;
  if (a.ivar.type==_IDNT) // (the table's too: 1/(5x) by usub)
    g=ln_split(g,a.ivar);
  focus_phase=84;
  if (interrupted)
    return;
  trace_step(fewest_terms(g)?"fewest terms":"terms: maybe fewer",g);
  if (a.typed_sec) // sec(x)tan(x), not sin(x)/cos(x)^2, for the derivative of sec(x)
    g=sec_only(g);
  if (!is_undef(rs) && taille(rs,200)<=taille(g,200)+4)
    g=rs;
  if (a.simp && g.type==_SYMB && !fewest_terms(g) && !contains(g,at_sum) && !(fn_tree(g) && free_name(g)) && evf(g).type==_DOUBLE_){ // a number (not a sum giac
    // left: evalf would sum it), its terms collected:
    const gen m=map_nodes(g,ln_power,0),e=radicals(m)==1?nrm(m):ratn(m); // 12ln(2)-6ln(4)+3: 3; subst's
    trace_step("terms collected",e);
    if (!bad(e) && plus_terms(e)<plus_terms(g) && taille(e,400)<=taille(g,400))
      g=e; // (2523-4*29*sqrt(29)-5046+348*sqrt(29)+2339)/16 is (29sqrt(29)-23)/2
  }
  focus_phase=115;
  if (a.autosimp && g.type==_SYMB && steps_is_division(a.gin,0,contextptr)){ // (x^3+1)/(x-2): x^2+2x+4+9/(x-2)
    const gen q=long_division(g);
    if (!is_undef(q)) g=q;
  }
  graw=g; // (the long-polynomial check of answer_print expands it: expand ignores a built division)
  if (!a.tabled && (g.type==_SYMB || g.type==_VECT) && taille(g,200)<200)
    g=map_nodes(g,frac_root,0); // (81/16)^(1/4): 3/2
  focus_phase=116;
  if (g.type==_SYMB && taille(g,200)<200 && !contains(g,at_order_size) && !a.taylor) // (series: as is, 1+x-2x^2 also without its O)
    g=positive_first(g);
  trace_step("positive_first",g);
  focus_phase=85;
  if (a.near && g.type==_DOUBLE_) g=vecteur(1,g); // (one start: one solution)
  if (a.var.type==_IDNT){
    if (g.type==_VECT && inequality(a.sol_eq) && !(g._VECTptr->size()==1 && g._VECTptr->front()==a.var)){
      vecteur w(*g._VECTptr);
      without_holes(w,a.sol_eq,a.var);
      g=w;
    }
    else if (g.type==_VECT && a.real_in && isv(a.sol_eq,at_equal,2)){
      vecteur w;
      for (const_iterateur it=g._VECTptr->begin();it!=g._VECTptr->end();++it) if (!outside(a.sol_eq,a.var,*it)) w.push_back(*it);
      g=gen(w,g.subtype);
    }
    if (g.type==_STRNG || (g.type==_VECT && !g._VECTptr->empty() && g._VECTptr->front().type==_STRNG))
      msg=g.type==_STRNG && !g._STRNGptr->compare(0,6,"every ")?*g._STRNGptr:"could not be solved"; // (giac's error text; conj_solve's circle)
    else if (g.type==_VECT && g._VECTptr->size()==1 && g._VECTptr->front()==a.var)
      msg="all x in the domain"; // sin(x)<2, (x-1)/(x-1)>0
    else if (g.type==_VECT && g._VECTptr->empty()){
      msg=a.near?"no solution found there":a.gin.is_symb_of_sommet(at_fsolve)?"no real solution":"no solution";
      const gen c=complex_solutions(a.sol_eq,a.var,contextptr); // (x^2+9=0: x=3i, x=-3i, not "no solution": issue #3)
      if (c.type==_VECT && !c._VECTptr->empty()){ msg.clear(); g=solutions_as_equations(c,a.var); steps_why="no real solution"; }
      if (msg=="no solution" && isv(a.sol_eq,at_equal,2) && (contains(a.sol_eq,at_sin) || contains(a.sol_eq,at_cos) || contains(a.sol_eq,at_tan)) && (endless_trig(evl(a.sol_eq),a.var) || crosses(a.sol_eq,a.var))){ // (tan(x/2)=cos(x-pi/3): giac says none)
        const gen top=angle_radian(contextptr)?evf(2*cst_pi):gen(360.0);
        const gen r=evl(symbolic(at_fsolve,makesequence(a.sol_eq,symb_equal(a.var,symbolic(at_interval,makesequence(0,top))))));
        if (r.type==_VECT && !r._VECTptr->empty()){ msg.clear(); g=solutions_as_equations(r,a.var); steps_why=angle_radian(contextptr)?"in decimals, from 0 to 2*pi":"in decimals, from 0 to 360"; }
        else msg="could not be solved";
      }
      static const short ts[]={1,3,4,6,50,140,220,320};
      for (int i=0;i<8;++i){
        if (inequality(a.sol_eq) && rel_at(a.sol_eq,a.var,ts[i],vecteur())==1 && !outside(a.sol_eq,a.var,gen(int(ts[i])))) msg="could not be solved"; // (csc(x)>=1/2, true there: giac finds nothing)
      }
    }
    else {
      const gen & e=a.sol_eq;
      // sin(x)>x/2, both sides 0 at 0: 0<x, not 1.37e-26<x
      if ((inequality(e) || isv(e,at_equal,2)) && is_zero(evl(sbs(e._SYMBptr->feuille[0]-e._SYMBptr->feuille[1],a.var,0))))
        g=map_nodes(g,bound_node,vecteur(1,a.var));
      g=solutions_as_equations(g,a.var);
      if (!steps_why && one_turn(e,a.var,g)) steps_why=turn_text(a.var);
    }
  }
  else if (a.vars.type==_VECT){
    if (g.type==_VECT && g._VECTptr->empty())
      msg="no solution";
    else
      g=system_as_equations(g,a.vars);
  }
  if (g.is_symb_of_sommet(at_integrate)){
    const gen r=steps_int_value(g,contextptr);
    if (!is_undef(r)) g=graw=r;
  }
  if (!steps_why && a.ivar.type==_IDNT && contains(g,at_integrate)) steps_why=g.is_symb_of_sommet(at_integrate)?"no formula found":"no formula found for the integral left";
  if (msg.empty()) proper(g,a.gin,msg);
  g=unheld(g); graw=unheld(graw);
}

std::string answer_print(const giac::gen & g0,const giac::gen & graw,const answer_ctx & a){
  using namespace giac;
  if (contains(g0,at_piecewise)) return unquoted(answer_print(cases_out(g0,false),graw,a));
  const gen & g=g0;
  std::string printed=g.print(contextptr);
  plain_decimal(g,printed);
  if (a.var.type==_IDNT || a.vars.type==_VECT || isv(g,at_equal,2) || g.is_symb_of_sommet(at_and) || (g.type==_VECT && !g._VECTptr->empty() && g._VECTptr->front().is_symb_of_sommet(at_equal))){ // solutions: x=-sqrt(2),x=sqrt(2), not
    strip_equation_parens(printed);              // x=(-sqrt(2)),x=(sqrt(2))
    chain_inequalities(printed);
  }
  bool poly=true; // (DeltaCE: a polynomial's letters only; expanding ln, atan and radicals took 20 s on the calculator, integrate(2/(x^4+5),x))
  if (printed.size()>70 && graw.type==_SYMB){ const vecteur lv=lvar(graw); for (unsigned i=0;i<lv.size() && poly;++i) poly=lv[i].type==_IDNT; }
  if (printed.size()>70 && poly && graw.type==_SYMB && !contains(graw,at_order_size)){ // (a long polynomial)/182: term by term (not a series: its O() spread)
    const gen d=_denom(graw,contextptr);       // (x^14/14+...), which wraps
    if ((d.type==_INT_ || d.type==_ZINT) && !is_one(d) && _numer(graw,contextptr).is_symb_of_sommet(at_plus)){
      gen x=expand(graw,contextptr);
      if (!bad(x)){
        if (x.type==_SYMB && taille(x,200)<200)
          x=positive_first(x); // descending powers, 99x^10/2
        printed=x.print(contextptr);
      }
    }
  }
  focus_phase=86;
  textbook(printed);
  textbook_constants(printed);
#if defined FLOWCE_SERIES || defined HOSTGIAC
  if (ti_seq_names[0]){ // a sequence's terms as the course writes them: a(3) as a_3, a(n+1) as a_(n+1)
    std::string o;
    const char * s=printed.c_str();
    for (int i=0;s[i];++i){
      o+=s[i];
      if (s[i+1]!='(' || !strchr(ti_seq_names,s[i]) || (i && (isalnum((unsigned char)s[i-1]) || s[i-1]=='_')))
        continue;
      int j=i+2;
      while (isalnum((unsigned char)s[j])) ++j;
      if (s[j]==')' && j>i+2 && (isdigit((unsigned char)s[i+2]) || j==i+3)){ o+='_'; o.append(s+i+2,j-i-2); i=j; } // (a_3, a_n)
      else o+='_';
    }
    printed=o;
  }
#endif
  return printed;
}
