// analyze.cc - a function's analysis (analyze.h).
// The points where something can change are found exactly (giac's solve): the edges of the domain
// (zeros of denominators, of radicands, of logarithms' arguments), the zeros of f, f' and f''.
// Between two of them nothing changes, so one test point (a decimal value) gives the sign of the
// whole interval, as on a textbook's sign chart. Limits at the domain's edges and at infinity give
// the asymptotes. A function with sin, cos or tan is studied on a window: one period when it is
// periodic (the families of solutions, all_trig_solutions, listed there), else -2 pi to 2 pi. On a
// window, a factor mixing x with sin(x), or sin with cos, is solved numerically (numroots: giac took
// 14 to 100 s on the calculator), its zeros written k pi/12 when they are exactly.
#include "analyze.h"
#include "steps.h"
#include "answer.h"
#include "mathinput.h"
#include <string.h>
using namespace giac;
#define NOINL __attribute__((noinline))
#ifdef TICE
#define TOL 1e-4 // the calculator's doubles are 32-bit floats
#else
#define TOL 1e-8
#endif
#define EACH(it,v) for (const_iterateur it=(v).begin(),it##_=(v).end();it!=it##_;++it)

static const context * ctx_;
#define CTX ctx_
static bool israt(const gen & g){ return g.type==_INT_ || g.type==_FRAC; }
static gen * var_; // the variable (no global gen: the app has no static constructors)
#define X (*var_)
static std::vector<an_line> * out_;
static gen * per_;          // the period (0: not periodic)
static bool win_;           // studied on the window [lo_, hi_] only
static double lo_, hi_;
static bool ends_;          // no window, but the domain lies between lo_ and hi_
static gen * wlo_, * whi_;  // the window's ends, exact
static std::vector<an_pt> * kp_; // analyze_points: the points, no report
static gen * kper_;

static NOINL bool stop(){ return ctrl_c || interrupted; }
#if defined HOSTGIAC && !defined FLOWCE_EVO
double hg_now_ms(); // tools/hostgiac/driver.cc
#define now_ms hg_now_ms
#define TIMED(what,expr) ([&]{ double t0_=now_ms(); auto r_=(expr); if (getenv("ANDBG")) fprintf(stderr,"  %6.2f ms  %s %s\n",now_ms()-t0_,what,""); return r_; }())
#else
#define TIMED(what,expr) (expr)
#endif
static NOINL gen ev(const gen & g){ return eval(g,1,CTX); }
static NOINL bool isroot(const gen & g){ return g.is_symb_of_sommet(at_sqrt) || g.is_symb_of_sommet(at_surd) || (g.is_symb_of_sommet(at_pow) && g._SYMBptr->feuille[1].type==_FRAC); }
// g has a root (in: under another one)
static NOINL bool hasroot(const gen & g,bool nested=false,bool in=true){
  if (g.type==_VECT){ EACH(it,*g._VECTptr) if (hasroot(*it,nested,in)) return true; return false; }
  if (g.type!=_SYMB) return false;
  const bool rt=isroot(g);
  return (rt && (in || !nested)) || hasroot(g._SYMBptr->feuille,nested,in || rt);
}
// g at v (in decimals at a root of roots: its value is shown so, and the exact one takes seconds)
static NOINL void guards(const gen & g,vecteur & u);
static NOINL bool zero_exact(const gen & g){ // (in decimals first: normal of roots takes seconds)
  const gen d=evalf(g,1,CTX);
  return d.type==_DOUBLE_ && d._DOUBLE_val<1e-3 && d._DOUBLE_val>-1e-3 && is_zero(normal(g,CTX));
}
static NOINL gen at(const gen & g,const gen & v){
  if (hasroot(v,true,false)) return evalf(subst(g,X,evalf(v,1,CTX),false,CTX),1,CTX);
  if (!hasroot(v)) return ev(subst(g,X,v,false,CTX));
  gen h=g; // (sqrt(x^2-3) at -sqrt(3): what is 0 there, exactly; a decimal below 0 was no real root)
  vecteur u;
  guards(g,u);
  EACH(it,u) if (zero_exact(ev(subst(*it,X,v,false,CTX)))) h=subst(h,*it,0,false,CTX);
  const gen r=ev(subst(h,X,v,false,CTX));
  return r.type==_SYMB && zero_exact(r)?gen(0):r;
}
static NOINL double mag(double d){ return d<0?-d:d; }
// g's value as a real number (false: undefined, complex, infinite)
static NOINL bool real(const gen & g,double & d){
  gen z=evalf(g,1,CTX);
  if (g.is_symb_of_sommet(at_piecewise) && (z.type==_FRAC || z.type==_SYMB)) z=evalf(z,1,CTX); // (giac leaves the piece as it is: 1/2, sqrt(2))
  if (z.type==_INT_){ d=z.val; return true; }
  if (z.type!=_DOUBLE_) return false;
  d=z._DOUBLE_val;
  return d-d==0;
}
// g at x = t worked out here: sums, products, whole powers, roots, exp, ln, abs and, in radians, sin, cos and atan of numbers;
// false: something else, or no value (giac's to say). A curve's zeros take hundreds of values, 10 ms and more each by giac
static bool quickat(const gen & g,double t,double & d){
  if (g.type==_INT_){ d=g.val; return true; }
  if (g.type==_DOUBLE_){ d=g._DOUBLE_val; return true; }
  double y,z;
  if (g.type==_FRAC){
    if (!quickat(g._FRACptr->num,t,y) || !quickat(g._FRACptr->den,t,z) || z==0) return false;
    d=y/z;
    return true;
  }
  if (g.type==_IDNT){
    if (g==X) d=t;
    else if (g==cst_pi) d=M_PI;
    else return false;
    return true;
  }
  if (g.type!=_SYMB) return false;
  const gen & a=g._SYMBptr->feuille;
  const unary_function_ptr & o=g._SYMBptr->sommet;
  const bool sum=o==at_plus;
  if ((sum || o==at_prod) && a.type==_VECT){
    z=!sum;
    EACH(it,*a._VECTptr){ if (!quickat(*it,t,y)) return false; if (sum) z+=y; else z*=y; }
    d=z;
    return z-z==0;
  }
  if (o==at_pow && a.type==_VECT && a._VECTptr->size()==2){
    const gen & e=a[1];
    if (!quickat(a[0],t,y)) return false;
    if (e.type==_FRAC && e==gen(1)/2){ if (y<0) return false; d=sqrt(y); return true; }
    if (e.type!=_INT_ || e.val>20 || e.val<-20 || (e.val<=0 && y==0)) return false;
    z=1;
    for (int n=e.val<0?-e.val:e.val;n;--n) z*=y;
    if (e.val<0){ if (z==0) return false; z=1/z; }
    d=z;
    return z-z==0;
  }
  if (a.type==_VECT || !quickat(a,t,y)) return false;
  if (o==at_neg) z=-y;
  else if (o==at_inv){ if (y==0) return false; z=1/y; }
  else if (o==at_sqrt){ if (y<0) return false; z=sqrt(y); }
  else if (o==at_ln){ if (y<=0) return false; z=log(y); }
  else if (o==at_exp) z=exp(y);
  else if (o==at_abs) z=mag(y);
  else if (!angle_radian(CTX)) return false;
  else if (o==at_sin) z=sin(y);
  else if (o==at_cos) z=cos(y);
  else if (o==at_atan) z=atan(y);
  else return false; // (tan: undefined at a pole)
  d=z;
  return z-z==0;
}
static NOINL bool realat(const gen & g,double t,double & d){ return quickat(g,t,d) || real(subst(g,X,gen(t),false,CTX),d); }
// g depends on x
static NOINL bool dep(const gen & g){ return depend(g,*X._IDNTptr); }

// ---------------------------------------------------------------- degrees
// With Degrees set, f is studied in radians all the same: sin(a) of degrees is sin(a pi/180), and with a
// sin, cos or tan of x, x is counted in half turns of pi (x = 180 u/pi, u written x): the windows, the
// periods and the zeros stay multiples of pi. What is shown is turned back: a point u is 180 u/pi.
// (Not a piecewise function: x stays as it is, for its conditions, and the window is 360 wide each way.)
// The same for sin(pi*x), whose period 2 is no multiple of pi: x = u/pi (unit_: pi).
static bool deg_,turn_; // Degrees set; x is u
static const gen * unit_; // u = unit_ x
static NOINL gen perdeg(){ return cst_pi/180; }
static NOINL bool hastrig(const gen & g){
  static const unary_function_ptr * const fs[]={at_sin,at_cos,at_tan};
  for (int i=0;i<3;++i){ const vecteur w=lop(g,fs[i]); EACH(it,w) if (dep(*it)) return true; }
  return false;
}
static NOINL bool isarc(const gen & g){ return g.is_symb_of_sommet(at_asin) || g.is_symb_of_sommet(at_acos) || g.is_symb_of_sommet(at_atan); }
// what x is multiplied by to be studied as u, in un: 180 degrees are pi; else the slope of the sin, cos and tan of f
// when it is no fraction and the others are fractions of it (sin(pi*x)+cos(pi*x/2)); false: x as it is
static NOINL bool unit(const gen & f,gen & un){
  un=perdeg();
  if (deg_) return hastrig(f);
  static const unary_function_ptr * const fs[]={at_sin,at_cos,at_tan};
  bool any=false;
  for (int i=0;i<3;++i){
    const vecteur w=lop(f,fs[i]);
    EACH(it,w) if (dep(*it)){
      const gen k=ev(derive(it->_SYMBptr->feuille,X,CTX));
      double d;
      if (dep(k) || k.type!=_SYMB && k.type!=_IDNT || !real(k,d) || d==0) return false; // (2x, x^2, decimals)
      if (!any){ un=abs(k,CTX); any=true; continue; }
      const gen q=ratnormal(k/un,CTX);
      if (q.type!=_INT_ && q.type!=_FRAC) return false;
    }
  }
  return any;
}
// g of degrees in radians (back: a value the other way), x replaced by x1; without Degrees x alone
static NOINL gen turned(const gen & g,const gen & x1,bool back=false){
  if (g.type==_VECT){ vecteur v=*g._VECTptr; for (unsigned i=0;i<v.size();++i) v[i]=turned(v[i],x1,back); return gen(v,g.subtype); }
  if (g==X) return x1;
  if (g.type!=_SYMB) return g;
  const gen & a=g._SYMBptr->feuille;
  const unary_function_ptr & s=g._SYMBptr->sommet;
  if (s==at_sin || s==at_cos || s==at_tan){
    gen m,b;
    if (deg_ && turn_ && !back && is_linear_wrt(a,X,m,b,CTX)) return symbolic(s,m*X+ratnormal(b*perdeg(),CTX)); // (2x+30: 2u+pi/6)
    const gen t=turned(a,x1,back);
    if (!deg_) return symbolic(s,is_linear_wrt(t,X,m,b,CTX)?ratnormal(m,CTX)*X+ratnormal(b,CTX):ratnormal(t,CTX));
    return symbolic(s,ratnormal(back?t/perdeg():t*perdeg(),CTX));
  }
  const gen r=symbolic(s,turned(a,x1,back));
  return deg_ && isarc(g)?(back?r*perdeg():r/perdeg()):r;
}
static NOINL gen backv(const gen & g){ return deg_ && g.type==_SYMB?turned(g,X,true):g; } // a value to show
static NOINL gen backx(const gen & g){ // a point to show
  if (!turn_) return backv(g);
  if (g.type==_DOUBLE_) return evalf(g/ *unit_,1,CTX);
  return ratnormal(backv(g)/ *unit_,CTX);
}
// ---------------------------------------------------------------- piecewise functions
// f, f' and f'' as giac's piecewise(...): cut into their pieces, each looked at alone where it holds
bool steps_pw_pieces(const gen & g,const gen & x,vecteur & lo,vecteur & hi,vecteur & e,vecteur * in,GIAC_CONTEXT); // steps_pw.inc
gen steps_pw_join(const gen & g,const gen & x,GIAC_CONTEXT); // several in an expression as one
gen steps_vertex(const gen & f,gen x,gen & h,gen & k,bool & work,GIAC_CONTEXT); // steps.cc
gen steps_pw_value(const gen & g,GIAC_CONTEXT); // its derivative, without a value at a corner
std::string cases_text(const gen & g); // answer.cc
static bool ispw(const gen & g){ return g.is_symb_of_sommet(at_piecewise); }
struct pieces { vecteur lo,hi,e,in; pieces(const gen & g,bool ends=false){ if (!steps_pw_pieces(g,X,lo,hi,e,ends?&in:0,CTX)) e.clear(); } }; // (in: which ends belong to each)
// the piece that holds just left (dir -1) or right (1) of p, or at p (0: not at a join), p a number or infinite; undef: none
static NOINL gen piece(const gen & g,const gen & p,int dir){
  const pieces P(g);
  double d=0,a,b;
  const int inf=!is_inf(p)?0:p==plus_inf?1:-1;
  if (!inf && !real(p,d)) return undef;
  for (unsigned i=0;i<P.e.size();++i){
    const bool l=real(P.lo[i],a),h=real(P.hi[i],b);
    if (inf?inf>0?!h:!l:(!l || (dir>0?d>a-TOL:d>a+TOL)) && (!h || (dir<0?d<b+TOL:d<b-TOL))) return P.e[i];
  }
  return undef;
}
static bool near(double a,double b){ return mag(a-b)<=100*TOL*(1+mag(a)); }
static NOINL gen piece_at(const gen & g,const gen & p){ // the piece that holds at p, a join too
  const pieces Q(g,true);
  double d,a,b;
  if (real(p,d)) for (unsigned i=0;i<Q.e.size();++i){
    const bool l=!real(Q.lo[i],a) || (near(d,a)?is_one(Q.in[2*i]):d>a),h=!real(Q.hi[i],b) || (near(d,b)?is_one(Q.in[2*i+1]):d<b);
    if (l && h) return Q.e[i];
  }
  return undef;
}
static NOINL void kp(int kind,const gen & x,const gen & y){ if (kp_){ an_pt p; p.kind=(unsigned char)kind; p.x=backx(x); p.y=backv(y); kp_->push_back(p); } }
// g at the point v is a real number (not 1/ln(0) or exp(-1/0), 0 for giac: no logarithm's argument
// or denominator is 0; nor at a pole of tan found in decimals: huge, not infinite)
static NOINL bool defat(const gen & g,const gen & v){
  static const unary_function_ptr * const fs[]={at_ln,at_log10,at_inv,at_tan};
  double d;
  if (!real(at(g,v),d)) return false;
  if (ispw(g)){ const gen e=piece(g,v,0); return is_undef(e) || defat(e,v); } // (at a join: its value)
  for (int i=0;i<4;++i){
    const vecteur w=lop(g,fs[i]);
    EACH(it,w) if (dep(*it) && (i<3?is_zero(at(it->_SYMBptr->feuille,v)):real(at(*it,v),d) && mag(d)>1e5)) return false;
  }
  return true;
}
gen root_shift(const gen & f,const gen & x,const gen & p,GIAC_CONTEXT); // answer.cc
// a limit of a sum read off its terms (giac: 3 s each on the calculator): at a number, c ln|u| with u=0 there beside terms with values;
// at +-infinity, c ln(P), c atan(P) and numbers, P a polynomial. undef: not that
static NOINL gen lim_terms(const gen & g,const gen & p){
  const bool far=is_inf(p);
  const vecteur w=g.is_symb_of_sommet(at_plus) && g._SYMBptr->feuille.type==_VECT?*g._SYMBptr->feuille._VECTptr:vecteur(1,g);
  gen sum=0,up=0; // (up: of ln|x|, or of -ln|x-p|)
  EACH(it,w){
    if (!dep(*it)){ sum=sum+*it; continue; }
    if (!far && defat(*it,p)) continue;
    const vecteur l=lop(*it,at_ln),a=lop(*it,at_atan);
    if (l.size()+a.size()!=1) return undef;
    const gen h=l.size()?l[0]:a[0],c=ratnormal(*it/h,CTX);
    double y;
    if (dep(c) || !real(c,y)) return undef;
    gen u=h._SYMBptr->feuille;
    const bool bars=u.is_symb_of_sommet(at_abs);
    if (bars) u=u._SYMBptr->feuille;
    if (!far){
      if (!l.size() || !bars || !is_zero(ratnormal(at(u,p),CTX))) return undef;
      if (!is_zero(up) && !is_strictly_positive(up*-c,CTX)) return undef;
      up=-c;
      continue;
    }
    if (lvarx(u,X)!=vecteur(1,X)) return undef;
    const gen d=_degree(makesequence(u,X),CTX),k=_lcoeff(makesequence(u,X),CTX);
    if (d.type!=_INT_ || d.val<1 || !real(k,y)) return undef;
    const bool neg=(y<0)!=(p==minus_inf && (d.val&1));
    if (l.size()){ if (neg && !bars) return undef; up=up+c*d; sum=sum+c*symb_ln(y<0?gen(-k):k); }
    else { if (!angle_radian(CTX)) return undef; sum=sum+(neg?-c:c)*cst_pi_over_2; }
  }
  up=ratnormal(up,CTX);
  if (!is_zero(up)) return is_strictly_positive(up,CTX)?plus_inf:minus_inf;
  return far?ev(sum):gen(undef);
}
// the limit of g at p (dir: -1 left, 1 right, 0 both)
static NOINL gen lim(const gen & g,const gen & p,int dir){ if (ispw(g)){ const gen e=piece(g,p,dir); return is_undef(e)?e:lim(e,p,dir); }
  if (lop(g,at_ln).size()+lop(g,at_atan).size()){ const gen q=lim_terms(g,p); if (!is_undef(q)) return q; }
  if (p.type==_SYMB && hasroot(p) && lop(g,at_ln).size()) return limit(root_shift(g,X,p,CTX),*X._IDNTptr,0,dir,CTX);
  return limit(g,*X._IDNTptr,p,dir,CTX); }

