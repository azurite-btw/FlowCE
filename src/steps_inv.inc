// invf(f), the Algebra applications' inverse function: y = f(x), x and y swapped, then solved for y one
// operation at a time from the outside in. At each turn f(y) is a fraction in one thing u (y itself, e^y,
// ln(y-1), a root), in u^m; that is undone, then what u is. Every inverse is checked with numbers before it is
// given. Not one-to-one (x^2, |x|, sin): said so, with two x of the same value where that is easy; invf(x^2,x>=0):
// f on that interval alone, its values there the inverse's domain. An even power, a quadratic: the sign that fits f.
static NOINL bool iv_num0(const gen & g,double & d){ const gen q=evf(g); if (q.type!=_DOUBLE_) return false; d=q._DOUBLE_val; return true; }
static NOINL gen iv_odd(const gen & g){ // its odd roots real for negative numbers, as the app's are (giac's are not)
  if (g.type==_VECT){ vecteur v=*g._VECTptr; EACHW(it,v) *it=iv_odd(*it); return gen(v,g.subtype); }
  if (g.type!=_SYMB) return g;
  const gen a=iv_odd(arg(g));
  if (g.is_pow() && !dep(arg(g,1))){
    const gen e=ev(arg(g,1)); // (inv(3) too)
    if (e.type==_FRAC && e._FRACptr->den.type==_INT_ && (e._FRACptr->den.val&1)) return symb_pow(symbolic(at_surd,makesequence(a[0],e._FRACptr->den)),e._FRACptr->num);
  }
  return symbolic(g._SYMBptr->sommet,a);
}
static NOINL bool iv_num(const gen & e,const gen & v,double t,double & r){ // e at v = t, a real number
  const gen q=evf(sub(iv_odd(e),v,gen(t)));
  if (q.type!=_DOUBLE_ || !(fabs(q._DOUBLE_val)<1e12)) return false;
  r=q._DOUBLE_val; return true;
}
enum { IVN=12 };
static double IVT[IVN]; // the numbers tried, in order: anywhere, or where f is asked for (invf(x^2,x>=0))
static gen ivlo_,ivhi_; static double ivl_,ivh_; static bool ivlc_,ivhc_; // that interval's ends (undef: none), as numbers (-+IVINF), whether they belong to it
#define IVINF 1e30
static gen ivf_;        // f, of y
static NOINL bool iv_cond(const gen & c,const gen & v){ // x>=0, 0<=x<=3, x>0 and x<2: the ends of the interval
  if (is(c,at_and) && arg(c).type==_VECT){ EACH(it,*arg(c)._VECTptr) if (!iv_cond(*it,v)) return false; return true; }
  if (!rel_of(c) || arg(c).type!=_VECT || arg(c)._VECTptr->size()!=2) return false;
  const bool eq=is(c,at_superieur_egal) || is(c,at_inferieur_egal);
  bool up=is(c,at_superieur_egal) || is(c,at_superieur_strict); // x >= b
  gen p=arg(c,0),b=arg(c,1);
  double d;
  if (rel_of(p)) return iv_cond(p,v) && iv_cond(symbolic(c._SYMBptr->sommet,makesequence(arg(p,1),b)),v); // (0<=x)<=3
  if (!(p==v)){ if (!(b==v)) return false; b=p; up=!up; }
  b=ev(b);
  if (dep(b,v) || !iv_num0(b,d)) return false;
  if (up){ ivlo_=b; ivl_=d; ivlc_=eq; } else { ivhi_=b; ivh_=d; ivhc_=eq; }
  return true;
}
static NOINL bool iv_numbers(){ // IVT; false: an empty interval
  static const double T[]={-7.3,-3.1,-1.9,-0.6,-0.1,0.1,0.45,0.8,1.7,2.6,4.2,8.9},U[]={0.07,0.2,0.3,0.45,0.8,1.1,1.7,2.6,3.3,4.2,6.1,8.9};
  const double a=ivl_,b=ivh_;
  const bool l=a>-IVINF,h=b<IVINF;
  if (!(a<b)) return false;
  for (int i=0;i<IVN;++i) IVT[i]=l && h?a+(b-a)*(i+0.37)/IVN:l?a+U[i]:h?b-U[IVN-1-i]:T[i];
  return true;
}
static NOINL bool ivall(){ return ivl_==-IVINF && ivh_==IVINF; }
static NOINL bool iv_in(double t){ // t belongs to the interval
  return (ivlc_?t>=ivl_:t>ivl_) && (ivhc_?t<=ivh_:t<ivh_);
}
static NOINL int iv_side(const gen & w,const gen & y){ // w where f has a value: 1 never negative, -1 never positive, 0 both
  int p=0,n=0;
  double a,b;
  for (int i=0;i<IVN;++i) if (iv_num(ivf_,y,IVT[i],b) && iv_num(w,y,IVT[i],a)){ if (a>1e-5) ++p; else if (a<-1e-5) ++n; }
  return p && n?0:n?-1:p;
}
static bool ivrange_;   // the domain from f's values: a condition giac would solve wrongly (an odd root of a negative number)
static NOINL void iv_where(const gen & rel0){ // a condition on x: solved where that gives one part
  gen rel=rel0;
  if (pr(iv_odd(rel))!=pr(rel)){
    if (is(rel,at_superieur_egal) && arg(rel,0).is_pow() && is_zero(arg(rel,1))) rel=SYM2(at_superieur_egal,arg(arg(rel,0),0),0); // x^(1/3) >= 0
    else ivrange_=true;
  }
  if (is(rel,at_superieur_egal)){ // (e^x >= 0: always)
    bool all=true;
    double a;
    for (int i=0;all && i<IVN;++i) all=iv_num(arg(rel,0),X,IVT[i],a) && a>=0;
    if (all) return;
  }
  const gen s=solv(rel,X);
  gen c=s.type==_VECT && s._VECTptr->size()==1 && (rel_of(s._VECTptr->front()) || is(s._VECTptr->front(),at_and))?s._VECTptr->front():rel;
  if (is(c,at_and) && arg(c).type==_VECT && arg(c)._VECTptr->size()==2){ // x>=-1/4 and x>=0: x>=0
    const gen p=arg(c,0),q=arg(c,1);
    double a,b;
    if (is(p,at_superieur_egal) && is(q,at_superieur_egal) && arg(p,0)==X && arg(q,0)==X && iv_num0(arg(p,1),a) && iv_num0(arg(q,1),b)) c=a<b?q:p;
  }
  std::string t;
  if (is(c,at_and) && arg(c).type==_VECT && arg(c)._VECTptr->size()==2){ // a<=x and x<=b: a<=x<=b
    const gen p=arg(c,0),q=arg(c,1),a=arg(p,0);
    const bool l=a==X;
    const bool ps=is(p,at_inferieur_strict) || is(p,at_superieur_strict),qs=is(q,at_inferieur_strict); // (0<=x<1)
    t=arg(q,0)==X && (l || arg(p,1)==X)?str3(ps?qs?"%0<%1<%2":"%0<%1<=%2":qs?"%0<=%1<%2":"%0<=%1<=%2",l?arg(p,1):a,X,arg(q,1)):str3("%0 and %1",p,q);
  }
  else t=pr(c);
  const unsigned k=strlen(ivdom_);
  t.insert(0,k?" and ":"domain: "); // (the result page draws it as math)
  if (k+t.size()<sizeof ivdom_) strcpy(ivdom_+k,t.c_str());
}
static bool ivshow_; // the steps are written, not the answer alone
static NOINL void iv_pos(const gen & R){ iv_where(SYM2(at_superieur_egal,R,0)); } // R >= 0
static NOINL void iv_line(int r,const gen & a,const gen & b){ if (!ivshow_) return; if (r==R_DEEXP) S(r,a,b); else S(r,SYM2(at_equal,a,b)); } // (that rule's line is made of two)
static NOINL gen iv_sh(const gen & u,const gen & h){ return is_zero(h)?u:symb_plus(u,ev(-h)); } // u-h, as written
static NOINL gen iv_fac(const gen & g){ // factored where that gives a power, (x-1)^2, and no new roots (3-x^2)
  const gen r=fac(g);
  const vecteur l=lop(r,at_pow);
  bool any=false; // (x+1)^2, not the x^2 of (x+1)(x^2-x+1)
  EACH(it,l){ if (!dep(*it)) return g; any=any || !(arg(*it,0)==X); } // (a root of a number is a power too)
  return !any || !lop(r,at_sqrt).empty()?g:r;
}
static NOINL gen iv_less(const gen & R,const gen & B){ return R.is_pow() || (R.is_plus() && has_op(R,*at_pow))?evs(R,B):rats(R,B); } // ((x-1)^2+2 as it is)
static NOINL gen iv_exp(const gen & R){ // e^R; x*ln(10): 10^x
  const vecteur l=lop(R,at_ln);
  if (l.size()==1 && !dep(l[0])){ const gen q=ratq(R,l[0]); if (!has_op(q,*at_ln)) return symb_pow(arg(l[0]),q); }
  return ev(SYM(at_exp,R));
}
static NOINL gen iv_sq(const gen & R){ // its square: ((sqrt(4x+1)-1)/2)^2 as it is
  const gen r=rn(R*R);
  return lop(r,at_sqrt).empty()?iv_fac(r):gen(symb_pow(R,plus_two));
}
static NOINL bool iv_why(const char * s){ appmsg_=s; return false; }
static NOINL bool iv_not(){ return iv_why("Not one-to-one: no inverse"); }
static NOINL void iv_co(const gen & N,gen t,vecteur & n){ // N's coefficients in t; free of it: N
  gen * const ov=var_;
  var_=&t;
  if (dep(N)) n=coeffs(N); else n=vecteur(1,N);
  var_=ov;
}
static NOINL bool iv_two(const vecteur & n){ // nothing between its first and its last
  for (int i=n.size()-1;--i>0;) if (!is_zero(n[i])) return false;
  return true;
}
// e^y and e^(-y), 4^y and 2^y: all as whole powers of one of them, w
static NOINL bool iv_expos(gen & E,const gen & y){
  vecteur l=lop(E,at_exp),T;
  { const vecteur p=lop(E,at_pow); EACH(it,p) if (dep(arg(*it,1),y)) l.push_back(*it); }
  double k[8],r=0,a,b; // how fast each grows: ln of its value at 1 over that at 0; r: the slowest, w
  gen w;
  EACH(it,l) if (dep(*it,y)){
    const bool ex=is(*it,at_exp);
    gen m,q;
    if (T.size()==8 || (!ex && dep(arg(*it,0),y)) || !is_linear_wrt(ex?arg(*it):arg(*it,1),y,m,q,CTX) || !iv_num(*it,y,0,a) || !iv_num(*it,y,1,b) || !(a>0) || !(b>0)) return false;
    k[T.size()]=b=log(b/a);
    if (T.empty() || fabs(b)<0.999*fabs(r) || (r<0 && b>0 && b<-1.001*r)){ r=b; w=is_zero(q)?*it:ex?SYM(at_exp,ev(m*y)):gen(symb_pow(arg(*it,0),ev(m*y))); }
    T.push_back(*it);
  }
  if (T.size()<2) return false;
  const gen t(idn("t__j"));
  gen G=E;
  for (unsigned i=0;i<T.size();++i){
    a=k[i]/r;
    const int n=int(floor(fabs(a)+0.5));
    if (!n || n>6 || fabs(fabs(a)-n)>1e-4) return false;
    gen p=n==1?t:gen(symb_pow(t,n));
    if (a<0) p=symb_inv(p);
    const gen c=ev(sub(T[i],y,0));
    G=subst(G,T[i],is_one(c)?p:gen(symb_prod(c,p)),true,CTX);
  }
  E=subst(G,t,w,true,CTX);
  return true;
}
// f takes a value twice: said with two such x where they are easy (halves), else found between the numbers tried
static NOINL bool iv_halves(const gen & y){
  static char w[96];
  const gen f=iv_odd(ivf_);
  double v[21];
  for (int i=0;i<21;++i){
    if (!iv_in((i-10)/2.0) || !iv_num(ivf_,y,(i-10)/2.0,v[i])){ v[i]=NAN; continue; }
    for (int j=i-1;j>=0;--j) if (fabs(v[i]-v[j])<=1e-5*fabs(v[i])){ // (the calculator's numbers have 7 digits)
      if (!is_zero(ratn(ev(sub(f,y,ratq(i-10,2))-sub(f,y,ratq(j-10,2)))))) continue; // (e^(x^3) at -5 and -9/2)
      const std::string s=str3("Not one-to-one: f(%0) = f(%1)",ratq(j-10,2),ratq(i-10,2));
      strcpy(w,s.c_str());
      iv_why(w);
      return true;
    }
  }
  return false;
}
static NOINL bool iv_twice(const gen & y){
  if (iv_halves(y)) return true;
  double g[IVN],a,b;
  for (int i=0;i<IVN;++i) if (!iv_num(ivf_,y,IVT[i],g[i])) g[i]=NAN;
  int left=3;
  const double E=1e-4; // (apart for sure: flat stretches differ by the numbers' own error)
  for (int i=0;i<IVN && left;++i) for (int j=i+1;j+1<IVN && left;++j){
    const double p=g[j]-g[i],q=g[j+1]-g[i],e=E*(1+fabs(g[i]));
    if (!((p<-e && q>e) || (p>e && q<-e))) continue; // (NAN: neither)
    double lo=IVT[j],hi=IVT[j+1];
    const bool up=g[j]<g[i];
    --left;
    for (int k=0;k<40;++k){ a=(lo+hi)/2; if (!iv_num(ivf_,y,a,b)) break; ((b<g[i])==up?lo:hi)=a; }
    if (iv_num(ivf_,y,lo,b) && fabs(b-g[i])<1e-5*(1+fabs(g[i])) && fabs(lo-IVT[i])>1e-3){ iv_not(); return true; } // (not a pole)
  }
  return false;
}
static NOINL bool iv_fits(const gen & r,const gen & u,const gen & y){ // r (of x) is u (of y) where x = f(y)
  int n=0;
  double a,b,c;
  for (int i=0;i<IVN;++i) if (iv_num(ivf_,y,IVT[i],a) && iv_num(u,y,IVT[i],b)){
    ++n;
    if (!iv_num(r,X,a,c) || fabs(c-b)>1e-3*(1+fabs(b))) return false;
  }
  return n>0;
}
// A u^2 + B u + C = 0 (of x): u by the quadratic formula, the sign that fits f; undef: neither
static NOINL gen iv_quad(const gen & u,const gen & A,const gen & B,const gen & C,const gen & y){
  const gen b=ratn(B/plus_two),D=ratn(b*b-A*C),k=ev(SYM(at_sqrt,dnm(D)));
  const bool w=k.type==_INT_ && k.val>1; // (sqrt((x^2+4)/4): sqrt(x^2+4)/2)
  const gen S=SYM(at_sqrt,w?nmr(D):D);
  iv_line(R_IVQUAD,symb_plus(symb_plus(evs(A*symb_pow(u,plus_two),0),evm(B,u)),C),0);
  for (int s=1;s>=-1;s-=2){
    const gen q=w?k:gen(1),p=ratn(-b*q),r=ratq(s>0?symb_plus(p,S):evs(p,S),ratn(A*q));
    if (iv_fits(r,u,y)){ iv_line(R_QFORM,u,r); return r; }
  }
  return undef;
}
static NOINL bool iv_only(const gen & e,const gen & t,const gen & y){ // a fraction in t, without y
  if (dep(e,y)) return false;
  const vecteur l=lvar(e);
  EACH(it,l) if (!(*it==t) && dep(*it,t)) return false;
  return true;
}
static NOINL void iv_ready(gen & E,const gen & y,const gen & R){ // written so that y is in one thing, where a rule does that
  { const vecteur l=lop(E,at_exp); // e^(2y^3)+e^(y^3): (e^(y^3))^2+e^(y^3), one thing
    gen b=undef;
    EACH(it,l) if (dep(*it,y) && (is_undef(b) || is_strictly_greater(ratq(arg(b),arg(*it)),1,CTX))) b=*it;
    if (!is_undef(b)) EACH(it,l){ const gen q=ratq(arg(*it),arg(b)); if (q.type==_INT_ && q.val>1) E=subst(E,*it,symb_pow(b,q),true,CTX); }
  }
  if (has_op(E,*at_sinh) || has_op(E,*at_cosh) || has_op(E,*at_tanh)){ E=ev(_hyp2exp(E,CTX)); iv_line(R_IVONE,E,R); }
  { const vecteur l=lop(E,at_abs); // |y| where y >= 0
    EACH(it,l) if (const int k=iv_side(arg(*it),y)) E=ev(subst(E,*it,k>0?arg(*it):gen(symb_neg(arg(*it))),true,CTX));
    if (l.size()) iv_line(R_IVSIDE,E,R);
  }
  { const vecteur l=lop(E,at_ln); // ln(y)+ln(y+1): ln(y(y+1))
    int n=0;
    EACH(it,l) n+=dep(*it,y);
    if (n>1){ const gen c=_lncollect(E,CTX); if (lop(c,at_ln).size()==1 && !(c==E)){ E=c; iv_line(R_IVLOG,E,R); } }
  }
  if (iv_expos(E,y)) iv_line(R_IVONE,E,R);
}
static NOINL bool iv_pick(const gen & E,const gen & y,gen & u,gen & o){ // the one thing with y in it; a second one
  const gen t(idn("t__i"));
  u=o=undef;
    { const vecteur l=lop(E,at_pow); // ((y-1)/(y+2))^3: the power, not multiplied out
      EACH(it,l) if (arg(*it,1).type==_INT_ && arg(*it,1).val>1 && dep(arg(*it,0),y) && !(arg(*it,0)==y)){
        gen m,q;
        if ((!is_linear_wrt(arg(*it,0),y,m,q,CTX) || (arg(*it,1).val&1) || iv_side(arg(*it,0),y)) && iv_only(sub(E,*it,t),t,y)){ u=*it; break; }
      }
    }
    if (is_undef(u)){
      const vecteur l=lvar(E);
      EACH(it,l) if (dep(*it,y)){ if (!is_undef(o)) return false; if (is_undef(u)) u=*it; else o=*it; }
      if (o==y){ o=u; u=y; }
    }
  return !is_undef(u);
}
static NOINL int iv_root(gen & E,const gen & y,const gen & o,gen & R){ // y and o, a root of it: 1: written with o alone; 2: solved; 0: neither
  const gen t(idn("t__i"));
  int n=is(o,at_sqrt)?2:0;
  if (o.is_pow()){ const gen k=ev(symb_inv(arg(o,1))); if (k.type==_INT_ && k.val>1) n=k.val; }
  if (!n) return 0;
  const gen L=o.is_pow()?arg(o,0):arg(o);
  const gen G=sub(E,o,t);
  gen m,q;
  if (is_linear_wrt(L,y,m,q,CTX)){ // y+sqrt(y): (sqrt(y))^2+sqrt(y)
    E=subst(ev(sub(G,y,(pow(t,n,CTX)-q)/m)),t,o,true,CTX);
    iv_line(R_IVONE,E,R);
    return 1;
  }
  gen g,p; // y+sqrt(y^2+1): the root alone, squared
  if (n!=2 || !is_linear_wrt(G,t,g,p,CTX) || dep(g,y)) return 0;
  const gen W=ratq(evs(R,p),g);
  iv_line(R_IVMOVE,o,W);
  vecteur c;
  iv_co(evx(nmr(ratn(W*W-L))),y,c);
  if (c.size()<2 || c.size()>3) return 0;
  iv_line(R_RSQ,L,evx(W*W));
  const gen r=c.size()==2?ratq(-c[1],c[0]):iv_quad(y,c[0],c[1],c[2],y);
  if (is_undef(r)) return 0;
  if (c.size()==2) iv_line(R_IVCOL,y,r);
  iv_pos(ratn(sub(W,y,r)));
  R=r;
  return 2;
}
static NOINL int iv_quads(gen & E,const gen & u,const gen & y,gen & R,const vecteur & n,const vecteur & d,int m){ // e^y-1/e^y, y^4-2y^2: a quadratic in u or in u^(m/2); 2: it is not
  const int dn=n.size()-1,dd=d.size()-1,h=m/2;
  if (m&1) return dd?0:2;
  gen C[3];
  for (int i=0;i<=m;++i){
    const gen c=ratn((i<=dn?n[dn-i]:gen(0))-R*(i<=dd?d[dd-i]:gen(0)));
    if (i%h==0) C[i/h]=c;
    else if (!is_zero(c)) return dd?0:2;
  }
  const gen w=h==1?u:gen(symb_pow(u,h)),r=iv_quad(w,C[2],C[1],C[0],y);
  if (is_undef(r)) return 0;
  R=r; E=w;
  return 1;
}
static NOINL void iv_take(gen & R,const gen & us,int m,int side,bool say){ // us^m = R: us
  const gen D=dnm(R);
  if (is_one(nmr(R)) && dep(D)) R=symb_inv(m==2?SYM(at_sqrt,D):gen(symb_pow(D,symb_inv(gen(m))))); // 1/sqrt(x)
  else if (m==2){ // (sqrt((4x+1)/4): sqrt(4x+1)/2)
    const gen k=ev(SYM(at_sqrt,D));
    const bool w=k.type==_INT_ && k.val>1;
    R=SYM(at_sqrt,w?nmr(R):R);
    if (w) R=R/k;
  }
  else R=symb_pow(R,symb_inv(gen(m)));
  if (say && ivshow_) S(R_IVSIDE,SYM2(side<0?at_inferieur_egal:at_superieur_egal,us,0));
  if (side<0) R=ev(-R);
  iv_line(m==2?R_QROOT:R_IVROOT,us,R);
}
static NOINL bool iv_frac(gen & E,const gen & u,const gen & y,gen & R){ // E, a fraction in u: u
  const gen t(idn("t__i"));
  const gen q=rn(sub(E,u,t)),N=nmr(q),Q=dnm(q);
  if (dep(q,y)) return false;
  vecteur n,d;
  iv_co(N,t,n); iv_co(Q,t,d);
  if (n.empty() || d.empty()) return false;
  const int dn=n.size()-1,dd=d.size()-1,m=dn>dd?dn:dd;
  if (dd || (!(m&1) && m>2 && !is_zero(n[m/2]))){
    const int k=dd && iv_two(n) && iv_two(d) && (!dn || dn==dd)?2:iv_quads(E,u,y,R,n,d,m);
    if (k<2) return k;
  }
  gen h=0,a,b,c=0,e=1; // (a (u-h)^m + b)/(c (u-h)^m + e)
  if (!dd && m>1){ // a polynomial: a (u-h)^m + b
    a=ratq(n[0],d[0]); h=ratq(-n[1],m*n[0]);
    b=rats(q,a*pow(t-h,m,CTX));
    if (dep(b,t)) return false;
  }
  else {
    if (dn) a=n[0];
    if (dd) c=d[0];
    b=n[dn]; e=d[dd];
  }
  const bool odd=m&1,ue=is(u,at_exp) || (u.is_pow() && dep(arg(u,1),y));
  int side=1; // the sign of u-h
  if (!odd && (!ue || spos(h)) && !(is(u,at_sqrt) && is_zero(h))) side=iv_side(ev(u-h),y);
  if (!side && u==y && ivall()){ // u^2 = (-u)^2
    static char w[96];
    const std::string s=str3("Not one-to-one: f(%0) = f(%1)",rats(h,1),ratn(h+1));
    if (s.size()>=65) return iv_not();
    strcpy(w,s.c_str());
    return iv_why(w);
  }
  if (!side) return iv_twice(y),false;
  const bool hz=is_zero(h),ex=m==2 && ue && is_zero(c) && !hz; // (e^y)^2+e^y: e^y > 0 gives its values
  if (ex && !spos(h)){
    iv_where(SYM2(spos(a)?at_superieur_strict:at_inferieur_strict,R,ratq(n[2],d[0])));
  }
  const gen us=iv_sh(u,h),um=m==1?evs(u,h):symb_pow(us,m);
  if (is_zero(c)){
    const gen A=ratq(a,e),B=ratq(b,e);
    const bool one=is_one(A),neg=is_minus_one(A),bz=is_zero(B);
    const gen L=one?um:neg?SYM(at_neg,um):symb_prod(A,um);
    if (!hz){ const gen w=bz?L:symb_plus(L,B); if (pr(w)!=pr(E)) iv_line(R_IVSQ,w,R); }
    if (!bz){ R=iv_less(R,B); iv_line(R_IVMOVE,L,R); }
    if (!one){ R=neg?ratn(-R):iv_fac(ratq(R,A)); iv_line(R_IVDIV,um,R); }
  }
  else {
    gen k=rats(R*c,a),r=rats(b,R*e);
    if (negp(r)){ k=ratn(-k); r=ratn(-r); }
    if (ivshow_) PL(R_IVMUL,"%0=%1*#2",ev(a*um+b),R,ev(c*um+e));
    iv_line(R_IVCOL,symb_prod(um,k),r);
    R=ratq(r,k);
    gen p=nmr(R),q=dnm(R);
    if (dep(q)){ // (x/(1-x), not -x/(x-1); (3-4x)/(5x+2) as it is)
      if (negp(p) && (!p.is_plus() || pr(q).find('-')!=std::string::npos)){ p=ratn(-p); q=ratn(-q); }
      R=symb_prod(p,symb_inv(q));
    }
    iv_line(R_IVDIV,um,R);
  }
  if (m>1){
    if (!odd && !ex && (hz || u==y)) iv_pos(R); // (sqrt(y)+1/2: what sqrt(y) is, next)
    iv_take(R,us,m,side,!odd && (u==y || side<0));
  }
  if (!hz){ R=iv_less(R,evn(h)); iv_line(R_IVMOVE,u,R); }
  E=u;
  return true;
}
static NOINL void iv_log(gen & R,const gen & b){ // R's logarithm in base b: -ln(x)/ln(3) for 1/3
  const gen l=ev(SYM(at_ln,b));
  const bool neg=num(l)<0;
  R=symb_prod(SYM(at_ln,R),symb_inv(neg?ev(-l):l));
  if (neg) R=symb_neg(R);
}
static NOINL bool iv_undo(gen & E,const gen & u,const gen & y,gen & R){ // u itself undone
  int r=R_IVFN,n=0; // n: u is an n-th root
  gen x;
  E=arg(u);
  if (u.is_pow()){
    E=arg(u,0); x=arg(u,1);
    if (dep(x,y)){ if (dep(E,y)) return false; }
    else if (x.type==_INT_ && x.val>1){ // (...)^3, (...)^2
      const int side=x.val&1?1:iv_side(E,y);
      if (!side) return false;
      if (!(x.val&1)) iv_pos(R);
      R=x.val==2?SYM(at_sqrt,R):symb_pow(R,symb_inv(x));
      if (side<0) R=ev(-R);
      iv_line(x.val==2?R_QROOT:R_IVROOT,E,R);
      return true;
    }
    else { const gen k=ev(symb_inv(x)); if (k.type==_INT_) n=k.val; else if (k==gen(2)) n=2; if (n<2) return false; }
  }
  else if (is(u,at_sqrt)) n=2;
  if (n && E.is_pow() && !dep(arg(E,0),y) && num(arg(E,0))>0){ E=symb_prod(x,arg(E,1)); x=arg(arg(u,0),0); n=0; iv_log(R,x); r=R_GLN; } // (1/2)^(y/5), read as ((1/2)^y)^(1/5)
  else if (n){ // a square root, a cube root, a fourth root
    if (!(n&1)) iv_pos(R);
    R=is(R,at_exp)?iv_exp(ev(n*arg(R))):n==2?iv_sq(R):ev(symb_pow(R,n)); r=n==2?R_RSQ:R_IVPOW;
  }
  else if (u.is_pow()){ // b^y
    iv_log(R,E); E=x; r=R_GLN;
  }
  else if (is(u,at_ln)){ R=iv_exp(R); r=R_DEEXP; }
  else if (is(u,at_exp)){ R=ev(SYM(at_ln,R)); r=R_GLN; }
  else {
    const bool at=is(u,at_atan),ac=is(u,at_acos);
    if (!ivall() && angle_radian(CTX) && (is(u,at_sin) || is(u,at_cos) || is(u,at_tan))){ // (its main part; elsewhere the check says no)
      R=SYM(is(u,at_sin)?at_asin:is(u,at_cos)?at_acos:at_atan,R);
      iv_line(r,E,R);
      return true;
    }
    if (!at && !ac && !is(u,at_asin)) return is(u,at_abs) || is(u,at_sin) || is(u,at_cos) || is(u,at_tan)?iv_not():false;
    if (!angle_radian(CTX)) return iv_why("Set Radians for this one");
    const unary_function_ptr * const o=at?at_inferieur_strict:at_inferieur_egal;
    const gen hp=cst_pi_over_2;
    iv_where(symb_and(SYM2(o,ac?gen(0):-hp,R),SYM2(o,R,ac?gen(cst_pi):hp)));
    R=SYM(at?at_tan:ac?at_cos:at_sin,R);
  }
  iv_line(r,E,R);
  return true;
}
// f(y) = R solved for y, in R (x at first); false: not found (why: appmsg_, where that is known)
static NOINL bool iv_solve(gen E,const gen & y,gen & R){
  iv_ready(E,y,R);
  for (int turn=0;turn<12;++turn){
    if (E==y) return true;
    gen u,o; // the one thing with y in it; a second one
    if (!iv_pick(E,y,u,o)) return false;
    if (!is_undef(o)){ // y and a root of it
      const int k=u==y?iv_root(E,y,o,R):0;
      if (k==1) continue;
      return k;
    }
    if (!(E==u)){ // a fraction in u
      if (!iv_frac(E,u,y,R)) return false;
      continue;
    }
    if (!iv_undo(E,u,y,R)) return false;
  }
  return false;
}
// f where it was asked for goes one way only: its values lie between those at the interval's ends
static NOINL bool iv_range(const gen & y){ // false: not so, f has a gap in there
  double p=0,q=0,d;
  int up=0,dn=0;
  for (int i=0;i<IVN;++i){
    { const gen e=evf(sub(iv_odd(ivf_),y,gen(IVT[i]))); if (e.type!=_DOUBLE_ || e._DOUBLE_val!=e._DOUBLE_val) return false; d=e._DOUBLE_val; } // (e^79: a value too)
    if (i){ if (d>q) ++up; else if (d<q) ++dn; } else p=d;
    q=d;
  }
  if (up && dn) return false;
  gen v[2];
  bool in[2];
  for (int i=0;i<2;++i){
    const gen & e=i?ivhi_:ivlo_;
    in[i]=!is_undef(e) && (i?ivhc_:ivlc_);
    v[i]=is_undef(e)?undef:ev(sub(ivf_,y,e));
    if (is_undef(e) || !iv_num0(v[i],d)){ in[i]=false; v[i]=_limit(is_undef(e)?makesequence(ivf_,y,i?plus_inf:minus_inf):makesequence(ivf_,y,e,i?-1:1),CTX); }
    if (is_undef(v[i]) || !(is_inf(v[i]) || iv_num0(v[i],d))) return false;
    if (!is_inf(v[i])) v[i]=ratn(v[i]);
  }
  const int l=q>p?0:1,h=1-l;
  *ivdom_=0;
  std::string t;
  if (!is_inf(v[l])) t=is_inf(v[h])?str3(in[l]?"%0>=%1":"%0>%1",X,v[l]):str3(in[l]?in[h]?"%0<=%1<=%2":"%0<=%1<%2":in[h]?"%0<%1<=%2":"%0<%1<%2",v[l],X,v[h]);
  else if (!is_inf(v[h])) t=str3(in[h]?"%0<=%1":"%0<%1",X,v[h]);
  if (t.size() && t.size()+9<sizeof ivdom_){ strcpy(ivdom_,"domain: "); strcat(ivdom_,t.c_str()); }
  return true;
}
// undef: not this call (or appmsg_)
static NOINL gen iv_(const gen & call,bool show){
  if (!is(call,at_of) || arg(call).type!=_VECT || arg(call)._VECTptr->size()!=2 || !named(arg(call,0),"invf")) return undef;
  appmsg_=0; *ivdom_=0; ivshow_=show;
  gen f=arg(call,1),c=undef;
  ivlo_=ivhi_=undef; ivl_=-IVINF; ivh_=IVINF; ivrange_=false;
  if (f.type==_VECT && f.subtype==_SEQ__VECT && f._VECTptr->size()==2){ c=arg(call,1)[1]; if (is_undef(c)) c=0; f=arg(call,1)[0]; } // (x^2,x>=0)
  if (is(f,at_equal)) f=arg(f,1); // (y=2x+1)
  f=ev(f);
  gen v(idn("x")),* const old=var_,r=undef;
  const gen y(idn("y"));
  if (f.type==_VECT) appmsg_="Type a function of x";
  else if (!dep(f,v)){ const vecteur ids=lidnt(f); if (ids.size()==1 && evf(ids.front()).type!=_DOUBLE_ && !(ids.front()==y)) v=ids.front(); }
  if (!appmsg_ && dep(f,y)) appmsg_="Write f without the letter y";
  if (appmsg_) return undef;
  if (!is_undef(c) && !iv_cond(c,v)) return iv_why("Type where f is taken like x>=0 or 0<=x<=3"),undef;
  if (!iv_numbers()) return iv_why("No x is in there"),undef;
  var_=&v;
  if (!dep(f,v)) iv_not(); // (a constant)
  else {
    const gen F=ev(sub(f,v,y));
    iv0_=is_undef(c)?symb_equal(y,f):txt(str3("%0=%1,%2",y,f,c));
    ivf_=F;
    iv_line(R_IVSWAP,F,X);
    r=v;
    if (!iv_solve(F,y,r)) r=undef;
    if (!appmsg_){ // f^-1(f(t)) = t at the numbers t where f has a value; a value twice, or up and down: no inverse
      const bool one=lidnt(f).size()==1 || is_undef(r);
      double a,b;
      int n=0,up=0,dn=0;
      int bad=0; // (one alone can be the numbers' own error: e^x near 0)
      for (int i=0;i<IVN;++i){
        if (!iv_num(f,v,IVT[i],a)) continue;
        if (iv_num(f,v,IVT[i]+1e-3,b)){ // (too flat for the numbers: nothing to learn there)
          if (!(fabs(b-a)>1e-7*(1+fabs(a)))) continue;
          if (b>a) ++up; else ++dn;
        }
        if (is_undef(r)) continue;
        const bool real=iv_num(r,v,a,b);
        ++n;
        if (!real || fabs(b-IVT[i])>1e-4*(1+fabs(IVT[i]))) ++bad;
      }
      if (one && !is_undef(r) && iv_halves(y)) r=undef; // (x-sqrt(x))
      else if (one && (is_undef(r) || 3*bad>n || !n)){
        r=undef;
        if (!iv_twice(y)) appmsg_=up && dn && !has_op(f,*at_inv) && is_one(dnm(f))?"Not one-to-one: no inverse":"No formula found for the inverse";
      }
    }
    if (!is_undef(r) && (!ivall() || ivrange_) && !iv_range(y)){ r=undef; appmsg_=ivall()?"No formula found for the inverse":"f has a gap in there: take one side of it"; }
    if (show && !is_undef(r)){
      if (*ivdom_) S(R_IVDOM,txt(ivdom_+8));
      PL(R_IVANS,"f^(-1)*(%0)=%1",X,r);
    }
  }
  var_=old;
  return appmsg_?gen(undef):r;
}
