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
#ifdef HOSTGIAC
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
static NOINL gen at(const gen & g,const gen & v){ return hasroot(v,true,false)?evalf(subst(g,X,evalf(v,1,CTX),false,CTX),1,CTX):ev(subst(g,X,v,false,CTX)); }
static NOINL double mag(double d){ return d<0?-d:d; }
// g's value as a real number (false: undefined, complex, infinite)
static NOINL bool real(const gen & g,double & d){
  gen z=evalf(g,1,CTX);
  if (z.type==_INT_){ d=z.val; return true; }
  if (z.type!=_DOUBLE_) return false;
  d=z._DOUBLE_val;
  return d-d==0;
}
static NOINL bool realat(const gen & g,double t,double & d){ return real(subst(g,X,gen(t),false,CTX),d); }
// g depends on x
static NOINL bool dep(const gen & g){ return depend(g,*X._IDNTptr); }

// ---------------------------------------------------------------- degrees
// With Degrees set, f is studied in radians all the same: sin(a) of degrees is sin(a pi/180), and with a
// sin, cos or tan of x, x is counted in half turns of pi (x = 180 u/pi, u written x): the windows, the
// periods and the zeros stay multiples of pi. What is shown is turned back: a point u is 180 u/pi.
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
static NOINL void kp(int kind,const gen & x,const gen & y){ if (kp_){ an_pt p; p.kind=(unsigned char)kind; p.x=backx(x); p.y=backv(y); kp_->push_back(p); } }
// g at the point v is a real number (not 1/ln(0) or exp(-1/0), 0 for giac: no logarithm's argument
// or denominator is 0; nor at a pole of tan found in decimals: huge, not infinite)
static NOINL bool defat(const gen & g,const gen & v){
  static const unary_function_ptr * const fs[]={at_ln,at_log10,at_inv,at_tan};
  double d;
  if (!real(at(g,v),d)) return false;
  for (int i=0;i<4;++i){
    const vecteur w=lop(g,fs[i]);
    EACH(it,w) if (dep(*it) && (i<3?is_zero(at(it->_SYMBptr->feuille,v)):real(at(*it,v),d) && mag(d)>1e5)) return false;
  }
  return true;
}
// the limit of g at p (dir: -1 left, 1 right, 0 both)
static NOINL gen lim(const gen & g,const gen & p,int dir){ return limit(g,*X._IDNTptr,p,dir,CTX); }
static bool near(double a,double b){ return mag(a-b)<=100*TOL*(1+mag(a)); }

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
  bool bare=false,fn=false;
  EACH(it,k){ if (*it==X || isroot(*it)) bare=true; else fn=true; }
  return bare && fn;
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
  if (!simple0(g,z)){ if (win_ && (mixed(g) || kinds(g)>1)) numroots(turn_?notan(g):g,z); else if (!noexact(g) && !never0(g)) solve0(g,z); }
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
static NOINL void line(int kind,const char * text,const std::string & m,int sep=AN_COMMA){
  an_line l; l.kind=kind; l.sep=sep; l.text=text; l.math=m;
  out_->push_back(l);
}
// a line with no math (a section's title: DOMAIN, or a row of text only: None)
static NOINL void lone(int kind,const char * text){ line(kind,text,std::string()); }
// a row of the report, "none" when its list m is empty (x-intercepts: none)
static NOINL void rown(const char * text,const std::string & m,int sep=AN_COMMA){ line(AN_ROW,text,m.empty()?std::string("\1none"):m,sep); }
static NOINL void item(std::string & m,const std::string & s){ if (!m.empty()) m+='\n'; m+=s; }
static NOINL std::string P(const gen & g){ return g.print(CTX); }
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