// ---------------------------------------------------------------- points
struct pt { gen v; double d; };
typedef std::vector<pt> pts;
static NOINL void add(pts & v,const gen & p0,double d){
  unsigned i=0;
  while (i<v.size() && v[i].d<d && !near(v[i].d,d)) ++i;
  if ((i<v.size() && near(v[i].d,d)) || v.size()>=24) return;
  pt q; q.v=p0; q.d=d;
  v.insert(v.begin()+i,q);
}
// a sin, cos or tan
static NOINL bool istrig(const gen & g){ return g.is_symb_of_sommet(at_sin) || g.is_symb_of_sommet(at_cos) || g.is_symb_of_sommet(at_tan); }
// -g: g (the sign is not a factor's zero)
static NOINL void unneg(gen & g){ if (g.is_symb_of_sommet(at_neg)) g=g._SYMBptr->feuille; }
static bool inwin(double d){ return !win_ || (d>=lo_-TOL && d<=hi_+TOL); }
// x itself and a sin, cos or tan of x in u (x cos(x) - sin(x)): no exact solution, giac's
// approximations over many periods took 100 s on the calculator
static NOINL bool mixed(const gen & u){
  vecteur k=lvarx(u,X);
  bool bare=false,trig=false;
  EACH(it,k){
    if (*it==X || (it->is_symb_of_sommet(at_pow) && it->_SYMBptr->feuille[0]==X)) bare=true;
    else if (istrig(*it)) trig=true;
  }
  return bare && trig;
}
// the most that the argument of a sin, cos or tan of f not linear in x changes between two of
// numroots' points on [-w,w]: 0 if they all are linear
static NOINL double bent(const gen & f,double w){
  const vecteur k=mergevecteur(mergevecteur(lop(f,at_sin),lop(f,at_cos)),lop(f,at_tan));
  double y,z=0,m=0;
  EACH(it,k){
    const gen & a=it->_SYMBptr->feuille;
    if (!dep(a) || !dep(derive(a,X,CTX))) continue;
    if (m==0) m=TOL;
    bool was=false;
    for (int i=0;i<=96 && !stop();++i){
      const bool ok=realat(a,i*w/48-w,y);
      if (ok && was && mag(y-z)>m) m=mag(y-z);
      was=ok; z=y;
    }
  }
  return m;
}
// exp(x)*sin(x) of degrees: an e^u of f beyond e^60 on [-w,w] (1e38 is the calculator's largest number)
static NOINL bool huge_at(const gen & f,double w){
  const vecteur k=mergevecteur(lop(f,at_exp),lop(f,at_pow));
  EACH(it,k){
    const gen & a=it->_SYMBptr->feuille;
    const bool ex=a.type!=_VECT;
    double y;
    if (dep(ex?a:a[1])) for (int i=-1;i<2;i+=2) if (realat(ex?a:a[1],i*w,y) && mag(y)>(ex?60:26)) return true; // (10^26)
  }
  return false;
}
// g's numerator with tan written sin/cos: tan(x)+x of degrees is 0 half a degree past its poles, no change of sign between
// two of numroots' points
static NOINL gen notan(gen g){
  const vecteur k=lop(g,at_tan);
  EACH(it,k){ const gen & a=it->_SYMBptr->feuille; g=quotesubst(g,*it,symbolic(at_sin,a)/symbolic(at_cos,a),CTX); }
  return k.empty()?g:_numer(ratnormal(g,CTX),CTX);
}
static NOINL gen nice(const gen & g,bool dec=true);
// the number of different sin, cos, tan of x in u (2 in cos(x) - sin(x): giac solves it in 14 s
// on the calculator, through tan(x/2))
static NOINL int kinds(const gen & u){
  vecteur k=lvarx(u,X);
  int n=0;
  EACH(it,k) n+=istrig(*it);
  return n;
}
// a zero of u near 0, a decimal: 0 itself (a numeric solution: 1e-26 for 0) unless u is not 0 there (exp(x)-1000x: 0.001)
static NOINL void tozero(const gen & u,gen & p,double & d){
  double y;
  if (p.type==_DOUBLE_ && mag(d)<100*TOL && (realat(u,0,y)?mag(y)<=TOL:mag(d)<0.1*TOL)){ p=0; d=0; }
}
// r found as a zero of u: k pi/12 when it is one exactly (pi/4, not 0.785398), else the decimal
static NOINL void found(const gen & u,double r,pts & v){
  const double q=r*12/3.14159265358979;
  const int k=(int)(q<0?q-0.5:q+0.5);
  if (mag(q-k)<2e-3){
    gen e=ratnormal(gen(k)*cst_pi/12,CTX);
    if (is_zero(nice(at(u,e)))){ add(v,e,r); return; }
  }
  gen p(r);
  tozero(u,p,r);
  add(v,p,r);
}
// its zeros on the window: on its 96 test points (every multiple of pi/48), where its sign changes
// between two (bisected), where it touches 0 (the smallest |u| near 0, by thirds)
static NOINL void numroots(const gen & u,pts & v){
  enum { N=96 };
  double y[N+1], sc=0;
  char ok[N+1];
  for (int i=0;i<=N && !stop();++i){
    ok[i]=realat(u,lo_+(hi_-lo_)*i/N,y[i]);
    if (ok[i] && mag(y[i])>sc && mag(y[i])<1e4) sc=mag(y[i]); // (not at a pole of tan)
  }
  if (stop()) return;
  const double tiny=1e-4*sc;
#ifdef HOSTGIAC
  if (getenv("ANDBG")){ fprintf(stderr,"  numroots %s on [%g,%g] sc=%g:",u.print(CTX).c_str(),lo_,hi_,sc); for (int i=0;i<=N;i+=12) fprintf(stderr," %d:%g",ok[i],y[i]); fprintf(stderr,"\n"); }
#endif
  for (int i=0;i<=N;++i){
    const double xi=lo_+(hi_-lo_)*i/N;
    if (!ok[i]) continue;
    if (mag(y[i])<=tiny){
      if ((i && ok[i-1] && mag(y[i-1])<mag(y[i])) || (i<N && ok[i+1] && mag(y[i+1])<mag(y[i]))) continue; // (beside a flat zero: tan(x)-x)
      found(u,xi,v); continue; } // (on a test point: pi/4 is one)
    if (i && ok[i-1] && (y[i-1]<0)!=(y[i]<0) && mag(y[i-1])>tiny){ // a sign change: bisected
      double l=xi-(hi_-lo_)/N,h=xi,yl=y[i-1];
      for (int k=0;k<24;++k){
        const double m=(l+h)/2;
        double ym;
        if (!realat(u,m,ym)) break;
        if ((ym<0)==(yl<0)){ l=m; yl=ym; } else h=m;
      }
      double yr;
      const double r=(l+h)/2;
      if (realat(u,r,yr) && mag(yr)<1e3*TOL*(1+sc)) found(u,r,v); // (not a pole)
    }
    else if (i && i<N && ok[i-1] && ok[i+1] && mag(y[i])<mag(y[i-1]) && mag(y[i])<=mag(y[i+1]) && (y[i-1]<0)==(y[i+1]<0) && mag(y[i])<0.05*sc){
      double l=xi-(hi_-lo_)/N,h=xi+(hi_-lo_)/N; // touching 0? the smallest |u| there
      for (int k=0;k<24;++k){
        const double a=l+(h-l)/3,b=h-(h-l)/3;
        double ya,yb;
        if (!realat(u,a,ya) || !realat(u,b,yb)) break;
        if (mag(ya)<mag(yb)) h=b; else l=a;
      }
      double ym;
      if (realat(u,(l+h)/2,ym) && mag(ym)<=tiny) found(u,(l+h)/2,v);
    }
  }
}
static gen * f_;
static const pts * dom_; // the domain's edges, once known
static NOINL double test(const pts & v,int j);
// u changes its sign between a (ya there) and b: the zero there, unless v has one
static NOINL void cross(const gen & u,double a,double ya,double b,double yb,pts & v){
  for (unsigned q=0;q<v.size();++q) if (v[q].d>=a && v[q].d<=b) return;
  double m=b,y=yb;
  const double top=mag(ya)>mag(yb)?mag(ya):mag(yb);
  for (int q=0;q<30;++q){
    m=(a+b)/2;
    if (stop() || !realat(u,m,y)) return;
    if ((y<0)==(ya<0)) a=m; else b=m;
  }
  if (mag(y)<=top) found(u,m,v); // (not a pole)
}
// 0 and 1 themselves, then u's sign at points closer and closer to 0 and to each edge of the domain and further and further
// out: a change with no zero in v there is bisected, and a dip toward 0 searched for one. giac's numeric solve
// looks in a part of the domain only (5x-2ln(-2x-2)-5: 0 at -1.0034)
// shortcut: 4 times further each time, two zeros between two points with no dip at them are not seen; 2 times shows more
static NOINL void edgeroots(const gen & u,pts & v){
  enum { K=9, O=5 }; // 4^-9 to 4^5
  pts e;
  if (dom_) e=*dom_;
  const bool all=e.empty();
  add(e,0,0); // (from 0 too: exp(-x^2)+1/(x-5) has two extrema there, far from 5)
  for (int i=0;i<2;++i) if (defat(u,i) && is_zero(at(u,i))) add(v,i,i); // (exactly: 1, not 1.0)
  const int n=e.size();
  for (int j=0;j<=n;++j){
    double xs[3],ys[3],y;
    if (!all && !realat(*f_,test(e,j),y)) continue;
    const bool in=j && j<n;
    const double w=in?(e[j].d-e[j-1].d)*0.47:0.93; // (not on 1 or a middle: zeros are often there)
    int c=0; // points in a row with a value
    for (int i=in?-K:j?-K:-O;i<=(in?K:j?O:K) && !stop();++i){
      // left of the first edge, right of the last, or from one edge to the middle and on to the next
      const int k=in?(i<0?i:-i):j?i:-i;
      double t=w;
      for (int q=k;q<0;++q) t/=4;
      for (int q=k;q>0;--q) t*=4;
      const double x=in?(i<0?e[j-1].d+t:e[j].d-t):j?e[j-1].d+t:e[0].d-t;
      if (!realat(u,x,y)){ c=0; continue; }
      if (!all && (j && i==-K || j<n && i==K)){ // a zero between the edge and the point nearest to it, where u (a numerator) has a value at
        const double a=e[i<0?j-1:j].d;           // the edge too: exp(7x)-1/(x-2)+50, 0 at 2.0000008 (not where u is 0 there, or x too near to tell)
        double ya;
        if (mag(x-a)>0.01*TOL*mag(a) && realat(u,a,ya) && (ya<0)!=(y<0) && mag(ya)>0.2*mag(y)) cross(u,a,ya,x,y,v);
      }
      if (c==3){ xs[0]=xs[1]; ys[0]=ys[1]; xs[1]=xs[2]; ys[1]=ys[2]; c=2; }
      xs[c]=x; ys[c]=y; ++c;
      if (c>1 && (y<0)!=(ys[c-2]<0)) cross(u,xs[c-2],ys[c-2],x,y,v);
      else if (c==3 && (ys[0]<0)==(y<0) && mag(ys[1])<mag(ys[0]) && mag(ys[1])<mag(y)){
        double l=xs[0],h=x;
        for (int q=0;q<14 && !stop();++q){
          const double a=l+(h-l)/3,b=h-(h-l)/3;
          double ya,yb;
          if (!realat(u,a,ya) || !realat(u,b,yb)) break;
          const bool fa=(ya<0)!=(y<0);
          if (fa || (yb<0)!=(y<0)){ // past 0: one on each side
            const double m=fa?a:b,ym=fa?ya:yb;
            cross(u,xs[0],ys[0],m,ym,v); cross(u,m,ym,x,y,v);
            break;
          }
          if (mag(ya)<mag(yb)) h=b; else l=a;
        }
      }
    }
  }
}
#ifdef __arm__ // TI-84 Evo (evo/): the CE's flash and answers stay as they are
// giac's decimals, the roots of a polynomial in x^(1/n), are off in the 5th digit and one can be missing (60x^6-80x^4+15sqrt(x)+2x^(2/5):
// 0.753498 for 0.753487, no 1.04386): each to where u changes its sign, then the zeros between two that the signs show
static NOINL void sharpen(const gen & u,pts & v){
  pts w;
  for (unsigned i=0;i<v.size() && !stop();++i){
    double a=v[i].d,b=a,ya,yb;
    if (v[i].v.type==_DOUBLE_) for (double h=1e-9*mag(a);h<2e-3*mag(a);h*=4){
      a=v[i].d-h; b=v[i].d+h;
      if (!realat(u,a,ya) || !realat(u,b,yb)) break;
      if ((ya<0)==(yb<0)) continue; // (a double root: left as it is)
      for (int q=0;q<50;++q){
        const double m=(a+b)/2;
        double y;
        if (!realat(u,m,y)) break;
        if ((y<0)==(ya<0)) a=m; else b=m;
      }
      v[i].d=(a+b)/2; v[i].v=gen(v[i].d);
      break;
    }
    add(w,v[i].v,v[i].d);
  }
  if (stop()) return;
  v.swap(w);
  w=v;
  for (unsigned i=0;i<=w.size() && !stop();++i){ // beside the zero on the left, inside, beside the one on the right (or 4, 16... times further out)
    const double l=i?w[i-1].d:0,r=i<w.size()?w[i].d:0;
    double xs=0,ys=0;
    bool was=false;
    for (int k=0;k<7;++k){
      double x,y;
      if (i && i<w.size()) x=k<6?l+(r-l)*(k?k*0.19:0.015):r-(r-l)*0.015;
      else { double s=0.015*(1+mag(i?l:r)); for (int q=0;q<k;++q) s*=4; x=i?l+s:r-s; }
      if (!realat(u,x,y)){ was=false; continue; }
      if (was && (y<0)!=(ys<0)){ if (x<xs) cross(u,x,y,xs,ys,v); else cross(u,xs,ys,x,y,v); }
      was=true; xs=x; ys=y;
    }
  }
}
// roots of x whose polynomial in x^(1/n) is of degree 30 or more: giac's solve takes 50 bytes times its square (175 KB with sqrt(x), x^(2/5) and x^7)
// shortcut: decimals only there (0.000976563 for 1/1024); a solver that needs less memory would keep them exact
static NOINL bool manyroots(const gen & u){
  const vecteur k=rlvarx(u,X);
  int n=1;
  EACH(it,k) if (*it!=X){
    const bool nth=it->is_symb_of_sommet(at_NTHROOT); // (5,x, printed surd(x,5))
    if (!nth && !isroot(*it)) return false;
    gen e=it->is_symb_of_sommet(at_sqrt)?gen(2):it->_SYMBptr->feuille[nth?0:1];
    if (e.type==_FRAC) e=e._FRACptr->den;
    if (e.type!=_INT_) return false;
    n=lcm(gen(n),abs(e,CTX)).val;
  }
  double a,b;
  return n>1 && realat(u,100,a) && realat(u,1000,b) && a!=0 && mag(b/a)<1e30 && n*log10(mag(b/a))>29.5;
}
#endif
// the zeros already found in this analysis (f' and f'' have the domain's edges and factors of f again)
struct zmem { gen u; pts z; };
static std::vector<zmem> * zm_;
static NOINL bool known(const gen & u,pts & v){
  if (zm_) for (unsigned i=0;i<zm_->size();++i) if ((*zm_)[i].u==u){
    const pts & z=(*zm_)[i].z;
    for (unsigned j=0;j<z.size();++j) add(v,z[j].v,z[j].d);
    return true;
  }
  return false;
}
static NOINL void keep(const gen & u,const pts & z,pts & v){
  if (zm_ && !stop()){ zmem m; m.u=u; m.z=z; zm_->push_back(m); }
  for (unsigned j=0;j<z.size();++j) add(v,z[j].v,z[j].d);
}
// a x+b, a T+b with T the exp, sin, cos or tan of a linear argument and -b/a = 0, 1/2, 1 (or their
// opposites): solved here (giac's solve: 0.13 s for x-3 on the calculator, 1 to 9 s for the others)
static NOINL bool simple0(const gen & u,pts & v){
  gen a,b,t;
  double d;
  vecteur k=lvarx(u,X);
  if (k.size()!=1) return false;
  if (k[0]==X){
    if (is_linear_wrt(u,X,a,b,CTX) && israt(a) && israt(b)){
      t=-b/a;
      if (real(t,d) && inwin(d)) add(v,t,d);
      return true;
    }
    gen c;
    return is_quadratic_wrt(u,X,a,b,c,CTX) && israt(a) && israt(b) && israt(c) && is_strictly_positive(4*a*c-b*b,CTX); // (none)
  }
  const bool ex=k[0].is_symb_of_sommet(at_exp), sn=k[0].is_symb_of_sommet(at_sin), cs=k[0].is_symb_of_sommet(at_cos);
  if (!ex && (!win_ || !istrig(k[0]))) return false;
  gen al,be;
  if (!is_linear_wrt(k[0]._SYMBptr->feuille,X,al,be,CTX) || !israt(al)) return false;
  if (!is_linear_wrt(subst(u,k[0],X,false,CTX),X,a,b,CTX) || !israt(a) || !israt(b)) return false;
  const gen c2=-2*b/a; // twice the value: an integer
  if (ex){
    if (!is_strictly_positive(c2,CTX)) return true; // (exp(u) > 0)
    if (c2!=2) return false;
    t=ratnormal(-be/al,CTX);
    if (real(t,d) && inwin(d)) add(v,t,d);
    return true;
  }
  if (c2.type!=_INT_) return false;
  const int c=c2.val;
  if (c>2 || c<-2) return sn || cs; // (|sin| <= 1; a tan: not here)
  if (!sn && !cs && (c&1)) return false;
  // the arguments in twelfths of pi: q0, q1, every p
  static const signed char SQ[]={-6,-2,0,2,6},CQ[]={12,8,6,4,0};
  int q0=sn?SQ[c+2]:cs?CQ[c+2]:c*3/2, p=(sn || cs) && c?24:12, q1=c==1 || c==-1?(sn?12-q0:-q0):q0;
  double A,B;
  if (!real(al,A) || !real(be,B)) return false;
  for (int j=0;j<2;++j){
    const int q=j?q1:q0;
    if (j && q1==q0) break;
    const double w=3.14159265358979/12;
    double k0=((A*lo_+B)/w-q)/p,k1=((A*hi_+B)/w-q)/p;
    if (k0>k1){ const double z=k0; k0=k1; k1=z; }
    for (int n=(int)k0-1;n<=(int)k1+1 && n<(int)k0+40;++n){
      t=ratnormal((gen(q+n*p)*cst_pi/12-be)/al,CTX);
      if (real(t,d) && inwin(d)) add(v,t,d);
    }
  }
  return true;
}
// a T+b x+c, T the exp or ln of a linear argument, whose one extremum is on the side it curves away from
// 0: no zeros (exp(x)-x, x-ln(x): giac's search for one took 7 s on the calculator)
static NOINL bool never0(const gen & u){
  const vecteur k=lvarx(u,X);
  if (k.size()!=2 || (k[0]!=X && k[1]!=X)) return false;
  const gen & T=k[k[0]==X];
  const bool ex=T.is_symb_of_sommet(at_exp);
  if (!ex && !T.is_symb_of_sommet(at_ln)) return false;
  gen al,be,b,c;
  const gen r=ev(subst(u,T,0,false,CTX)),a=ratnormal(subst(u,T,1,false,CTX)-r,CTX);
  double A,B,C,L,E;
  if (!israt(a) || !is_linear_wrt(T._SYMBptr->feuille,X,al,be,CTX) || !is_linear_wrt(r,X,b,c,CTX) || !is_zero(ratnormal(u-a*T-r,CTX))) return false;
  if (!real(a,A) || !real(al,L) || !real(be,E) || !real(b,B) || !real(c,C) || L==0 || B==0) return false;
  const double q=ex?-B/(A*L):-A*L/B; // T or its argument there
  if (!(q>0)) return false;
  const gen l=evalf(symbolic(at_ln,gen(q)),1,CTX);
  double y;
  if (!real(l,y)) return false;
  const double x=((ex?y:q)-E)/L,z=(ex?A*q:A*y)+B*x+C,m=1e-3*(1+mag(A*q)+mag(B*x)+mag(C));
  return ex==(A>0)?z>m:z<-m;
}
// x itself (or a root of it) and a ln, exp, atan... of x in u, not on a window: no exact zero (in 1,660 such
// equations giac's solve gave decimals, nothing or an error, in 5 to 20 s on the calculator): edgeroots finds them
static NOINL bool noexact(const gen & u){
  if (win_) return false;
  const vecteur k=lvarx(u,X);
  bool bare=false,fn=false,ar=false,lg=false; // (ln and atan together, an antiderivative's: over a minute)
  EACH(it,k){ if (*it==X || isroot(*it)) bare=true; else fn=true; if (it->is_symb_of_sommet(at_atan)) ar=true; if (it->is_symb_of_sommet(at_ln)) lg=true; }
  return (bare && fn) || (ar && lg);
}
// the real zeros of u (in the window), into v
static NOINL void solve0(const gen & u,pts & v);
// a factor's
static NOINL void fzeros(const gen & g0,pts & v){
  gen g=g0.is_symb_of_sommet(at_pow)?g0._SYMBptr->feuille[0]:g0;
  unneg(g);
  if (g.is_symb_of_sommet(at_abs)) g=gen(g._SYMBptr->feuille);
  if (stop() || !dep(g) || g.is_symb_of_sommet(at_exp) || known(g,v)) return; // (exp: never 0)
  pts z;
  if (!simple0(g,z)){ if (win_ && (mixed(g) || kinds(g)>1)) numroots(turn_?notan(g):g,z); 
#ifdef __arm__
    else if (manyroots(g)){ edgeroots(g,z); sharpen(g,z); }
#endif
    else if (!noexact(g) && !never0(g)) solve0(g,z); }
#ifdef __arm__
  if (!win_){ bool dec=false; for (unsigned i=0;i<z.size();++i) dec=dec || z[i].v.type==_DOUBLE_; if (dec) sharpen(g,z); }
#endif
  if (ends_ && !win_){ // (x*asin(x): giac's solve finds nothing for its derivative)
    const vecteur k=rlvarx(g,X);
    bool fn=false;
    EACH(it,k) if (*it!=X && !isroot(*it)) fn=true;
    if (fn){
      pts w;
      numroots(g,w);
      if (w.size() && near(w.back().d,hi_)) w.pop_back(); // (the domain's ends: known, not zeros inside)
      if (w.size() && near(w[0].d,lo_)) w.erase(w.begin());
      if (w.size()>z.size()) z.swap(w);
    }
  }
  if (!win_){
    const vecteur k=lvarx(g,X);
    bool fn=false;
    EACH(it,k) if (*it!=X && !isroot(*it)) fn=true;
    if (fn && k.size()>1 && !never0(g)) edgeroots(g,z);
  }
  if (win_ && bent(g,hi_)>0){ // (sin(x^2): solve0 leaves out the solutions that are not evenly spaced)
    pts w;
    numroots(g,w);
    if (w.size()>z.size()) z.swap(w);
  }
  keep(g,z,v);
}
static NOINL void zeros(const gen & u0,pts & v){
  if (ispw(u0)){
    const pieces P(u0);
    for (unsigned i=0;i<P.e.size();++i){
      if (is_undef(P.e[i]) || !dep(P.e[i])) continue;
      pts z;
      zeros(P.e[i],z);
      for (unsigned j=0;j<z.size();++j) { const gen e=piece(u0,z[j].v,0); double y; if (is_undef(e)?real(at(u0,z[j].v),y) && mag(y)<=TOL:e==P.e[i]) add(v,z[j].v,z[j].d); }
    }
    return;
  }
  gen u=u0;
  while (u.is_symb_of_sommet(at_neg) || (u.is_symb_of_sommet(at_pow) && u._SYMBptr->feuille[1].type==_INT_ && u._SYMBptr->feuille[1].val>0))
    u=gen(u.is_symb_of_sommet(at_neg)?u._SYMBptr->feuille:u._SYMBptr->feuille[0]);
  if (stop() || !dep(u) || known(u,v) || (!win_ && never0(u))) return; // (x+exp(-x), before it is a fraction)

  // each factor of the numerator on its own: -cos(x)(2 sin(x)+1) solved in 4 ms on the PC, 20 ms
  // expanded; exactly, unless mixed on a window
  gen n=_numer(ratnormal(u,CTX),CTX), fa=_factor(n,CTX);
  unneg(fa);
  vecteur fs;
  if (fa.is_symb_of_sommet(at_prod) && fa._SYMBptr->feuille.type==_VECT) fs=*fa._SYMBptr->feuille._VECTptr;
  else fs.push_back(fa);
  pts z;
  EACH(it,fs) fzeros(*it,z);
  if (fs.size()==1 && fs[0]==u) for (unsigned j=0;j<z.size();++j) add(v,z[j].v,z[j].d); // (kept already)
  else keep(u,z,v);
}
// g a product of factors and of inverses (a derivative factored for the report): the factors of its
// numerator into fs; false if one is a fraction itself, or has a root
static NOINL bool numfactors(const gen & g,vecteur & fs){
  if (!dep(g) || g.is_symb_of_sommet(at_inv)) return true;
  const gen & a=g._SYMBptr->feuille;
  if (g.is_symb_of_sommet(at_neg)) return numfactors(a,fs);
  if (g.is_symb_of_sommet(at_prod) && a.type==_VECT){ EACH(it,*a._VECTptr) if (!numfactors(*it,fs)) return false; return true; }
  if (g.is_symb_of_sommet(at_pow) && a[1].type==_INT_) return a[1].val<0 || numfactors(a[0],fs);
  vecteur k=rlvarx(g,X);
  EACH(it,k) if (*it!=X && !istrig(*it) && !it->is_symb_of_sommet(at_exp) && !it->is_symb_of_sommet(at_ln)) return false;
  if (lop(g,at_inv).size()) return false;
  fs.push_back(g);
  return true;
}
static NOINL void solve0(const gen & u,pts & v){
  gen s=TIMED("solve",_solve(makesequence(symbolic(at_equal,makesequence(u,0)),X),CTX));
#ifdef HOSTGIAC
  if (getenv("ANDBG")) fprintf(stderr,"     solve %s -> %s\n",u.print(CTX).c_str(),s.print(CTX).c_str());
#endif
  if (s.type!=_VECT) return;
  EACH(it,*s._VECTptr){
    double d;
    vecteur ids=lidnt(*it);
    gen n=0; // a family's integer (all trig solutions: n_0)
    EACH(jt,ids) if (evalf(*jt,1,CTX).type!=_DOUBLE_) n=*jt;
    if (is_zero(n)){ if (real(*it,d) && inwin(d)){ gen p=*it; tozero(u,p,d); add(v,p,d); } continue; }
    double d0,d1;
    if (!win_ || !real(subst(*it,n,0,false,CTX),d0) || !real(subst(*it,n,1,false,CTX),d1) || near(d0,d1)) continue;
    const double st=d1-d0;
    int k0=(int)((lo_-d0)/st)-1,k1=(int)((hi_-d0)/st)+1;
    if (k0>k1){ int t=k0; k0=k1-2; k1=t+2; } // (the 1s were for a positive step: tan(pi/2-x)+2 lost its outer zeros)
    for (int k=k0;k<=k1 && k-k0<40;++k){
      gen r=ratnormal(subst(*it,n,k,false,CTX),CTX); // 3*pi/2, not (2*pi+pi)/2
      if (real(r,d) && inwin(d)) add(v,r,d);
    }
  }
}
// the expressions whose zeros can be edges of g's domain: denominators, the radicands of even
// roots, the arguments of logarithms, of asin and acos (minus and plus 1), of tan (its cos)
static NOINL void guards(const gen & g,vecteur & u){
  if (g.type==_VECT){ EACH(it,*g._VECTptr) guards(*it,u); return; }
  if (g.type!=_SYMB || !dep(g)) return;
  const gen & a=g._SYMBptr->feuille;
  guards(a,u);
  const unary_function_ptr & s=g._SYMBptr->sommet;
  if (s==at_inv || s==at_ln || s==at_log10 || s==at_sqrt) u.push_back(a);
  else if (s==at_pow && a.type==_VECT && a._VECTptr->size()==2){
    const gen & b=a[0], & e=a[1];
    if (dep(e) || is_strictly_positive(-e,CTX) || (e.type==_FRAC && e._FRACptr->den.type==_INT_ && !(e._FRACptr->den.val&1))) u.push_back(b);
  }
  else if (s==at_asin || s==at_acos){ u.push_back(a-1); u.push_back(a+1); }
  else if (s==at_tan) u.push_back(symbolic(at_cos,a));
}
static NOINL void edges(const gen & g,pts & v){
  if (ispw(g)){ // the joins, and each piece's own
    const pieces P(g);
    for (unsigned i=0;i<P.e.size();++i){
      double a,b;
      const bool l=real(P.lo[i],a),h=real(P.hi[i],b);
      if (l) add(v,P.lo[i],a);
      if (h) add(v,P.hi[i],b);
      if (is_undef(P.e[i])) continue;
      pts z;
      edges(P.e[i],z);
      for (unsigned j=0;j<z.size();++j) if ((!l || z[j].d>a-TOL) && (!h || z[j].d<b+TOL)) add(v,z[j].v,z[j].d);
    }
    return;
  }
  vecteur u;
  guards(g,u);
  EACH(it,u) zeros(*it,v);
}

// ---------------------------------------------------------------- the line cut at points
// Interval j of v: between v[j-1] and v[j] (j = 0: from the left end, v.size(): to the right end)
static NOINL double test(const pts & v,int j){
  const int n=v.size();
  if (win_){
    const double a=j?v[j-1].d:lo_,b=j<n?v[j].d:hi_;
    return a+(b-a)*0.47;
  }
  if (!n) return 0.37;
  if (!j) return v[0].d-1.13-mag(v[0].d)/2; // (not -1: ln(-1)^2 is real)
  if (j==n) return v[n-1].d+1+mag(v[n-1].d)/2;
  return v[j-1].d+(v[j].d-v[j-1].d)*0.47;
}
static bool empty_iv(const pts & v,int j){ // a window's end on a point: nothing between
  const int n=v.size();
  return win_ && ((!j && n && v[0].d<=lo_+TOL) || (j==n && n && v[n-1].d>=hi_-TOL));
}
// the sign of g on each interval (2: f undefined there); defined at the points (dp)
static NOINL void chart(const gen & g,const pts & v,std::vector<signed char> & s,std::vector<char> * dp=0){
  s.clear();
  const double e=lop(*f_,at_abs).size()?TOL*0.01:0; // (the slopes of |x-1|+|x+1| cancel up to rounding)
  for (int j=0;j<=(int)v.size() && !stop();++j){
    double t=test(v,j),y;
    signed char c=2;
    if (!empty_iv(v,j) && realat(*f_,t,y)) c=realat(g,t,y)?(y>e?1:y<-e?-1:0):2;
    s.push_back(c);
  }
  if (dp){ dp->clear(); for (unsigned i=0;i<v.size();++i) dp->push_back(defat(*f_,v[i].v)); }
}

// the sign just left (side -1) or right (1) of point i: a period's window wraps around; 2: none
static NOINL signed char beside(const pts & v,const std::vector<signed char> & s,int i,int side){
  const int k=v.size();
  int j=side<0?i:i+1;
  if (!empty_iv(v,j)) return s[j];
  if (!per_) return 2;
  j=side<0?k:0;
  if (empty_iv(v,j)) j+=side<0?-1:1;
  return j>=0 && j<=k?s[j]:2;
}

// g has a power whose root is odd and 5 or more (x^1.2 is x^(6/5)): giac's limit at -inf of a root
// of such a power never ends (sqrt(x^(6/5)+1)), so that side is not asked (DeltaCE)
static NOINL bool root5(const gen & g){
  if (g.type==_VECT){ for (unsigned i=0;i<g._VECTptr->size();++i) if (root5((*g._VECTptr)[i])) return true; return false; }
  if (g.type!=_SYMB) return false;
  const gen & f=g._SYMBptr->feuille;
  if (g._SYMBptr->sommet==at_pow && f.type==_VECT && f._VECTptr->size()==2){
    const gen e=exact(f._VECTptr->back(),CTX);
    if (e.type==_FRAC && e._FRACptr->den.type==_INT_ && e._FRACptr->den.val>=5 && e._FRACptr->den.val%2) return true;
  }
  return root5(f);
}
// d is inside the domain (defined on both sides): B, sd its edges and chart
static NOINL bool interior(const pts & B,const std::vector<signed char> & sd,double d){
  unsigned j=0;
  while (j<B.size() && B[j].d<d && !near(B[j].d,d)) ++j;
  if (j<B.size() && near(B[j].d,d)) return beside(B,sd,j,-1)!=2 && beside(B,sd,j,1)!=2;
  return sd[j]!=2;
}

// d, not one of the edges B, is in a gap of the domain (0 for x/sqrt(x^2-4): 0/(2i) is 0 to giac)
static NOINL bool in_gap(const pts & B,const std::vector<signed char> & sd,double d){
  unsigned j=0;
  while (j<B.size() && B[j].d<d && !near(B[j].d,d)) ++j;
  return !(j<B.size() && near(B[j].d,d)) && sd[j]==2;
}