const char * analyze_of(const gen & f0,std::vector<an_line> & out,GIAC_CONTEXT){
  if (contains(eval(f0,1,contextptr),at_piecewise)) return "Not for a piecewise function yet";
  ctx_=contextptr; out_=&out;
#ifdef HOSTGIAC
  if (getenv("ANDEG")) angle_radian(false,CTX);
#endif
  gen f=f0;
  if (f.is_symb_of_sommet(at_equal)) f=f._SYMBptr->feuille[1]; // y = ..., f(x) = ...
  f=ev(f);
  const gen fe=f; // (as shown: x^3-3*x, not (x^3)-(3*x) as typed)
  if (f.type==_VECT || f.type==_STRNG || is_undef(f)) return "Type a function of x";
  vecteur ids=lidnt(f);
  gen x=0;
  EACH(it,ids) if (evalf(*it,1,CTX).type!=_DOUBLE_){ if (!is_zero(x) && *it!=x) return "Only one letter, please"; x=*it; }
  if (is_zero(x)) return "Type a function of x";
  var_=&x; f_=&f;
  f=realroots(f);
  Env en;
  env(en,true);
  gen df=f; // (Degrees: f as typed, for the derivatives shown)
  gen un;
  turn_=unit(f,un); unit_=&un;
  if (deg_ || turn_) f=turned(f,turn_?X/un:X);
  ends_=false;
  // the window
  bool trig;
  gen per=period(f,trig), wlo=0, whi=0;
  per_=is_zero(per)?0:&per;
  if (kper_) *kper_=backx(per);
  win_=trig;
  if (trig){
    if (per_){ wlo=0; whi=per; }
    else {
      int k=2; // (2 pi, or less where it turns too fast: pi/2 for sin(x^3))
      double w=6.28318530717959;
      while (k>-3 && (bent(f,w)>0.6 || (turn_ && huge_at(f,w)))){ --k; w/=2; }
      if (k==-3){ back(en); return "Oscillates too fast"; } // (sin(1/x), sin(ln(x)))
      whi=ev(k>0?k*cst_pi:cst_pi/(1<<(1-k))); wlo=ev(-whi);
    }
    real(wlo,lo_); real(whi,hi_);
  }
  wlo_=&wlo; whi_=&whi;
  all_trig_sol(win_,CTX);
  std::vector<zmem> zm; zm_=&zm;
  const bool rat=rlvarx(f,x).size()<2; // a quotient of polynomials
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
  // intercepts
  lone(AN_SECTION,"Intercepts");
  {
    double y;
    const gen f0_=inwin(0)?at(f,0):undef;
    if (inwin(0) && defat(f,0) && real(f0_,y)){ line(AN_ROW,"y-intercept",point(0,f0_)); kp(1,0,f0_); }
    else rown("y-intercept",std::string());
    pts Z;
    zeros(f,Z);
    for (unsigned i=0;i<Z.size();++i) if ((defat(f,Z[i].v) && real(at(f,Z[i].v),y) && mag(y)<=1000*TOL) || (Z[i].v.type==_DOUBLE_ && steep(f,Z[i].d))){ item(m,point(Z[i].v,0)); kp(0,Z[i].v,0); }
    rown("x-intercepts",m); m.clear();
  }
  // symmetry
  if (!kp_){
    static const double ts[]={0.37,1.29,2.13,0.61,3.7};
    int ev_=1,od=1,both=0;
    for (int i=0;i<5;++i){
      double a,b;
      bool da=realat(f,ts[i],a),db=realat(f,-ts[i],b);
      if (da!=db){ ev_=od=0; both=1; break; }
      if (!da) continue;
      ++both;
      if (mag(a-b)>100*TOL*(1+mag(a))) ev_=0;
      if (mag(a+b)>100*TOL*(1+mag(a))) od=0;
    }
    if (both){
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
    if (rat || (!win_ && (q=rootdeg(f,1))>1)){
      const gen R=ratnormal(q>1?ev(intpow(f,q)):f,CTX);
      if (rat || rlvarx(R,x).size()<2){
        N=_numer(R,CTX); D=_denom(R,CTX);
        gen a=_symb2poly(makesequence(N,x),CTX),b=_symb2poly(makesequence(D,x),CTX);
        if (a.type==_VECT) cn=*a._VECTptr;
        if (b.type==_VECT) cd=*b._VECTptr;
      }
    }
    const bool even=!rat && !win_ && ev(subst(f,x,-x,false,CTX))==f;
    for (unsigned i=0;i<B.size() && !stop();++i){
      if (dp[i]) continue;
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
      double a,b;
      if (is_inf(L1) || is_inf(L2) || (B[i].v.type==_DOUBLE_ && (l?real(L1,a):real(L2,a)) && mag(a)>1e6)){ // (a pole found in decimals)
        if (per_ && B[i].d>=hi_-TOL) continue;
        item(va,per_?family("=",B[i].v):xop("=",B[i].v));
      }
      else if (l && r && real(L1,a) && real(L2,b) && near(a,b)) item(ho,point(B[i].v,L1));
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
        if (s && even && !root5(f)){ side[1]=side[0]; kind[1]=kind[0]; continue; }
        if (sd[s?sd.size()-1:0]==2 || (!s && root5(f))) continue;
        const gen inf=s?plus_inf:minus_inf;
        gen L=lim(f,inf,0);
        double d;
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
      }
      if (kind[0] && kind[1] && side[0]==side[1]){ line(AN_ROW,kind[0],side[0]); ++k; }
      else for (int s=0;s<2;++s) if (kind[s]){ // the side: as x -> oo, as x -> -oo
        std::string t=side[s];
        t+="\n\1as\n"; t+=P(x); t+=s?"->oo":"->-oo"; // (math: the text faces have no arrow, no infinity)
        line(AN_ROW,kind[s],t,AN_SPACE); ++k;
      }
    }
    if (!ho.empty()){ line(AN_ROW,"Hole",ho); ++k; }
    if (!k) lone(AN_ROW,"None");
  }
  if (stop()) goto done;
  // the first and the second derivative: their sign charts
  for (int o=1;o<=2 && !stop();++o){
    gen d=ev(derive(o==1?f:rat?d1n:d1,x,CTX)), dn=nice(d,false);
    if (o==1) d1=d;
    if (taille(dn,100)<100){ gen fd=TIMED("factor",_factor(dn,CTX)); if (taille(fd,200)<=2*taille(dn,200)+4) dn=fd; } // (factored: its sign is read off)
    if (o==1) d1n=dn;
    lone(AN_SECTION,o==1?"Slope":"Concavity");
    gen sh=dn;
    if ((deg_ || turn_) && !kp_){ // (as Degrees has it: pi*cos(x)/180)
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
    if (numfactors(dn,fs)){ EACH(it,fs) fzeros(*it,C); }
    else zeros(d,C);
    if (!rat) edges(d,C); // (a quotient's: where f has none)
    for (unsigned i=0;i<C.size();){ // in the domain
      if (defat(f,C[i].v) && interior(B,sd,C[i].d)) ++i;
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
    std::vector<char> qm(qp); // the intervals merged across these points (concavity: not across a cusp)
    if (o==2) for (unsigned i=0;i<Q.size();++i) if (!defat(d1,Q[i].v)) qm[i]=0;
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
      if (a==2 || b==2 || a==b || !a || !b) continue;
      const gen fq=at(f,Q[i].v);
      if (kp_){ kp(o==2?4:a>0?2:3,Q[i].v,fq); continue; }
      std::string t=point(Q[i].v,fq);
      if (o==2) item(m,t);
      else item(a>0?mx:mn,t);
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