// the q of g's roots of x itself (x^(1/3), surd(x,3), 1/sqrt(x)); 0 if it has others or two of them
static NOINL int rootdeg(const gen & g,int q){
  if (g.type==_VECT){ for (unsigned i=0;i<g._VECTptr->size() && q;++i) q=rootdeg((*g._VECTptr)[i],q); return q; }
  if (g.type!=_SYMB || !dep(g)) return q;
  const gen & a=g._SYMBptr->feuille;
  if (!isroot(g)) return rootdeg(a,q);
  if (g.is_symb_of_sommet(at_sqrt) || a[0]!=X) return 0;
  const gen n=a[1].type==_FRAC?a[1]._FRACptr->den:a[1];
  return n.type==_INT_ && n.val<8 && (q==1 || q==n.val)?n.val:0;
}
// g with x = t^q (t written x)
static NOINL gen intpow(const gen & g,int q){
  if (g.type==_VECT){ vecteur v=*g._VECTptr; for (unsigned i=0;i<v.size();++i) v[i]=intpow(v[i],q); return gen(v,g.subtype); }
  if (g==X) return symb_pow(X,q);
  if (g.type!=_SYMB) return g;
  if (isroot(g)) return dep(g)?symb_pow(X,g._SYMBptr->feuille[1].type==_FRAC?g._SYMBptr->feuille[1]._FRACptr->num:gen(1)):g;
  return symbolic(g._SYMBptr->sommet,intpow(g._SYMBptr->feuille,q));
}

// f changes its sign right around d and grows away from it (at a pole it shrinks): a zero so close to a pole that rounding
// alone gives f a large value, and defat takes it for the pole
static NOINL bool steep(const gen & f,double d){
#ifdef TICE
  const double e=1.2e-7*mag(d); // (the next float)
#else
  const double e=1e-12*mag(d);
#endif
  double a,b,a2,b2;
  return realat(f,d-e,a) && realat(f,d+e,b) && (a<0)!=(b<0) && realat(f,d-2*e,a2) && realat(f,d+2*e,b2) && mag(a2)>mag(a) && mag(b2)>mag(b);
}
// ---------------------------------------------------------------- the report
void (*analyze_first)(const std::vector<an_line> &);
static NOINL void line(int kind,const char * text,const std::string & m,int sep=AN_COMMA){
  if (kind==AN_SECTION && analyze_first && out_->size()){
    void (* const f)(const std::vector<an_line> &)=analyze_first;
    analyze_first=0;
    f(*out_);
  }
  an_line l; l.kind=kind; l.sep=sep; l.text=text; l.math=m;
  out_->push_back(l);
}
// a line with no math (a section's title: DOMAIN, or a row of text only: None)
static NOINL void lone(int kind,const char * text){ line(kind,text,std::string()); }
// a row of the report, "none" when its list m is empty (x-intercepts: none)
static NOINL void rown(const char * text,const std::string & m,int sep=AN_COMMA){ line(AN_ROW,text,m.empty()?std::string("\1none"):m,sep); }
static NOINL void item(std::string & m,const std::string & s){ if (!m.empty()) m+='\n'; m+=s; }
static NOINL std::string P(const gen & g){ return ispw(g)?cases_text(g):g.print(CTX); }
// odd roots as real roots (the textbooks' cube root of -8 is -2; giac's x^(1/3) is complex there)
static NOINL gen realroots(const gen & g){
  if (g.type==_VECT){ vecteur v=*g._VECTptr; for (unsigned i=0;i<v.size();++i) v[i]=realroots(v[i]); return gen(v,g.subtype); }
  if (g.type!=_SYMB) return g;
  gen a=realroots(g._SYMBptr->feuille);
  if (g.is_symb_of_sommet(at_pow) && a.type==_VECT && a._VECTptr->size()==2 && a[1].type==_FRAC){
    const gen & e=a[1], & q=e._FRACptr->den;
    if (q.type==_INT_ && (q.val&1) && q.val>1 && dep(a[0])){
      gen r=symbolic(at_surd,makesequence(a[0],q));
      return is_one(e._FRACptr->num)?r:symbolic(at_pow,makesequence(r,e._FRACptr->num));
    }
  }
  return symbolic(g._SYMBptr->sommet,a);
}
// exact when short: (normal over radicals: 3 sqrt(3), not sqrt(3)^3), else a decimal
// g with what is under its roots simplified: sqrt(9-(3 sqrt(2)/2)^2) is sqrt(9/2); nested: a root stays
// inside a root (f at (-21+8 sqrt(3))/3 for sqrt(x+3)/(x-1): 63 s on the calculator, for a fourth root
// of 3445288307712)
static NOINL gen unnest(const gen & g,bool & nested){
  if (g.type==_VECT){ vecteur v=*g._VECTptr; for (unsigned i=0;i<v.size();++i) v[i]=unnest(v[i],nested); return gen(v,g.subtype); }
  if (g.type!=_SYMB) return g;
  gen a=g._SYMBptr->feuille;
  if (isroot(g)){
    const bool sq=g.is_symb_of_sommet(at_sqrt);
    gen b=sq?a:a[0];
    if (!hasroot(b)) return g;
    b=recursive_normal(ratnormal(b,CTX),CTX);
    if (hasroot(b)) nested=true;
    if (b.type==_FRAC && (sq || a[1].type==_FRAC) && (sq || a[1]._FRACptr->den==2) && is_strictly_positive(b,CTX)) // sqrt(4/3): sqrt(12)/3
      return symbolic(at_prod,makesequence(symb_pow(b._FRACptr->num*b._FRACptr->den,sq?gen(plus_one_half):a[1]),symb_inv(symb_pow(b._FRACptr->den,sq?gen(1):a[1]._FRACptr->num))));
    a=sq?b:gen(makevecteur(b,a[1]),a.subtype);
  }
  else a=unnest(a,nested);
  return symbolic(g._SYMBptr->sommet,a);
}
// dec false: a derivative, never in decimals
static NOINL gen nice(const gen & g0,bool dec){
  if (g0.type==_FRAC && is_strictly_positive(-g0._FRACptr->den,CTX)) return (-g0._FRACptr->num)/(-g0._FRACptr->den); // -1/4, not 1/-4
  if (israt(g0)) return g0;
  gen g=g0;
  if (dec && hasroot(g)){
    bool nested=false;
    g=ev(unnest(g,nested));
    if (nested) return evalf(g,1,CTX);
  }
  gen r=TIMED("ratnormal",ratnormal(g,CTX));
  if (taille(r,80)<60 && (dec || rlvarx(r,X).size()>1)){ gen n=TIMED("recursive_normal",recursive_normal(r,CTX)); if (taille(n,80)<=taille(r,80)) r=n; } // 3/4, not 9/(3+9); exp(-1/2)
  if (dec && taille(r,80)>60) r=evalf(r,1,CTX);
  return r;
}
// the arguments of sin, cos and tan linear in x as typed: cos(2x+pi/6), not cos((pi+12x)/6)
static NOINL gen linargs(const gen & g){
  if (g.type==_VECT){ vecteur v=*g._VECTptr; for (unsigned i=0;i<v.size();++i) v[i]=linargs(v[i]); return gen(v,g.subtype); }
  if (g.type!=_SYMB) return g;
  gen a=linargs(g._SYMBptr->feuille),m,b;
  if (istrig(g) && is_linear_wrt(a,X,m,b,CTX) && !is_zero(b)) a=ratnormal(m,CTX)*X+ratnormal(b,CTX);
  return symbolic(g._SYMBptr->sommet,a);
}
static NOINL std::string point(const gen & a,const gen & b){
  std::string s="(";
  s+=P(backx(a)); s+=","; s+=P(backv(nice(b))); s+=")";
  return s;
}
// "x<op>b" (x!=2: the variable, an operator, a point)
static NOINL std::string xop(const char * op,const gen & b){ std::string s=P(X); s+=op; s+=P(backx(b)); return s; }
// "y=" and g shown as nice (y=3/4)
static NOINL std::string yeq(const gen & g){ std::string s="y="; s+=P(backv(nice(g))); return s; }
// the points a periodic function repeats: a + k*period
static NOINL std::string family(const char * op,const gen & a){
  std::string s=P(X); s+=op;
  if (!is_zero(a)){ s+=P(backx(a)); s+="+"; }
  s+="k*"; s+=P(backx(*per_));
  return s;
}
// the intervals where the chart s has sign c, merged across the points in the domain (dp): as
// intervals ("(-oo,-1)", "(-1,1)"), with the ends in the domain (closed) for the domain itself
static NOINL std::string runs(const pts & v,const std::vector<signed char> & s,const std::vector<char> & dp,int c,bool closed,int & n){
  std::string m;
  n=0;
  const int k=v.size();
  for (int j=0;j<=k;){
    if (s[j]!=c){ ++j; continue; }
    int e=j;
    while (e<k && dp[e] && (s[e+1]==c || empty_iv(v,e+1))) ++e;
    const bool left=j || win_, right=e<k || win_;
    const gen & a=j?v[j-1].v:*wlo_, & b=e<k?v[e].v:*whi_;
    const bool ca=closed && (j?dp[j-1]:win_ && defat(*f_,a)), cb=closed && (e<k?dp[e]:win_ && defat(*f_,b));
    item(m,interval_of(left?P(backx(a)):std::string("-oo"),right?P(backx(b)):std::string("oo"),ca,cb)); ++n;
    j=e+1;
  }
  return m;
}

// the period of f (0: none), checked at test points; trig: f has sin, cos or tan of x
static NOINL gen period(const gen & f,bool & trig){
  vecteur ts=lop(f,at_sin), c=lop(f,at_cos), t=lop(f,at_tan);
  ts.insert(ts.end(),c.begin(),c.end());
  const unsigned nst=ts.size();
  ts.insert(ts.end(),t.begin(),t.end());
  trig=false;
  gen num=0,den=1; // the period over pi: the lcm of the arguments' periods
  for (unsigned i=0;i<ts.size();++i){
    const gen & a=ts[i]._SYMBptr->feuille;
    if (!dep(a)) continue;
    trig=true;
    gen k=ev(derive(a,X,CTX));
    if ((k.type!=_INT_ && k.type!=_FRAC) || is_zero(k)) return 0; // (a constant slope: linear, sin(2x+pi/6) too)
    gen r=ev(gen(i<nst?2:1)/abs(k,CTX)); // over pi
    gen rn=r.type==_FRAC?r._FRACptr->num:r, rd=r.type==_FRAC?r._FRACptr->den:gen(1);
    if (is_zero(num)){ num=rn; den=rd; } else { num=lcm(num,rn); den=gcd(den,rd); } // (DeltaCE: den from the first, sin(3x) had 2 pi)
  }
  if (!trig) return 0;
  gen p=ev(num*cst_pi/den);
  for (int h=0;h<3;++h){ // the smallest: sin(x)^2 repeats every pi
    gen q=h?ratnormal(p/2,CTX):p;
    static const double ts_[]={0.37,1.29,-2.13,2.9};
    bool same=true;
    for (int i=0;i<4 && same;++i){
      double a,b,x0=ts_[i],xp;
      if (!real(q,xp)) return 0;
      const bool da=realat(f,x0,a);
      same=da==realat(f,x0+xp,b) && (!da || mag(a-b)<=100*TOL*(1+mag(a))); // (sqrt(sin(x)): a gap on one side)
    }
    if (!same){ if (!h) return 0; break; }
    p=q;
  }
  return p;
}

// giac's settings the analysis changes: the solutions of trig equations (a window: all of them, listed,
// else the families), sqrt in factor, and the log of solve's notes; env() sets them, back() restores
struct Env { bool ats,ws,rad; stdostream * log; };
static NOINL void env(Env & e,bool all){
  e.rad=angle_radian(CTX); deg_=!e.rad;
  angle_radian(true,CTX); // (the window, the periods and the zeros are multiples of pi)
  e.ats=all_trig_sol(CTX); e.ws=withsqrt(CTX); e.log=logptr(CTX);
  logptr(0,CTX); // (solve's notes, "Unable to isolate x...", went to the history)
  all_trig_sol(all,CTX);
  withsqrt(false,CTX); // factor: x^2-4x+1, not (x+sqrt(3)-2)(x-sqrt(3)-2)
}
static NOINL void back(const Env & e){ dom_=0; all_trig_sol(e.ats,CTX); withsqrt(e.ws,CTX); angle_radian(e.rad,CTX); logptr(e.log,CTX); }

// ---------------------------------------------------------------- the work
// What the report found is kept, and the work written from it when it is asked for: writing it with the report made
// every analysis 0.3 to 4.6 s longer on the calculator.
struct an_ord { gen dx,sh,d; vecteur fs; pts C,Q; std::vector<signed char> s; std::vector<char> qp; std::vector<signed char> tn; }; // the derivative before it
// was factored, as shown, as studied; its factors, its zeros in the domain, all the points, its signs between them; tn: at each 1 a max, -1 a min, 2 the bend changes
struct an_kept {
  gen f,fe,x,un,wlo,whi,per; bool turn,win,ends,rat,pw; double lo,hi; // fe: f as shown; rat: a quotient of polynomials
  pts B,Z; std::vector<signed char> sd; std::vector<char> dp; an_line dom; // the domain's edges, its chart, its line; f's zeros
  bool vx;                              // a quadratic with an x term: its square can be completed
  signed char sym;                      // 1 even, 2 odd, 3 neither, 4 the domain on one side only, 0 not asked
  gen N; vecteur cn,cd; int q;          // rat: its numerator; the coefficients at infinity, in x^(1/q)
  vecteur L;                            // at each of B its limits from the left and right (undef: none, or not asked)
  gen inf[2],M[2],C[2];                 // at -oo and oo the limit, a slant line's slope and constant
  std::vector<an_line> far;             // the report's horizontal and slant lines
  an_ord o[2]; int n;                   // n: derivatives done
};
static an_kept * kept_;
// |x-1|+|x+2|: its pieces, without the bars (their derivative as one fraction had false zeros); g: another kind
static NOINL gen bars_apart(const gen & g){
  vecteur as=lop(g,at_abs),c;
  pts B;
  for (iterateur it=as.begin();it!=as.end();){ if (dep(*it)) ++it; else it=as.erase(it); }
  if (as.size()<2 || as.size()>4) return g;
  EACH(it,as){
    gen a,b;
    double d;
    if (!is_linear_wrt(it->_SYMBptr->feuille,X,a,b,CTX) || !israt(a) || !israt(b) || is_zero(a)) return g;
    const gen p=-b/a;
    if (real(p,d)) add(B,p,d);
  }
  for (unsigned i=0;i<=B.size();++i){
    double y;
    gen h=g;
    EACH(it,as) h=subst(h,*it,realat(it->_SYMBptr->feuille,test(B,i),y) && y<0?gen(-it->_SYMBptr->feuille):it->_SYMBptr->feuille,false,CTX);
    if (i<B.size()) c.push_back(symbolic(at_inferieur_strict,makesequence(X,B[i].v)));
    c.push_back(ratnormal(h,CTX));
  }
  return symbolic(at_piecewise,gen(c,_SEQ__VECT));
}
void analyze_forget(){ delete kept_; kept_=0; }
static NOINL void wsome(const char * text,const std::string & m){ if (!m.empty()) line(AN_ROW,text,m); } // (its items, if any)
static NOINL void wtext(const char * text){ if (text) line(AN_ROW,text,std::string()); } // a sentence
static NOINL void wstep(const char * text){ line(AN_SECTION,text,std::string()); }
// a number to try between Q's points j-1 and j, in the x shown (u: what it is multiplied by to be X): 0, a whole number, a short decimal
static NOINL double trial(const pts & v,int j,double u){
  const int n=v.size();
  const bool l=j || win_,r=j<n || win_;
  if (!l && !r) return 0;
  double a=(j?v[j-1].d:lo_)/u,b=(j<n?v[j].d:hi_)/u;
  if (!l) return b>TOL?0:ceil(b-0.01)-1;
  if (!r) return a<-TOL?0:floor(a+0.01)+1;
  const double g=(b-a)/10,m=(a+b)/2;
  a+=g; b-=g;
  if (a<0 && b>0) return 0;
  for (double k=1;k<1500;k*=k==2?2.5:2){ const double t=floor(m*k+0.5)/k; if (t>a && t<b) return t; } // (1, 1/2, 1/5, 1/10...)
  return m;
}
static NOINL gen short3(double y){ // whole, or three digits
  const double r=floor(y+0.5);
  if (mag(y)<1e6 && mag(y-r)<=10*TOL*mag(y)) return int(r);
  double p=1,z=mag(y);
  while (z*p<100 && p<1e30) p*=10;
  while (z*p>=1000 && p>1e-12) p/=10;
  return floor(y*p+0.5)/p;
}
static NOINL std::string verdict(int o,int c){ return !c?"\1constant":o==1?c>0?"\1increasing":"\1decreasing":c>0?"\1concave up":"\1concave down"; }
static NOINL std::string valueat(const gen & a,const gen & b){ std::string s="f("; s+=P(backx(a)); s+=")="; s+=P(backv(nice(b))); return s; }
// g's numerator, its factors left as they are; den: it has a denominator
static NOINL gen numer_of(const gen & g,bool & den){
  if (g.type!=_SYMB) return g.type==_FRAC?g._FRACptr->num:g;
  const gen & a=g._SYMBptr->feuille;
  if (g.is_symb_of_sommet(at_neg)) return -numer_of(a,den);
  if (g.is_symb_of_sommet(at_inv) || (g.is_symb_of_sommet(at_pow) && is_strictly_positive(-a[1],CTX))){ den=den || dep(a); return dep(a)?gen(1):g; }
  if (g.is_symb_of_sommet(at_division)){ const bool x=dep(a[1]); den=den || x; return x?numer_of(a[0],den):g; }
  if (!g.is_symb_of_sommet(at_prod) || a.type!=_VECT) return g;
  gen r=1;
  EACH(it,*a._VECTptr) r=r*numer_of(*it,den);
  return r;
}
// g with b in the place of x, nothing worked out: 0^2-3*0+5
static NOINL gen put_in(const gen & g,const gen & b){
  if (g.type==_VECT){ vecteur v=*g._VECTptr; for (unsigned i=0;i<v.size();++i) v[i]=put_in(v[i],b); return gen(v,g.subtype); }
  if (g==X) return b;
  return g.type==_SYMB?gen(symbolic(g._SYMBptr->sommet,put_in(g._SYMBptr->feuille,b))):g;
}
// put_in's text: a negative number after * or / in parentheses, 3*(-1)
static NOINL std::string put_text(const gen & g,const gen & b){
  std::string s=P(put_in(linargs(g),b));
  for (unsigned i=0;i+2<s.size();++i) if ((s[i]=='*' || s[i]=='/') && s[i+1]=='-'){
    unsigned e=i+2;
    while (e<s.size() && ((s[e]>='0' && s[e]<='9') || s[e]=='.')) ++e;
    if (e==i+2) continue;
    s.insert(e,")"); s.insert(i+1,"(");
  }
  return s;
}
// How the steps (steps.cc) work p out, a section for each: at most cap of them, else nothing. Their check of the result is left out
static NOINL bool explain(const gen & p,unsigned cap){
  if (deg_ || turn_ || stop()) return false;
  std::vector<step_t> v;
  steps_method=0;
  const bool ok=steps_of(p,v,CTX);
  if (!ok || stop()) return false;
  unsigned n=0;
  for (unsigned i=0;i<v.size();++i){
    const char * t=steps_title(v[i]);
    if (!strncmp(t,"Check",5) || !strncmp(t,"Complex",7)){ v.resize(i); break; } // (a graph: real solutions only)
    n+=*t!=0;
  }
  if (!n || n>cap) return false;
  for (unsigned i=0;i<v.size();++i){
    const char * t=steps_title(v[i]);
    if (*t){
      line(AN_SECTION,0,t);
      const char * f=steps_formula(v[i]);
      if (f) line(AN_EQ,"r",f); // (the rule: gray, as over a step)
    }
    line(AN_EQ,"",steps_math(v[i],CTX).print(CTX));
  }
  return true;
}
static NOINL bool factored(const gen & g,gen & fa); // (below)
static NOINL gen solve_of(const gen & c){ return symbolic(at_solve,makesequence(c,X)); }
// each factor of a product that is 0 solved: x-3=0, x=3 in one section, the others by the steps
static NOINL void solve_factors(const vecteur & fs){
  bool any=false;
  gen m,b;
  EACH(it,fs) if (is_linear_wrt(*it,X,m,b,CTX) && !is_zero(m) && !(is_zero(b) && is_one(m))){
    if (!any) wstep(fs.size()>1?"Solve each factor":"Solve it");
    any=true;
    line(AN_ROW,"",P(linargs(*it))+"=0\n\1 so \n"+xop("=",ratnormal(-b/m,CTX)),AN_SPACE);
  }
  EACH(it,fs){
    if (it->is_symb_of_sommet(at_exp)){ wstep("The factor with e"); line(AN_ROW,"",P(linargs(*it))+">0"); wtext("A power of e is never 0"); }
    else if (!(is_linear_wrt(*it,X,m,b,CTX))) explain(solve_of(symb_equal(*it,0)),6);
  }
}
// a line of the work from a pattern: %0 %1 for a and b (one function: strings put together at each place took 3 KB)
static NOINL void eqline(const char * f,const gen & a,const gen & b){
  std::string s;
  for (;*f;++f) if (*f=='%') s+=P(linargs(*++f=='0'?a:b)); else s+=*f;
  line(AN_EQ,"",s);
}
// a factor A sin(ax+b)+B (cos, tan) that is 0: the sine, its angle, then x
static NOINL void solve_trig(const gen & N,const vecteur & kept){
  vecteur fs;
  if (kept.size()>1) fs=kept;
  else if (!numfactors(N,fs)) fs=vecteur(1,N); // (pi/3 is a fraction to it)
  bool any=false;
  const gen z(identificateur("z"));
  gen m,b,A,B;
  EACH(it,fs){
    static const unary_function_ptr * const tf[]={at_sin,at_cos,at_tan};
    int nt=0,c=0; gen t;
    for (int i=0;i<3;++i){ const vecteur k=lop(*it,tf[i]); EACH(jt,k) if (dep(*jt)){ ++nt; t=*jt; c=i; } }
    if (nt!=1) continue;
    const gen g=subst(*it,t,z,false,CTX),u=t._SYMBptr->feuille;
    if (dep(g) || !is_linear_wrt(g,z,A,B,CTX) || is_zero(A) || !is_linear_wrt(u,X,m,b,CTX) || is_zero(m)) continue;
    const gen r=ratnormal(-B/A,CTX);
    double d;
    if (!real(r,d)) continue;
    if (!any) wstep("Solve for the angle");
    any=true;
    eqline("%0=%1",t,r);
    if (c<2 && mag(d)>1+TOL){ wtext("Outside -1 to 1: no solution"); continue; }
    if (is_zero(r)){
      static const char * const at0[]={"sin is 0 at 0, then every pi","cos is 0 at pi/2, then every pi","tan is 0 at 0, then every pi"};
      wtext(at0[c]);
      eqline(c==1?"%0=pi/2+k*pi":"%0=k*pi",u,u);
      if (u==X) continue;
      const gen x0=ratnormal(((c==1?gen(cst_pi/2):gen(0))-b)/m,CTX);
      eqline(is_zero(x0)?"x=k*%1":"x=%0+k*%1",x0,ratnormal(abs(cst_pi/m,CTX),CTX));
      continue;
    }
    static const unary_function_ptr * const af[]={at_asin,at_acos,at_atan};
    const gen a=ev(symbolic(af[c],r));
    eqline(c==2?"%0=%1+k*pi":"%0=%1+2*k*pi",u,a);
    if (c<2 && mag(mag(d)-1)>TOL){
      wtext(c?"or, as cos is even,":"or, as sin(pi-t) = sin(t),");
      eqline("%0=%1+2*k*pi",u,c?gen(-a):ratnormal(cst_pi-a,CTX));
    }
  }
}
// name(t) = g with t put in = y
static NOINL void put_line(const char * name,const gen & g,const gen & t,const std::string & y){
  std::string s=name; s+="("; s+=P(t); s+=")=";
  if (taille(g,40)<40) s+=put_text(g,t)+"=";
  line(AN_EQ,"",s+y);
}
static NOINL void in_window(){ // the x looked at
  std::string v=P(backx(*wlo_)); v+="<="; v+=P(X); v+="<="; v+=P(backx(*whi_));
  line(AN_ROW,per_?"In a period":"Looked at",v);
}
static NOINL bool plain_x(){ return !deg_ && !turn_; }
static NOINL int letters(const std::string & s){ int n=0; for (unsigned i=0;i<s.size();++i) if (s[i]!='+') n+=s[i]; return n; } // (4-x^2 and -x^2+4: the same)
// "x<0": where the piece i holds
static NOINL std::string where(const pieces & Q,int i){
  const gen & a=Q.lo[i],& b=Q.hi[i];
  double y;
  const bool l=real(a,y),h=real(b,y),la=is_one(Q.in[2*i]),hb=is_one(Q.in[2*i+1]);
  if (l && h) return P(a)+(la?"<=":"<")+P(X)+(hb?"<=":"<")+P(b);
  return h?xop(hb?"<=":"<",b):l?xop(la?">=":">",a):std::string("\1every x");
}
// a piecewise g = 0, piece by piece: the zeros that are on the piece, and those that are not
static NOINL void pw_zeros(const gen & g,int o){
  const pieces P_(g,true);
  const bool plain=!deg_ && !turn_;
  const pts & K=o?kept_->o[o-1].C:kept_->Z; // (those the report found)
  for (unsigned i=0;i<P_.e.size() && !stop();++i){
    const gen & e=P_.e[i];
    if (is_undef(e)) continue;
    std::string h="Piece "; h+=char('1'+i);
    if (i<9) line(AN_SECTION,0,h); else wstep("The next piece");
    line(AN_ROW,"Where",where(P_,i));
    line(AN_ROW,"",P(linargs(backv(e)))+"=0");
    if (!dep(e)){ wtext(is_zero(e)?o?o==1?"0 on all of it: f is flat there":"0 on all of it: no bend there":"0 on all of it: it lies on the x-axis":"A number that is not 0: never"); continue; }
    pts z;
    bool den=false,dec=false;
    gen fa;
    const gen N=numer_of(e,den);
    vecteur fs;
    if (den) line(AN_ROW,"Its numerator",P(linargs(backv(N)))+"=0");
    if (plain && factored(N,fa)){ line(AN_ROW,"Factored",P(fa)+"=0"); numfactors(fa,fs); }
    if (plain){ if (win_) solve_trig(N,fs); else { const vecteur one=fs.size()>1?fs:vecteur(1,N); gen m,b; if (one.size()==1 && is_linear_wrt(N,X,m,b,CTX) && !is_zero(m)) line(AN_ROW,"",xop("=",ratnormal(-b/m,CTX))); else solve_factors(one); } }
    zeros(e,z);
    std::string in,out;
    double a,b;
    const bool l=real(P_.lo[i],a),r=real(P_.hi[i],b);
    for (int s=0;s<2;++s){
      const pts & v=s?z:K;
      for (unsigned j=0;j<v.size();++j){
        double y;
        if (s?!defat(e,v[j].v) || !real(at(e,v[j].v),y):o && !defat(g,v[j].v)) continue;
        const bool on=(!l || (near(v[j].d,a)?is_one(P_.in[2*i]):v[j].d>a)) && (!r || (near(v[j].d,b)?is_one(P_.in[2*i+1]):v[j].d<b));
        if (on!=!s) continue;
        item(s?out:in,xop("=",v[j].v)); dec=dec || v[j].v.type==_DOUBLE_;
      }
    }
    wsome("On this piece",in);
    wsome("Not on it: left out",out);
    if (in.empty() && out.empty()) wtext("Never 0");
    if (dec) wtext("Found in decimals");
  }
}
static NOINL void work_zeros(int o){
  const an_ord & w=kept_->o[o-1];
  std::string h=o==1?"f'(":"f''(",m; h+=P(X); h+=")=";
  wstep(o==1?"What the slope tells":"What the bend tells");
  wtext(o==1?"f' is the slope of f at x":"f'' tells how the slope f' changes");
  wtext(o==1?"f' > 0: f rises.  f' < 0: f falls":"f'' > 0: it opens up.  f'' < 0: down");
  explain(symbolic(at_derive,makesequence(o==1?kept_->fe:kept_->o[0].dx,X)),8);
  wstep(o==1?"The derivative":"The second derivative");
  const std::string e=P(linargs(w.dx)),t=P(linargs(w.sh));
  const bool plain=!deg_ && !turn_,two=plain && letters(e)!=letters(t) && taille(w.dx,60)<60;
  if (two) line(AN_ROW,"",h+e);
  line(AN_ROW,two?"Factored":"",h+t);
  wstep(o==1?"Critical numbers: where it is 0":"Where it is 0");
  if (dep(w.sh)) wtext(o==1?"f can only turn where f' is 0 or missing":"The bend can only change there");
  if (!dep(w.sh)){ wtext("A constant, never 0"); return; }
  bool den=false;
  const gen N=kept_->pw?w.sh:numer_of(w.sh,den);
  if (den) wtext("A fraction is 0 where its top is 0");
  if (!kept_->pw) line(AN_ROW,den?"Its numerator":"",P(linargs(N))+"=0");
  if (plain && w.fs.size()>1){ // (exp is never 0)
    EACH(it,w.fs) if (!it->is_symb_of_sommet(at_exp)) item(m,P(linargs(*it))+"=0");
    line(AN_ROW,"Each factor",m); m.clear();
  }
  const unsigned before=out_->size();
  if (kept_->pw) pw_zeros(w.dx,o);
  else if (plain){
    if (win_) solve_trig(N,w.fs); else solve_factors(w.fs.size()>1?w.fs:vecteur(1,N));
  }
  if (out_->size()>before || kept_->pw) wstep(o==1?"The critical numbers":"The numbers found");
  if (win_) in_window();
  std::string un,out;
  bool dec=false;
  for (unsigned i=0;i<w.C.size();++i){ item(defat(w.d,w.C[i].v)?m:un,xop("=",w.C[i].v)); dec=dec || w.C[i].v.type==_DOUBLE_; }
  for (unsigned i=0;i<kept_->B.size();++i) if (!defat(*f_,kept_->B[i].v)) item(out,xop("=",kept_->B[i].v));
  wsome("So",m);
  wtext(m.empty() && un.empty()?"Never 0 in the domain":0);
  wsome("Undefined at",un);
  wsome("f has no value",out);
  wtext(dec?"Found in decimals":0);
}
static NOINL void work_signs(int o){
  const gen & d=kept_->o[o-1].d;
  const pts & Q=kept_->o[o-1].Q;
  const std::vector<signed char> & s=kept_->o[o-1].s;
  const gen & sh0=kept_->o[o-1].sh;
  std::vector<std::string> put;
  wstep("Test a point in each interval");
  wtext("Between these x its sign cannot change:");
  wtext("one number tells it for all");
  std::string m="\1interval\t\1try\t"; m+=o==1?"f'(":"f''("; m+=P(X); m+=")\t"; // (the last one: the result, no name)
  line(AN_CELLS,"",m,1);
  double u=1;
  if (turn_) real(*unit_,u);
  const int n=Q.size();
  for (int j=0;j<=n && !stop();++j){
    if (s[j]==2 || empty_iv(Q,j)) continue;
    double t=trial(Q,j,u),y=0,z;
    if (!realat(*f_,t*u,z) || !realat(d,t*u,y) || (y>0)!=(s[j]>0) || (y<0)!=(s[j]<0)){ t=test(Q,j)/u; if (!realat(d,t*u,y)) continue; } // (a gap there: the point the sign is from)
    m=interval_of(j || win_?P(j?backx(Q[j-1].v):backx(*wlo_)):std::string("-oo"),j<n || win_?P(j<n?backx(Q[j].v):backx(*whi_)):std::string("oo"),false,false);
    m+='\t'; m+=P(short3(t)); m+='\t';
    if ((deg_ && !turn_) || mag(y)<1e-25) m+=s[j]>0?"\1positive":s[j]<0?"\1negative":"0";
    else m+=P(short3(o==1?y*u:y*u*u));
    m+='\t'; m+=verdict(o,s[j]);
    line(AN_CELLS,"",m);
    const gen sh=kept_->pw?piece(sh0,gen(t),0):sh0;
    if (plain_x() && taille(sh,40)<40 && dep(sh) && put.size()<6 && mag(y)>=1e-25){
      const gen a=short3(t);
      put.push_back((o==1?"f'(":"f''(")+P(a)+")="+put_text(sh,a)+(mag(evalf_double(short3(y),1,CTX)._DOUBLE_val-y)<1e-9*(1+mag(y))?"=":"\xe2\x89\x88")+P(short3(y)));
    }
  }
  if (put.size()){ wstep("The numbers put in"); for (unsigned i=0;i<put.size();++i) line(AN_EQ,"",put[i]); }
  wstep("What that means");
  for (int c=1;c>=-1;c-=2){
    std::string r;
    for (int j=0;j<=n;++j) if (s[j]==c && !empty_iv(Q,j)) item(r,interval_of(j || win_?P(j?backx(Q[j-1].v):backx(*wlo_)):std::string("-oo"),j<n || win_?P(j<n?backx(Q[j].v):backx(*whi_)):std::string("oo"),false,false));
    if (r.empty()) continue;
    wtext(o==1?c>0?"f' is positive, so f rises on":"f' is negative, so f falls on":c>0?"f'' is positive, so f opens up on":"f'' is negative, so f opens down on");
    line(AN_ROW,"",r);
  }
}
static NOINL std::string side_text(const gen & L,double d,int dir); // (below)
// where the sign of the derivative changes, f there
static NOINL void work_turns(int o){
  const an_ord & w=kept_->o[o-1];
  std::string vals,t;
  if (o==1){ wstep("Where the slope changes"); wtext("Up, then down: a top.  Down, then up: a bottom"); line(AN_CELLS,"","\1at\t\1before\t\1after\t",1); }
  bool any=false;
  for (int i=0;i<(int)w.Q.size();++i){
    if (!w.qp[i] || (per_ && w.Q[i].d>=hi_-TOL)) continue;
    const signed char a=beside(w.Q,w.s,i,-1),b=beside(w.Q,w.s,i,1);
    if (a==2 || b==2) continue;
    const bool turns=w.tn[i]!=0;
    if (o==1){
      any=true;
      t=xop("=",w.Q[i].v); t+='\t'; t+=verdict(1,a); t+='\t'; t+=verdict(1,b);
      t+=!turns?"\t\1neither":w.tn[i]>0?"\t\1local max":"\t\1local min";
      line(AN_CELLS,"",t);
    }
    if (turns) item(vals,valueat(w.Q[i].v,at(*f_,w.Q[i].v)));
  }
  if (o==1 && !any){ out_->pop_back(); out_->pop_back(); wtext("No critical numbers, no extrema"); } // (the names of an empty table)
  if (o==1 && vals.empty()) return;
  if (o==1 && plain_x() && kept_->n>1){ // f'' there: the second test
    const an_ord & d2=kept_->o[1];
    bool first=true;
    for (int i=0;i<(int)w.Q.size();++i){
      double y;
      if (!w.qp[i] || (per_ && w.Q[i].d>=hi_-TOL) || !defat(d2.d,w.Q[i].v) || !realat(d2.d,w.Q[i].d,y) || mag(y)<=1000*TOL) continue;
      const signed char a=beside(w.Q,w.s,i,-1),b=beside(w.Q,w.s,i,1);
      if (!w.tn[i] || a==b || !a || !b) continue;
      if (first){ wstep("Check it with f''"); wtext("f'' < 0: a top.  f'' > 0: a bottom"); }
      first=false;
      line(AN_ROW,"","f''("+P(w.Q[i].v)+")="+P(nice(at(d2.sh,w.Q[i].v)))+(y<0?"\n\1  a top":"\n\1  a bottom"),AN_SPACE);
    }
  }
  if (o==1 && kept_->pw){ // where f jumps the slopes do not decide
    bool first=true;
    for (int i=0;i<(int)w.Q.size();++i){
      if (!w.qp[i] || beside(w.Q,w.s,i,-1)==2 || beside(w.Q,w.s,i,1)==2) continue;
      const gen A=lim(*f_,w.Q[i].v,-1),B=lim(*f_,w.Q[i].v,1),V=at(*f_,w.Q[i].v);
      double x_,y,z;
      if (real(A,x_) && real(B,y) && real(V,z) && near(x_,z) && near(y,z)) continue;
      if (first){ wstep("Where f jumps: compare the heights"); wtext("A top if f there is the highest close by,"); wtext("a bottom if it is the lowest"); line(AN_CELLS,"","\1at\t\1left\tf\t\1right\t",1); }
      first=false;
      line(AN_CELLS,"",xop("=",w.Q[i].v)+"\t"+side_text(A,w.Q[i].d,-1)+"\t"+P(backv(nice(V)))+"\t"+side_text(B,w.Q[i].d,1)+(w.tn[i]>0?"\t\1local max":w.tn[i]<0?"\t\1local min":"\t\1neither"));
    }
  }
  wstep(o==1?"How high: put x into f":"Inflection points: where it changes");
  if (o==2 && !vals.empty()) wtext("The bend changes from one side to the other");
  int lines=0,all=vals.empty()?0:1;
  for (unsigned i=0;i<vals.size();++i) all+=vals[i]=='\n';
  if (plain_x()) for (int i=0;i<(int)w.Q.size();++i){
    if (!w.qp[i] || (per_ && w.Q[i].d>=hi_-TOL)) continue;
    if (w.tn[i] && w.Q[i].v.type!=_DOUBLE_ && taille(w.Q[i].v,20)<20) {
      const gen e=kept_->pw?piece_at(kept_->fe,w.Q[i].v):kept_->fe;
      if (is_undef(e)) continue; // (a point of its own)
      put_line("f",e,w.Q[i].v,P(nice(at(*f_,w.Q[i].v)))); ++lines; }
  }
  if (lines<all) wsome("So",vals); // (each has its line)
  wtext(vals.empty()?"None":0);
}
// --- the domain: a condition of f a step
struct cond { gen u,v; int k; }; // as studied, as shown; its kind
enum { C_DEN, C_COS, C_ROOT, C_ROOTDEN, C_LN, C_BASE, C_ASIN };
static const char * const cond_name[]={"The denominator: not 0","tan: its cosine is not 0","Under the root: 0 or more","Under the root: more than 0","Inside the log: more than 0","The base: more than 0","Inside asin, acos: -1 to 1"};
static NOINL void conds(const gen & g,std::vector<cond> & c){ // (as guards, in the same order for f as studied and as shown)
  if (g.type==_VECT){ EACH(it,*g._VECTptr) conds(*it,c); return; }
  if (g.type!=_SYMB || !dep(g)) return;
  const gen & a=g._SYMBptr->feuille;
  conds(a,c);
  const unary_function_ptr & s=g._SYMBptr->sommet;
  cond d;
  d.k=-1; d.u=a;
  if (s==at_inv) d.k=C_DEN;
  else if (s==at_ln || s==at_log10) d.k=C_LN;
  else if (s==at_sqrt) d.k=C_ROOT;
  else if (s==at_asin || s==at_acos) d.k=C_ASIN;
  else if (s==at_tan){ d.k=C_COS; d.u=symbolic(at_cos,a); }
  else if (s==at_pow && a.type==_VECT && a._VECTptr->size()==2){
    const gen & e=a[1];
    const bool neg=is_strictly_positive(-e,CTX),r=e.type==_FRAC && e._FRACptr->den.type==_INT_ && !(e._FRACptr->den.val&1);
    d.u=a[0];
    if (dep(e)) d.k=dep(a[0])?C_BASE:-1;
    else if (r) d.k=neg?C_ROOTDEN:C_ROOT;
    else if (neg) d.k=C_DEN;
  }
  if (d.k>=0 && dep(d.u)) c.push_back(d);
}
static bool cond_ok(int k,double y){ return k<=C_COS?y!=0:k==C_ROOT?y>=0:k==C_ASIN?y>=-1-10*TOL && y<=1+10*TOL:y>0; }
static NOINL std::string cond_text(int k,const gen & v){
  std::string s;
  if (k==C_ASIN) s="-1<=";
  s+=P(linargs(v));
  s+=k<=C_COS?"!=0":k==C_ROOT?">=0":k==C_ASIN?"<=1":">0";
  return s;
}
// f as shown is a polynomial's or another algebraic factor: g factored, true if it is another text
static NOINL bool factored(const gen & g,gen & fa){
  if (deg_ || turn_ || taille(g,60)>=60) return false;
  fa=_factor(g,CTX);
  return taille(fa,200)<=2*taille(g,200)+4 && letters(P(fa))!=letters(P(g));
}
static NOINL void work_cond(const cond & c,double from=-1e30,double to=1e30){ // (from, to: a piece's ends)
  const pts & B=kept_->B;
  const int n=B.size();
  static const char * const why[]={"Dividing by 0 has no value","tan is sin/cos, and dividing by 0 has no value","A negative number has no real square root","Below it a root, and it must not be 0","Only positive numbers have a logarithm","A negative base has no value at every x","A sine or cosine is never outside -1 to 1"};
  wstep(cond_name[c.k]);
  wtext(why[c.k]);
  line(AN_ROW,"",cond_text(c.k,c.v));
  gen fa;
  if (c.k!=C_ASIN && rlvarx(c.v,X).size()<2 && factored(c.v,fa)) line(AN_ROW,"Factored",cond_text(c.k,fa));
  const unsigned before=out_->size();
  vecteur fs;
  if (c.k<=C_COS && plain_x() && !win_) solve_factors(factored(c.v,fa) && numfactors(fa,fs) && fs.size()>1?fs:vecteur(1,c.v));
  else if (c.k>C_COS && c.k<C_ASIN && plain_x() && !win_) explain(solve_of(symbolic(c.k==C_ROOT?at_superieur_egal:at_superieur_strict,makesequence(c.v,0))),8);
  if (out_->size()>before) wstep(c.k<=C_COS?"Leave these x out":"The x allowed");
  if (win_) in_window();
  std::vector<signed char> s;
  std::vector<char> dp;
  double y,big=0;
  bool all=true,dec=false;
  for (int j=0;j<=n;++j){ // true between the points, then at them
    signed char t=2;
    if (!empty_iv(B,j) && test(B,j)>from && test(B,j)<to){ if (realat(c.u,test(B,j),y)){ if (mag(y)>big) big=mag(y); if (cond_ok(c.k,y)) t=1; } if (t==2) all=false; }
    s.push_back(t);
  }
  std::string m;
  for (int i=0;i<n;++i){
    if (B[i].d<from-TOL || B[i].d>to+TOL){ dp.push_back(0); continue; }
    bool ok=realat(c.u,B[i].d,y);
    if (ok && mag(y)<=1000*TOL*(big<1?big:1)) y=0;
    if (c.k==C_ASIN && ok && mag(mag(y)-1)<=1000*TOL) y=y<0?-1:1;
    const bool val=ok;
    ok=ok && cond_ok(c.k,y);
    dp.push_back(ok);
    if (ok || (c.k<=C_COS && !val)) continue; // (ln(x) != 0: x = 0 is the log's)
    all=false; dec=dec || B[i].v.type==_DOUBLE_;
    if (c.k<=C_COS && !(per_ && B[i].d>=hi_-TOL)) item(m,per_?family("!=",B[i].v):xop("!=",B[i].v));
  }
  int k;
  if (c.k>C_COS && !all) m=runs(B,s,dp,1,true,k);
  if (all || m.empty()) m=all || c.k<=C_COS?from>-1e30 || to<1e30?"\1true on all of this piece":"\1always true":"\1never true";
  line(AN_ROW,"So",m,c.k>C_COS?AN_CUP:AN_COMMA);
  wtext(dec?"Found in decimals":0);
}
static NOINL void pw_domain(){ // each piece's own conditions, where it holds
  const an_kept & w=*kept_;
  const pieces P_(*f_,true),S_(w.fe);
  for (unsigned i=0;i<P_.e.size() && !stop();++i){
    double a=-1e30,b=1e30;
    real(P_.lo[i],a); real(P_.hi[i],b);
    std::string h="Piece "; h+=char('1'+i);
    if (i<9) line(AN_SECTION,0,h); else wstep("The next piece");
    const bool none=is_undef(P_.e[i]);
    if (!none && S_.e.size()==P_.e.size()) line(AN_ROW,"",P(linargs(S_.e[i])));
    line(AN_ROW,none?"No piece for":"Where",where(P_,i));
    if (none) continue;
    std::vector<cond> c,v;
    conds(P_.e[i],c); if (S_.e.size()==P_.e.size()) conds(S_.e[i],v);
    if (c.empty()) wtext("No denominator, even root or log of x: all of it");
    for (unsigned k=0;k<c.size() && !stop();++k){ c[k].v=v.size()==c.size()?v[k].u:c[k].u; work_cond(c[k],a,b); }
  }
  wstep("The pieces together");
  out_->push_back(w.dom);
}
static NOINL void work_domain(){
  if (kept_->pw){ pw_domain(); return; }
  std::vector<cond> c,v;
  conds(*f_,c); conds(kept_->fe,v);
  unsigned n=0;
  for (unsigned i=0;i<c.size();++i){
    c[i].v=v.size()==c.size()?v[i].u:c[i].u;
    bool old=false;
    for (unsigned j=0;j<i;++j) old=old || (c[j].k==c[i].k && c[j].v==c[i].v);
    if (!old && !stop()){ work_cond(c[i]); ++n; }
  }
  if (n==1) return; // (its solution is the domain)
  wstep(n?"All of them together":"Nothing to leave out");
  wtext(n?"An x must pass every condition":"No denominator, even root or log of x:");
  wtext(n?0:"every x can be put in");
  out_->push_back(kept_->dom);
}
// --- the intercepts
static NOINL void work_intercepts(){
  const an_kept & w=*kept_;
  std::string m;
  double y;
  wstep("y-intercept: put in x = 0");
  wtext("The graph meets the y-axis where x is 0");
  if (inwin(0) && !in_gap(w.B,w.sd,0) && defat(*f_,0) && real(at(*f_,0),y)){
    gen e=w.fe;
    if (w.pw) e=undef;
    if (w.pw){ // its piece
      const pieces Q(*f_,true),S_(w.fe);
      for (unsigned i=0;i<Q.e.size();++i){
        double a=-1e30,b=1e30;
        real(Q.lo[i],a); real(Q.hi[i],b);
        if (is_undef(Q.e[i]) || !(mag(a)<TOL?is_one(Q.in[2*i]):a<0) || !(mag(b)<TOL?is_one(Q.in[2*i+1]):b>0)) continue;
        line(AN_ROW,"0 is in",where(Q,i));
        if (S_.e.size()==Q.e.size()) e=S_.e[i];
      }
    }
    if (!is_undef(e)) line(AN_ROW,"","f(0)="+P(put_in(e,0)));
    line(AN_ROW,"So",valueat(0,at(*f_,0)));
  }
  else wtext("0 is not in the domain: none");
  wstep("x-intercepts: where f is 0");
  wtext("On the x-axis the height f(x) is 0");
  const bool plain=!deg_ && !turn_;
  if (w.pw){
    pw_zeros(*f_,0);
    wstep("The x-intercepts");
    const pieces Q(*f_,true);
    for (unsigned i=0;i<w.Z.size();++i) if (!is_zero(piece_at(*f_,w.Z[i].v))) item(m,xop("=",w.Z[i].v));
    for (unsigned i=0;i<Q.e.size();++i) if (is_zero(Q.e[i])) item(m,where(Q,i));
    wsome("So",m);
    wtext(m.empty()?"None":0);
    return;
  }
  bool den=false;
  gen N=numer_of(w.fe,den),fa;
  if (w.rat && plain && !den && lop(w.fe,at_inv).size()){ N=w.N; den=true; } // (x+1/x: over one denominator)
  if (den) wtext("A fraction is 0 where its top is 0");
  line(AN_ROW,den?"Its numerator":"",P(linargs(N))+"=0");
  if (!dep(N)){ wtext("Never 0"); return; }
  if (factored(N,fa)) line(AN_ROW,"Factored",P(fa)+"=0"); else fa=N;
  vecteur fs;
  if (plain && numfactors(fa,fs) && fs.size()>1){
    EACH(it,fs) if (!it->is_symb_of_sommet(at_exp)) item(m,P(linargs(*it))+"=0");
    line(AN_ROW,"Each factor",m); m.clear();
  }
  const unsigned before=out_->size();
  if (plain){
    if (win_) solve_trig(N,fs);
    else solve_factors(fs.size()>1?fs:vecteur(1,N));
  }
  if (out_->size()>before) wstep("The x-intercepts");
  if (win_) in_window();
  bool dec=false;
  for (unsigned i=0;i<w.Z.size();++i){ item(m,xop("=",w.Z[i].v)); dec=dec || w.Z[i].v.type==_DOUBLE_; }
  std::string no;
  if (plain) for (unsigned i=0;i<w.B.size();++i) if (!w.dp[i] && realat(N,w.B[i].d,y) && mag(y)<=100*TOL) item(no,xop("=",w.B[i].v));
  wsome("So",m);
  wtext(m.empty()?"Never 0 in the domain":0);
  wsome("Not in the domain",no);
  wtext(dec?"Found in decimals":0);
}
// --- the symmetry
static NOINL void work_symmetry(){
  const an_kept & w=*kept_;
  const std::string x=P(X),l="f(-"+x+")=",r="f("+x+")";
  wstep("What to look for");
  line(AN_ROW,"Even","f(-"+x+")="+r);
  wtext("a mirror at the y-axis");
  line(AN_ROW,"Odd","f(-"+x+")=-"+r);
  wtext("half a turn about the origin");
  wstep("Put -x in the place of x");
  if (!w.pw) line(AN_ROW,"",l+P(put_in(w.fe,symbolic(at_neg,X))));
  else wtext("The pieces trade places: left and right");
  if (w.rat && w.sym<3) wtext("Even powers lose the minus, odd ones keep it");
  if (w.sym<3 && !w.pw) line(AN_ROW,"Simplified",l+P(w.sym==1?w.fe:gen(symbolic(at_neg,w.fe))));
  wstep("Compare it with f");
  if (w.sym<3) line(AN_ROW,"",l+(w.sym==1?"":"-")+r);
  else if (w.sym==3){ // a number that shows it
    double u=1,a,b;
    if (turn_) real(*unit_,u);
    double ts[16]={1,2,3,0.5,5,45,30,0.3},c;
    int n=8;
    if (w.pw){ const pieces Q(*f_); for (unsigned i=0;i<Q.hi.size() && n<16;++i) if (real(Q.hi[i],c)) ts[n++]=int(mag(c))+1; } // (beyond a join)
    for (int i=0;i<n;++i){
      const double t=ts[i];
      if (!realat(*f_,t*u,a) || !realat(*f_,-t*u,b) || mag(a-b)<=1e-2*(mag(a)+mag(b)) || mag(a+b)<=1e-2*(mag(a)+mag(b))) continue;
      line(AN_ROW,"","f("+P(short3(t))+")="+P(short3(a)));
      line(AN_ROW,"","f(-"+P(short3(t))+")="+P(short3(b)));
      break;
    }
  }
  static const char * const t[]={"The same: even","The opposite: odd","Not the same, not the opposite: neither","The domain has x without -x: neither"};
  wtext(t[w.sym-1]);
  if (w.sym<3) wtext("The left half follows from the right one");
}
// --- the asymptotes
// f's limit L beside the point d, as a cell
static NOINL std::string side_text(const gen & L,double d,int dir){
  double y;
  if (is_undef(L)) return "\1no values";
  if (real(L,y) && mag(y)<1e6) return P(backv(nice(L)));
  // its sign: where f goes on the way there, not f's own (ln(x)+4 near 0) nor giac's (oo for ln(x^2-5x+3) at (5-sqrt(13))/2)
  const double h=dir*2e-3*(1+mag(d));
  double z;
  if (!realat(*f_,d+h,y)) y=L==minus_inf?-1:1;
  else if (realat(*f_,d+h/16,z)) y=z-y;
  return y<0?"-oo":"oo";
}
static NOINL void work_vertical(){
  const an_kept & w=*kept_;
  wstep("Vertical: the limits at each gap");
  if (w.B.size()) wtext(w.pw?"Where a piece ends or has no value: both sides":"f has no value there: look at both sides");
  line(AN_CELLS,"","\1at\t\1from the left\t\1from the right\t",1);
  bool any=false;
  for (unsigned i=0;i<w.B.size() && !stop();++i){
    if ((w.dp[i] && !(w.pw && (is_inf(w.L[2*i]) || is_inf(w.L[2*i+1])))) || (per_ && w.B[i].d>=hi_-TOL)) continue;
    const bool l=beside(w.B,w.sd,i,-1)!=2,r=beside(w.B,w.sd,i,1)!=2;
    if (!l && !r) continue;
    gen A=w.L[2*i],C=w.L[2*i+1];
    if (l && is_undef(A)) A=lim(*f_,w.B[i].v,-1);
    if (r && is_undef(C)) C=lim(*f_,w.B[i].v,1);
    if (!l) A=undef;
    if (!r) C=undef;
    const std::string a=side_text(A,w.B[i].d,-1),c=side_text(C,w.B[i].d,1);
    std::string t=xop("=",w.B[i].v); t+='\t'; t+=a; t+='\t'; t+=c;
    const char * q=a=="oo" || a=="-oo" || c=="oo" || c=="-oo"?"\t\1asymptote":!l || !r?"\t\1neither":a==c?"\t\1hole":"\t\1jump";
    line(AN_CELLS,"",t+q);
    any=true;
  }
  if (!any){ out_->pop_back(); if (w.B.size()) out_->pop_back(); wtext(w.B.empty()?"No gaps in the domain: none":w.pw?"Every side has a finite limit: none":"f has a value at every edge: none"); }
  if (any && per_) line(AN_ROW,"Repeats every",P(backx(*per_)));
  if (any && plain_x()){ // numbers close by, to see it
    int n=0;
    for (unsigned i=0;i<w.B.size() && n<2;++i){
      if ((w.dp[i] && !(w.pw && (is_inf(w.L[2*i]) || is_inf(w.L[2*i+1])))) || (per_ && w.B[i].d>=hi_-TOL)) continue;
      const unsigned at=out_->size();
      std::string h="Close to x = "; h+=P(short3(w.B[i].d));
      line(AN_SECTION,0,h);
      line(AN_CELLS,"","x\tf(x)\t",1);
      static const double ds[]={-0.1,-0.01,-0.001,0.001,0.01,0.1};
      int k=0;
      for (int j=0;j<6;++j){
        double y;
        const double t=w.B[i].d+ds[j];
        if (beside(w.B,w.sd,i,j<3?-1:1)==2 || !realat(*f_,t,y) || mag(y)>1e30) continue; // (over the calculator's numbers, or nearly)
        line(AN_CELLS,"",P(gen(floor(t*1e4+0.5)/1e4))+"\t"+(mag(y)<1e-25?std::string("\1near 0"):P(short3(y)))+"\t"); ++k;
      }
      if (k<3) out_->resize(at); else ++n;
    }
  }
}
static NOINL gen lead(const vecteur & c,int q){ // the first coefficient's term
  const int n=c.size()-1;
  return !n?c[0]:n==q?c[0]*X:c[0]*symb_pow(X,q>1?ev(gen(n)/q):gen(n));
}
static NOINL void work_far(){
  const an_kept & w=*kept_;
  if (win_){ wstep("Far away"); wtext(per_?"It repeats: no limit, none":"Not looked at: only the x shown"); return; }
  wstep("Far away: the limits at infinity");
  if (w.sd[0]==2 && w.sd[w.sd.size()-1]==2){ wtext("The domain ends: none"); return; }
  const int a=w.cn.size(),b=w.cd.size();
  double y;
  if (a && b){
    if (b==1 && w.q==1){
      if (w.B.size()) line(AN_ROW,"Divided out",P(nice(w.N/w.cd[0],false))); // ((x^2-1)/(x-1))
      wtext("A polynomial: no line it comes close to");
      if (a>1) line(AN_ROW,"It goes with",P(lead(w.cn,w.q)/w.cd[0]));
      for (int s=0;a>1 && s<2;++s){
        const bool neg=is_strictly_positive(-w.cn[0]/w.cd[0],CTX)!=(!s && !(a&1)); // (degree a-1)
        line(AN_ROW,"",std::string(s?"limit(f(x),x,oo)=":"limit(f(x),x,-oo)=")+(neg?"-oo":"oo"));
      }
      return;
    }
    line(AN_ROW,"Highest powers",P(b==1?ev(lead(w.cn,w.q)/w.cd[0]):gen(symbolic(at_division,makesequence(lead(w.cn,w.q),lead(w.cd,w.q))))));
    const int e=a-b;
    wtext("For a large x only these count");
    wtext(e<0?"The bottom grows faster: 0":!e?"The same power: their numbers' quotient":w.far.empty()?"The top grows faster: none":"The top is one power higher: a line");
  }
  else for (int s=1;s>=0;--s){
    if (is_undef(w.inf[s])) continue;
    std::string t="limit(f("+P(X)+"),"+P(X)+(s?",oo)=":",-oo)=");
    t+=is_inf(w.inf[s])?std::string(w.inf[s]==minus_inf?"-oo":"oo"):real(w.inf[s],y)?P(backv(nice(w.inf[s]))):std::string("undef");
    line(AN_ROW,"",t);
    if (is_undef(w.M[s])) continue;
    line(AN_ROW,"f(x)/x goes to",P(backv(nice(w.M[s]))));
    line(AN_ROW,"The rest goes to",P(backv(nice(w.C[s]))));
  }
  if (a && b && w.q==1 && plain_x()){
    const gen Q=w.fe;
    const unsigned before=out_->size();
    if (a==b+1) explain(symbolic(at_propfrac,Q),10);
    else if (a<=b) explain(symbolic(at_limit,makesequence(Q,X,plus_inf)),4);
    if (out_->size()>before && w.far.size()) wstep("The line it comes close to");
  }
  else if (!a && plain_x()){
    const unsigned before=out_->size();
    for (int s=1;s>=0;--s) if (!is_undef(w.inf[s])) explain(symbolic(at_limit,makesequence(w.fe,X,s?plus_inf:minus_inf)),4);
    if (out_->size()>before) wstep("What the limits say");
  }
  if (w.pw) for (int s=0;s<2;++s) if (!is_undef(w.inf[s]) && !dep(piece(*f_,s?plus_inf:minus_inf,0))) wtext(s?"The last piece is a level line itself: none there":"The first piece is a level line itself: none there");
  if (w.far.empty()) wtext(a && b?0:"None");
  for (unsigned i=0;i<w.far.size();++i){
    out_->push_back(w.far[i]);
    if (a && b && !strcmp(w.far[i].text,"Slant")){ // f = the line + what goes to 0
      const std::string & m=w.far[i].math;
      const std::string l=m.substr(2,m.find('\n')-2);
      gen g(l,CTX);
      g=nice(ev(*f_-g),false);
      if (!i && taille(g,60)<60) line(AN_ROW,"Left over",P(g));
    }
  }
}
// --- how the pieces meet: both sides' limits against the value
static NOINL void work_joins(){
  const pieces Q(*f_),S_(kept_->fe);
  wstep("What to compare");
  wtext("At a join: the limit from the left, the limit");
  wtext("from the right, and f there");
  for (unsigned i=0;i+1<Q.e.size() && !stop();++i){
    const gen & c=Q.hi[i];
    if (is_undef(Q.e[i]) || is_undef(Q.e[i+1])) continue;
    line(AN_SECTION,0,"At x = "+P(c));
    const bool shown=S_.e.size()==Q.e.size() && plain_x();
    double l,r,y;
    gen L[2];
    for (int s=0;s<2;++s){
      const gen e=shown?S_.e[i+s]:Q.e[i+s];
      L[s]=lim(*f_,c,s?1:-1);
      line(AN_ROW,s?"From the right":"From the left",P(linargs(backv(e))));
      std::string t="limit(f("+P(X)+"),"+P(X)+","+P(c)+(s?",1)=":",-1)=");
      if (shown && dep(e) && defat(e,c) && taille(e,40)<40) t+=put_text(e,c)+"=";
      line(AN_EQ,"",t+side_text(L[s],evalf_double(c,1,CTX)._DOUBLE_val,s?1:-1));
    }
    const bool has=real(at(*f_,c),y);
    if (has) line(AN_ROW,"There",valueat(c,at(*f_,c))); else wtext("f has no value there");
    if (is_inf(L[0]) || is_inf(L[1])) wtext("One side has no end: infinite");
    else if (!real(L[0],l) || !real(L[1],r)) wtext("A side has no limit");
    else if (!near(l,r)) wtext("The sides differ: a jump");
    else wtext(!has?"The sides agree, no value there: a hole":near(l,y)?"All three agree: continuous":"The sides agree, f there is another: a point apart");
  }
}
bool analyze_work(const char * part,std::vector<an_line> * out,GIAC_CONTEXT){
  static const char * const names[]={"Slope","Extrema","Concavity","Domain","Intercepts","Symmetry","Asymptotes","Joins","Vertex form"};
  int k=0;
  while (k<9 && strcmp(part,names[k])) ++k;
  if (k==9 || !kept_ || (k<3 && kept_->n<=k/2) || (k==5 && !kept_->sym) || (k==8 && !kept_->vx)) return false;
  if (!out) return true;
  an_kept & w=*kept_;
  ctx_=contextptr; out_=out; var_=&w.x; f_=&w.f; unit_=&w.un; wlo_=&w.wlo; whi_=&w.whi;
  per_=is_zero(w.per)?0:&w.per;
  win_=w.win; ends_=w.ends; lo_=w.lo; hi_=w.hi;
  Env en;
  env(en,win_);
  turn_=w.turn;
  if (k==0 || k==2){ work_zeros(k/2+1); work_signs(k/2+1); }
  if (k==1 || k==2) work_turns(k/2+1);
  if (k==3) work_domain();
  if (k==4) work_intercepts();
  if (k==5) work_symmetry();
  if (k==6){ work_vertical(); work_far(); }
  if (k==7) work_joins();
  if (k==8){ deg_=false; explain(symbolic(at_canonical_form,w.fe),8); } // (no angle in it)
  back(en);
  return true;
}
static NOINL std::string limit_text(const gen & g){ return std::string(is_undef(g)?"none":is_inf(g)?g==plus_inf?"oo":"-oo":P(nice(g)).c_str()); }
// a quadratic's vertex form and vertex; whether there is a square to complete for it (not x^2+4)
static NOINL bool vertex_part(const gen & f,const gen & x){
  gen h,k;
  bool work=false;
  const gen r=steps_vertex(f,x,h,k,work,CTX);
  if (is_undef(r)) return false;
  lone(AN_SECTION,"Vertex form");
  line(AN_ROW,"","f("+P(x)+")="+P(r));
  line(AN_ROW,"Vertex",point(h,k));
  return work;
}
const char * analyze_of(const gen & f0,std::vector<an_line> & out,GIAC_CONTEXT,bool keep){
  ctx_=contextptr; out_=&out;
  analyze_forget();
#ifdef HOSTGIAC
  if (getenv("ANDEG")) angle_radian(false,CTX);
#endif
  gen f=f0;
  if (f.is_symb_of_sommet(at_equal)) f=f._SYMBptr->feuille[1]; // y = ..., f(x) = ...
  f=ev(f);
  gen fe=f; // (as shown: x^3-3*x, not (x^3)-(3*x) as typed)
  if (f.type==_VECT || f.type==_STRNG || is_undef(f)) return "Type a function of x";
  bool pw=contains(f,at_piecewise);
  if (pw && kp_) return "Not for a piecewise function"; // (the graph's points)
  vecteur ids=lidnt(f);
  gen x=0;
  EACH(it,ids) if (evalf(*it,1,CTX).type!=_DOUBLE_){ if (!is_zero(x) && *it!=x) return "Only one letter, please"; x=*it; }
  if (is_zero(x)) return "Type a function of x";
  if (pw && !ispw(f)){ f=steps_pw_join(f,x,CTX); ctx_=contextptr; if (is_undef(f)) return "These pieces cannot be read"; fe=f; } // (x + one, the sum of two)
  var_=&x; f_=&f; win_=false;
  if (!pw && !kp_){ const gen h=bars_apart(f); if (ispw(h)){ f=fe=h; pw=true; } }
  f=realroots(f);
  Env en;
  env(en,true);
  gen df=f; // (Degrees: f as typed, for the derivatives shown)
  gen un;
  turn_=!pw && unit(f,un); unit_=&un;
  if (pw && pieces(f).e.empty()){ back(en); return "These pieces cannot be read"; }
  if (deg_ || turn_) f=turned(f,turn_?X/un:X);
  ends_=false;
  // the window
  bool trig;
  gen per=period(f,trig), wlo=0, whi=0;
  if (pw) per=0;
  per_=is_zero(per)?0:&per;
  if (kper_) *kper_=backx(per);
  win_=trig;
  if (trig){
    if (per_){ wlo=0; whi=per; }
    else {
      int k=2; // (2 pi, or less where it turns too fast: pi/2 for sin(x^3))
      const bool dg=pw && deg_; // (a piecewise function's x stays in degrees: 360)
      double w=dg?360:6.28318530717959;
      while (k>-3 && (bent(f,w)>0.6 || (turn_ && huge_at(f,w)))){ --k; w/=2; }
      if (k==-3){ back(en); return "Oscillates too fast"; } // (sin(1/x), sin(ln(x)))
      whi=dg?ev(gen(k>0?k*180:180)/gen(k>0?1:1<<(1-k))):ev(k>0?k*cst_pi:cst_pi/(1<<(1-k))); wlo=ev(-whi);
    }
    real(wlo,lo_); real(whi,hi_);
  }
  wlo_=&wlo; whi_=&whi;
  all_trig_sol(win_,CTX);
  std::vector<zmem> zm; zm_=&zm;
  const bool rat=!pw && rlvarx(f,x).size()<2; // a quotient of polynomials
  bool vx=false;
  std::string m;
  gen d1,d1n;
  { std::string h="f("; h+=P(x); h+=")="; h+=P(fe); line(AN_HEAD,0,h); }
  if (deg_ && (turn_ || f!=fe)) lone(AN_ROW,"Angles in degrees");
  if (win_){
    if (per_) line(AN_ROW,"Periodic, period",P(backx(per)));
    std::string w=P(backx(wlo)); w+="<="; w+=P(x); w+="<="; w+=P(backx(whi));
    line(AN_ROW,"Shown for",w);
  }
  // domain
  pts B;
  edges(f,B);
  std::vector<signed char> sd;
  std::vector<char> dp;
  chart(f,B,sd,&dp);
  int n=0;
  for (unsigned j=0;j<sd.size();++j) if (sd[j]!=2) ++n;
  if (stop()) goto done;
  if (!n){ zm_=0; back(en); return win_ && !per_ && hi_<6?"Oscillates too fast":"No real values"; } // (none in the smaller window)
  if (!win_ && B.size()>1 && sd[0]==2 && sd[B.size()]==2){ ends_=true; lo_=B[0].d; hi_=B.back().d; }
  if (!win_) dom_=&B;
  if (rat && !kp_ && B.empty()) vx=vertex_part(fe,x);
  lone(AN_SECTION,"Domain");
  {
    bool holes=true,all=true; // only points missing: x != a, b; none
    for (unsigned j=0;j<sd.size();++j) if (sd[j]==2 && !empty_iv(B,j)) holes=all=false;
    for (unsigned i=0;i<B.size();++i){ if (dp[i]) holes=false; else all=false; }
    if (all && win_ && !per_ && hi_<6) { m=interval_of(P(backx(wlo)),P(backx(whi)),true,true); } // (a smaller window: sin(tan(x)) has gaps past it)
    else if (all) m="\1all real numbers";
    else if (holes && B.size() && per_){ for (unsigned i=0;i<B.size();++i) if (B[i].d<hi_-TOL) item(m,family("!=",B[i].v)); }
    else if (holes && B.size() && !win_){ for (unsigned i=0;i<B.size();++i)item(m,xop("!=",B[i].v)); }
    else {
      // every sign but 2 counts: the domain
      std::vector<signed char> in(sd);
      for (unsigned j=0;j<in.size();++j) in[j]=in[j]!=2;
      m=runs(B,in,dp,1,true,n);
    }
    line(AN_ROW,"",m,holes?AN_COMMA:AN_CUP); m.clear();
  }
  if (keep){
    kept_=new an_kept;
    an_kept & w=*kept_;
    w.f=f; w.fe=fe; w.x=x; w.un=un; w.wlo=wlo; w.whi=whi; w.per=per; w.turn=turn_; w.win=win_; w.ends=ends_; w.rat=rat; w.pw=pw; w.lo=lo_; w.hi=hi_;
    w.B=B; w.sd=sd; w.dp=dp; w.dom=out.back(); w.vx=vx; w.sym=0; w.q=1; w.n=0;
    for (int i=0;i<2;++i) w.inf[i]=w.M[i]=w.C[i]=undef;
  }
  // intercepts
  lone(AN_SECTION,"Intercepts");
  {
    double y;
    const gen f0_=inwin(0)?at(f,0):undef;
    if (inwin(0) && !in_gap(B,sd,0) && defat(f,0) && real(f0_,y)){ line(AN_ROW,"y-intercept",point(0,f0_)); kp(1,0,f0_); }
    else rown("y-intercept",std::string());
    pts Z;
    zeros(f,Z);
    for (unsigned i=0;i<Z.size();++i) if (!in_gap(B,sd,Z[i].d) && ((defat(f,Z[i].v) && real(at(f,Z[i].v),y) && mag(y)<=1000*TOL) || (Z[i].v.type==_DOUBLE_ && steep(f,Z[i].d)))){ item(m,point(Z[i].v,0)); kp(0,Z[i].v,0); if (keep) kept_->Z.push_back(Z[i]); }
    if (pw){ // a piece that is 0: all of it
      const pieces Q(f);
      double b;
      for (unsigned i=0;i<Q.e.size();++i) if (is_zero(Q.e[i])){ // (-1<x<0: an interval (-1,0) reads as a point)
        const gen & l=Q.lo[i],& h=Q.hi[i];
        std::string t;
        if (real(l,b) && real(h,b)){ t=P(l); t+=is_zero(at(f,l))?"<=":"<"; }
        t+=real(h,b)?xop(is_zero(at(f,h))?"<=":"<",h):real(l,b)?xop(is_zero(at(f,l))?">=":">",l):std::string("\1every x");
        item(m,t);
      }
    }
    rown("x-intercepts",m); m.clear();
  }
  if (pw){ // how the pieces meet
    const pieces Q(f);
    bool any=false;
    for (unsigned i=0;i+1<Q.e.size() && !stop();++i){
      const gen & c=Q.hi[i];
      if (is_undef(Q.e[i]) || is_undef(Q.e[i+1]) || !(c==Q.lo[i+1])) continue;
      const gen a=lim(f,c,-1),b=lim(f,c,1);
      double l,r,y;
      const char * t="jump";
      if (is_inf(a) || is_inf(b)) t="infinite";
      else if (real(a,l) && real(b,r) && near(l,r)) t=!real(at(f,c),y)?"hole":near(y,l)?"continuous":"point apart";
      if (!any){ lone(AN_SECTION,"Joins"); line(AN_CELLS,"","\1at\t\1left limit\t\1right limit\t",1); }
      any=true;
      m=xop("=",c); m+='\t'; m+=limit_text(a); m+='\t'; m+=limit_text(b); m+="\t\1"; m+=t;
      line(AN_CELLS,"",m); m.clear();
    }
  }
  // symmetry
  if (!kp_){
    double ts[21]={0.37,1.29,2.13,0.61,3.7},c;
    int n=5,ev_=1,od=1,both=0;
    if (pw && deg_) for (int i=0;i<5;++i) ts[i]*=29;
    if (pw){ const pieces Q(f); for (unsigned i=0;i<Q.hi.size() && n<20;++i) if (real(Q.hi[i],c)){ ts[n++]=1.07*mag(c)+0.3; ts[n++]=1.6*mag(c)+0.3; } } // (beyond each join too)
    for (int i=0;i<n;++i){
      double a,b;
      bool da=realat(f,ts[i],a),db=realat(f,-ts[i],b);
      if (da!=db){ ev_=od=0; both=-1; break; }
      if (!da) continue;
      ++both;
      if (mag(a-b)>100*TOL*(1+mag(a))) ev_=0;
      if (mag(a+b)>100*TOL*(1+mag(a))) od=0;
    }
    if (both){
      if (keep) kept_->sym=both<0?4:ev_?1:od?2:3;
      lone(AN_SECTION,"Symmetry");
      line(AN_ROW,ev_?"Even: symmetric about the y-axis":od?"Odd: symmetric about the origin":"Neither even nor odd",m);
    }
  }
  if (stop()) goto done;
  // asymptotes and holes
  if (!kp_){
    lone(AN_SECTION,"Asymptotes");
    std::string va,ho;
    int k=0;
    gen N,D;
    vecteur cn,cd; // their coefficients, the leading ones first
    int q=1; // f is a quotient of polynomials in t, x = t^q (the limits of x^(1/3) took 9 s on the calculator)
    if (rat || (!win_ && !pw && (q=rootdeg(f,1))>1)){
      const gen R=ratnormal(q>1?ev(intpow(f,q)):f,CTX);
      if (rat || rlvarx(R,x).size()<2){
        N=_numer(R,CTX); D=_denom(R,CTX);
        gen a=_symb2poly(makesequence(N,x),CTX),b=_symb2poly(makesequence(D,x),CTX);
        if (a.type==_VECT) cn=*a._VECTptr;
        if (b.type==_VECT) cd=*b._VECTptr;
      }
    }
    if (keep){ an_kept & w=*kept_; w.N=N; w.cn=cn; w.cd=cd; w.q=q; w.L=vecteur(2*B.size(),undef); }
    const bool even=!rat && !win_ && !pw && ev(subst(f,x,-x,false,CTX))==f;
    for (unsigned i=0;i<B.size() && !stop();++i){
      if (dp[i] && !pw) continue; // (1/x, then x^2 from 0 on)
      const bool l=sd[i]!=2 && !empty_iv(B,i), r=sd[i+1]!=2 && !empty_iv(B,i+1);
      if (!l && !r) continue;
      gen L1=undef,L2=undef;
      if (rat && B[i].v.type!=_DOUBLE_){ // its reduced fraction there
        const gen q=ratnormal(at(D,B[i].v),CTX);
        L1=L2=!is_zero(q)?ev(at(N,B[i].v)/q):is_zero(ratnormal(at(N,B[i].v),CTX))?lim(f,B[i].v,1):gen(plus_inf); // ((x^2-2)/(x-sqrt(2)): not reduced)
      }
      else {
        if (l) L1=lim(f,B[i].v,-1);
        if (r && !is_inf(L1)) L2=lim(f,B[i].v,1); // (one infinite side is enough)
      }
      if (keep){ kept_->L[2*i]=L1; kept_->L[2*i+1]=L2; }
      double a,b;
      if (is_inf(L1) || is_inf(L2) || (B[i].v.type==_DOUBLE_ && (l?real(L1,a):real(L2,a)) && mag(a)>1e6)){ // (a pole found in decimals)
        if (per_ && B[i].d>=hi_-TOL) continue;
        item(va,per_?family("=",B[i].v):xop("=",B[i].v));
      }
      else if (l && r && !dp[i] && real(L1,a) && real(L2,b) && near(a,b)) item(ho,point(B[i].v,L1));
    }
    if (!va.empty()){ line(AN_ROW,"Vertical",va); ++k; }
    if (!win_){ // at infinity: y = L, or y = m x + c
      std::string side[2];
      const char * kind[2]={0,0};
      if (cn.size() && cd.size()){
        const int e=int(cn.size())-int(cd.size());
        gen M=ev(cn[0]/cd[0]),C=0;
        if (e<=0){ side[0]=yeq(e?gen(0):M); kind[0]="Horizontal"; }
        else if (e==q && cd.size()+q>2 && dep(ev(f-M*x))){ // f-M x is again a quotient: its limit C (a line itself: no asymptote)
          bool ok=cd.size()>1 || q>1;
          for (int i=1;i<=q && ok;++i){ // the coefficients over D's degree, then the one at it
            const gen c=ratnormal(cn[i]-(i<(int)cd.size()?gen(M*cd[i]):gen(0)),CTX);
            if (i<q) ok=is_zero(c); else C=ratnormal(c/cd[0],CTX);
          }
          if (ok){ side[0]=yeq(ev(M*x+C)); kind[0]="Slant"; }
        }
        for (int s=1;s>=0;--s) if (s?true:sd[0]!=2){ side[s]=side[0]; kind[s]=kind[0]; } else kind[s]=0;
        if (sd[sd.size()-1]==2) kind[1]=0;
      }
      else for (int s=0;s<2 && !stop();++s){
        if (s && even && !root5(f)){ side[1]=side[0]; kind[1]=kind[0]; if (keep){ an_kept & w=*kept_; w.inf[1]=w.inf[0]; w.M[1]=-w.M[0]; w.C[1]=w.C[0]; } continue; }
        if (sd[s?sd.size()-1:0]==2 || (!s && root5(f))) continue;
        const gen inf=s?plus_inf:minus_inf;
        const gen f=pw?piece(*f_,inf,0):*f_;
        if (!dep(f)){ if (keep) kept_->inf[s]=f; continue; } // (a last piece that is a number)
        gen L=lim(f,inf,0);
        double d;
        if (keep) kept_->inf[s]=L;
        if (real(L,d)){ side[s]=yeq(L); kind[s]="Horizontal"; continue; }
        if (!is_inf(L)) continue;
        gen M=lim(ev(f/x),inf,0);
        if (!real(M,d) || near(d,0)) continue;
        gen C=lim(ev(f-M*x),inf,0);
        if (!real(C,d)) continue;
        { // (f is the line itself out there, a line or abs(x): no asymptote)
          gen r=ev(f-M*x-C);
          double a,b;
          if (realat(r,s?37.3:-37.3,a) && realat(r,s?91.7:-91.7,b) && mag(a)<100*TOL && mag(b)<100*TOL) continue;
        }
        side[s]=yeq(ev(M*x+C)); kind[s]="Slant";
        if (keep){ kept_->M[s]=M; kept_->C[s]=C; }
      }
      const unsigned l0=out.size();
      if (kind[0] && kind[1] && side[0]==side[1]){ line(AN_ROW,kind[0],side[0]); ++k; }
      else for (int s=0;s<2;++s) if (kind[s]){ // the side: as x -> oo, as x -> -oo
        std::string t=side[s];
        t+="\n\1as\n"; t+=P(x); t+=s?"->oo":"->-oo"; // (math: the text faces have no arrow, no infinity)
        line(AN_ROW,kind[s],t,AN_SPACE); ++k;
      }
      if (keep) kept_->far.assign(out.begin()+l0,out.end());
    }
    if (!ho.empty()){ line(AN_ROW,"Hole",ho); ++k; }
    if (!k) lone(AN_ROW,"None");
  }
  if (stop()) goto done;
  // the first and the second derivative: their sign charts
  for (int o=1;o<=2 && !stop();++o){
    gen d=pw?steps_pw_value(symbolic(at_derive,makesequence(o==1?f:d1,x)),CTX):ev(derive(o==1?f:rat || rlvarx(d1n,x).size()<2?d1n:d1,x,CTX)), dn; // (f' a quotient, of an antiderivative or a log: from it simplified, else its f'' kept every root and took 2 minutes)
    ctx_=contextptr; var_=&x;
    if (pw && (!ispw(d) || pieces(d).e.empty())){ // (one number for all of it)
      if (dep(d) || is_undef(d)){ m.clear(); break; }
      dn=d;
    }
    else if (pw){ vecteur w=*d._SYMBptr->feuille._VECTptr; for (unsigned i=1;i<w.size();i+=2) w[i]=nice(w[i],false); if (w.size()&1) w.back()=nice(w.back(),false); d=dn=symbolic(at_piecewise,gen(w,_SEQ__VECT)); }
    else dn=nice(d,false);
    const gen dx=dn;
    if (o==1) d1=d;
    if (!pw && taille(dn,100)<100){ gen fd=TIMED("factor",_factor(dn,CTX)); if (taille(fd,200)<=2*taille(dn,200)+4) dn=fd; } // (factored: its sign is read off)
    if (o==1) d1n=dn;
    lone(AN_SECTION,o==1?"Slope":"Concavity");
    gen sh=pw?backv(dn):dn;
    if (!pw && (deg_ || turn_) && !kp_){ // (as Degrees has it: pi*cos(x)/180)
      angle_radian(!deg_,CTX);
      df=ev(derive(df,X,CTX)); sh=nice(df,false);
      if (taille(sh,100)<100){ gen fd=_factor(sh,CTX); if (taille(fd,200)<(deg_?taille(sh,200):2*taille(sh,200)+5)) sh=fd; } // (cos(x)*pi/180 otherwise)
      df=sh;
      angle_radian(true,CTX);
    }
    { std::string t=o==1?"f'(":"f''("; t+=P(x); t+=")="; t+=P(linargs(sh)); line(AN_ROW,"",t); }
    if (is_zero(dn)){
      lone(AN_ROW,o==1?"Constant: no extrema":"No concavity"); break;
    }
    pts C, Q=B;
    vecteur fs;
    if (!pw && numfactors(dn,fs)){ EACH(it,fs) fzeros(*it,C); }
    else zeros(d,C);
    if (!rat) edges(d,C); // (a quotient's: where f has none)
    for (unsigned i=0;i<C.size();){ // in the domain
      double y;
      if (defat(f,C[i].v) && interior(B,sd,C[i].d) && !(pw && real(at(d,C[i].v),y) && mag(y)>1000*TOL)) ++i; // (a smooth join is none)
      else C.erase(C.begin()+i);
    }
    for (unsigned i=0;i<C.size();++i) add(Q,C[i].v,C[i].d);
    if (o==1){
      for (unsigned i=0;i<C.size();++i)item(m,xop("=",C[i].v));
      rown("Critical numbers",m); m.clear();
    }
    std::vector<signed char> s;
    std::vector<char> qp;
    chart(d,Q,s,&qp);
    if (stop()) break;
    if (keep){
      an_ord & w=kept_->o[o-1];
      w.dx=dx; w.sh=sh; w.d=d; w.fs=fs; w.C=C; w.Q=Q; w.s=s; w.qp=qp; w.tn.assign(Q.size(),0);
      kept_->n=o;
    }
    std::vector<char> qm(qp); // the intervals merged across these points (concavity: not across a cusp)
    if (o==2) for (unsigned i=0;i<Q.size();++i) if (!defat(d1,Q[i].v)) qm[i]=0;
    std::vector<char> jump(Q.size(),0); // f jumps there: no interval goes on across it
    if (pw) for (unsigned i=0;i<Q.size();++i){
      double y,l,r;
      const gen e=piece(f,Q[i].v,0);
      if (is_undef(e) && qp[i] && real(at(f,Q[i].v),y) && !(real(lim(f,Q[i].v,-1),l) && real(lim(f,Q[i].v,1),r) && near(l,y) && near(r,y))){ jump[i]=1; qm[i]=0; }
    }
    for (int c=1;c>=-1;c-=2){
      m=runs(Q,s,qm,c,false,n);
      line(AN_ROW,o==1?(c>0?"Increasing":"Decreasing"):(c>0?"Concave up":"Concave down"),n?m:std::string("\1nowhere"),AN_CUP);
    }
    m.clear();
    // where the sign changes (a period's window: its end is its start)
    std::string mx,mn;
    for (int i=0;i<(int)Q.size();++i){
      if (!qp[i] || (per_ && Q[i].d>=hi_-TOL)) continue;
      const signed char a=beside(Q,s,i,-1),b=beside(Q,s,i,1);
      if (a==2 || b==2) continue;
      signed char up=a;
      if (jump[i]){ // its value against those close by
        double y,l,r; const double h=1e-3*(1+mag(Q[i].d));
        if (o==2 || !real(at(f,Q[i].v),y) || !realat(f,Q[i].d-h,l) || !realat(f,Q[i].d+h,r) || !((y>=l && y>=r) || (y<=l && y<=r)) || (!a && near(l,y)) || (!b && near(r,y))) continue; // (flat beside it: no extremum)
        up=y>=l && y>=r?1:-1;
      }
      else if (a==b || !a || !b) continue;
      const gen fq=at(f,Q[i].v);
      if (keep) kept_->o[o-1].tn[i]=o==2?2:up;
      if (kp_){ kp(o==2?4:up>0?2:3,Q[i].v,fq); continue; }
      std::string t=point(Q[i].v,fq);
      if (o==2) item(m,t);
      else item(up>0?mx:mn,t);
    }
    if (o==1){
      lone(AN_SECTION,"Extrema");
      if (!mx.empty()) line(AN_ROW,"Local max",mx);
      if (!mn.empty()) line(AN_ROW,"Local min",mn);
      if (mx.empty() && mn.empty()) lone(AN_ROW,"None");
    }
    else rown("Inflection points",m);
    m.clear();
  }
 done:
  zm_=0;
  back(en);
  return stop()?"Stopped":0;
}
void analyze_zeros(const gen & g0,const gen & x,double lo,double hi,bool edg,vecteur & out,GIAC_CONTEXT){
  ctx_=contextptr;
  gen xx=x,g=g0;
  var_=&xx; per_=0;
  win_=lo<hi;
  Env en;
  env(en,win_);
  gen un;
  turn_=unit(g,un); unit_=&un;
  if (deg_ || turn_) g=turned(g,turn_?X/un:X);
  double k=1;
  if (turn_) real(un,k);
  lo_=lo*k; hi_=hi*k;
  pts v;
  zeros(g,v);
  if (edg) edges(g,v);
  for (unsigned i=0;i<v.size();++i) out.push_back(backx(v[i].v));
  back(en);
}
const char * analyze_points(const gen & f,std::vector<an_pt> & pts,gen & per,GIAC_CONTEXT){
  std::vector<an_line> out;
  kp_=&pts; kper_=&per; per=0;
  const char * r=analyze_of(f,out,contextptr);
  kp_=0; kper_=0;
  for (unsigned i=0;i<pts.size();++i) pts[i].y=nice(pts[i].y); // (3/4, as the report)
  return r;
}
gen radians_of(const gen & f,const gen & x,GIAC_CONTEXT){
  ctx_=contextptr;
  gen xx=x;
  var_=&xx; turn_=false;
  return turned(f,xx);
}
