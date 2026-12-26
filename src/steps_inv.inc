// invf(f), the Algebra applications' inverse function: y = f(x), x and y swapped, then solved for y one
// operation at a time from the outside in. At each turn f(y) is a fraction in one thing u (y itself, e^y,
// ln(y-1), a root), in u^m; that is undone, then what u is. Every inverse is checked with numbers before it is
// given. Not one-to-one (x^2, |x|, sin): said so, with two x of the same value where that is easy.
static NOINL bool iv_num(const gen & e,const gen & v,double t,double & r){ // e at v = t, a real number
  const gen q=evf(sub(e,v,gen(t)));
  if (q.type!=_DOUBLE_ || !(fabs(q._DOUBLE_val)<1e12)) return false;
  r=q._DOUBLE_val; return true;
}
static const double IVT[]={-7.3,-3.1,-1.9,-0.6,-0.2,0.3,0.45,0.8,1.7,2.6,4.2,8.9}; // the numbers tried
static NOINL void iv_where(const gen & rel){ // a condition on x: solved where that gives one part
  if (is(rel,at_superieur_egal)){ // (e^x >= 0: always)
    bool all=true;
    double a;
    for (unsigned i=0;all && i<sizeof IVT/sizeof *IVT;++i) all=iv_num(arg(rel,0),X,IVT[i],a) && a>=0;
    if (all) return;
  }
  const gen s=solv(rel,X);
  const gen c=s.type==_VECT && s._VECTptr->size()==1 && (rel_of(s._VECTptr->front()) || is(s._VECTptr->front(),at_and))?s._VECTptr->front():rel;
  std::string t;
  if (is(c,at_and) && arg(c).type==_VECT && arg(c)._VECTptr->size()==2){ // a<=x and x<=b: a<=x<=b
    const gen p=arg(c,0),q=arg(c,1),a=arg(p,0);
    const bool l=a==X;
    t=arg(q,0)==X && (l || arg(p,1)==X)?str3(is(q,at_inferieur_strict)?"%0<%1<%2":"%0<=%1<=%2",l?arg(p,1):a,X,arg(q,1)):str3("%0 and %1",p,q);
  }
  else t=pr(c);
  const unsigned k=strlen(ivdom_);
  t.insert(0,k?" and ":"domain: "); // (the result page draws it as math)
  if (k+t.size()<sizeof ivdom_) strcpy(ivdom_+k,t.c_str());
}
static bool ivshow_; // the steps are written, not the answer alone
static NOINL void iv_pos(const gen & R){ iv_where(SYM2(at_superieur_egal,R,0)); } // R >= 0
static NOINL void iv_line(int r,const gen & a,const gen & b){ if (ivshow_) S(r,SYM2(at_equal,a,b)); }
static NOINL gen iv_sh(const gen & u,const gen & h){ return is_zero(h)?u:symb_plus(u,ev(-h)); } // u-h, as written
static NOINL gen iv_fac(const gen & g){ // factored where that gives a power, (x-1)^2, and no new roots (3-x^2)
  const gen r=fac(g);
  const vecteur l=lop(r,at_pow);
  EACH(it,l) if (!dep(*it)) return g; // (a root of a number is a power too)
  return l.empty() || !lop(r,at_sqrt).empty()?g:r;
}
static NOINL gen iv_less(const gen & R,const gen & B){ return R.is_pow() || (R.is_plus() && has_op(R,*at_pow))?evs(R,B):rats(R,B); } // ((x-1)^2+2 as it is)
static NOINL gen iv_exp(const gen & R){ // e^R; x*ln(10): 10^x
  const vecteur l=lop(R,at_ln);
  if (l.size()==1 && !dep(l[0])){ const gen q=ratq(R,l[0]); if (!has_op(q,*at_ln)) return symb_pow(arg(l[0]),q); }
  return ev(SYM(at_exp,R));
}
static bool ivodd_; // a cube root was taken: giac's is not real for a negative number, the app's is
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
// f(y) = R solved for y, in R (x at first); false: not found (why: appmsg_, where that is known)
static NOINL bool iv_solve(gen E,const gen & y,gen & R){
  const gen t(idn("t__i"));
  { const vecteur l=lop(E,at_exp); // (e^(2y)+e^y: (e^y)^2+e^y, one thing)
    gen b=undef;
    EACH(it,l) if (dep(*it,y) && (is_undef(b) || is_strictly_greater(ratq(arg(b),arg(*it)),1,CTX))) b=*it;
    if (!is_undef(b)) EACH(it,l){ const gen q=ratq(arg(*it),arg(b)); if (q.type==_INT_ && q.val>1) E=subst(E,*it,symb_pow(b,q),true,CTX); }
  }
  for (int turn=0;turn<12;++turn){
    if (E==y) return true;
    gen u=undef; // the one thing with y in it
    { const vecteur l=lvar(E);
      EACH(it,l) if (dep(*it,y)){ if (!is_undef(u)) return false; u=*it; }
    }
    if (is_undef(u)) return false;
    if (!(E==u)){ // a fraction in u
      const gen q=rn(sub(E,u,t)),N=nmr(q),Q=dnm(q);
      if (dep(q,y)) return false;
      vecteur n,d;
      iv_co(N,t,n); iv_co(Q,t,d);
      if (n.empty() || d.empty()) return false;
      const int dn=n.size()-1,dd=d.size()-1,m=dn>dd?dn:dd;
      gen h=0,a,b,c=0,e=1; // (a (u-h)^m + b)/(c (u-h)^m + e)
      if (!dd && m>1){ // a polynomial: a (u-h)^m + b
        a=ratq(n[0],d[0]); h=ratq(-n[1],m*n[0]);
        b=rats(q,a*pow(t-h,m,CTX));
        if (dep(b,t)) return false;
      }
      else {
        if (!iv_two(n) || !iv_two(d) || (dn && dd && dn!=dd)) return false;
        if (dn) a=n[0];
        if (dd) c=d[0];
        b=n[dn]; e=d[dd];
      }
      const bool odd=m&1,ue=is(u,at_exp);
      if (!odd && u==y){ // u^2 = (-u)^2
        static char w[96];
        const std::string s=str3("Not one-to-one: f(%0) = f(%1)",rats(h,1),ratn(h+1));
        if (s.size()>=65) return iv_not();
        strcpy(w,s.c_str());
        return iv_why(w);
      }
      if (!odd && !ue && !is(u,at_sqrt)) return false;
      const bool hz=is_zero(h),ex=m==2 && ue && is_zero(c) && !hz; // (e^y)^2+e^y: e^y > 0 gives its values
      if (ex){
        if (spos(h)) return iv_not();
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
        if (dep(q)){ // (x/(1-x), not -x/(x-1))
          if (negp(p) && !p.is_plus()){ p=ratn(-p); q=ratn(-q); }
          R=symb_prod(p,symb_inv(q));
        }
        iv_line(R_IVDIV,um,R);
      }
      if (m>1){
        if (odd) ivodd_=true; else if (!ex) iv_pos(R);
        if (m==2){ // (sqrt((4x+1)/4): sqrt(4x+1)/2)
          const gen k=ev(SYM(at_sqrt,dnm(R)));
          const bool w=k.type==_INT_ && k.val>1;
          R=SYM(at_sqrt,w?nmr(R):R);
          if (w) R=R/k;
        }
        else R=symb_pow(R,symb_inv(gen(m)));
        iv_line(m==2?R_QROOT:R_IVROOT,us,R);
      }
      if (!hz){ R=iv_less(R,evn(h)); iv_line(R_IVMOVE,u,R); }
      E=u;
      continue;
    }
    // u itself undone
    int r=R_IVFN,n=0; // n: u is an n-th root
    gen x;
    E=arg(u);
    if (u.is_pow()){
      E=arg(u,0); x=arg(u,1);
      if (dep(x,y)){ if (dep(E,y)) return false; }
      else { const gen k=ev(symb_inv(x)); if (k.type==_INT_) n=k.val; else if (k==gen(2)) n=2; if (n<2) return false; }
    }
    else if (is(u,at_sqrt)) n=2;
    if (n){ // a square root, a cube root, a fourth root
      if (!(n&1)) iv_pos(R);
      R=n==2?iv_fac(rn(R*R)):ev(symb_pow(R,n)); r=n==2?R_RSQ:R_IVPOW;
    }
    else if (u.is_pow()){ // b^y
      R=symb_prod(SYM(at_ln,R),symb_inv(ev(SYM(at_ln,E)))); E=x; r=R_GLN;
    }
    else if (is(u,at_ln)){ R=iv_exp(R); r=R_DEEXP; }
    else if (is(u,at_exp)){ R=ev(SYM(at_ln,R)); r=R_GLN; }
    else {
      const bool at=is(u,at_atan),ac=is(u,at_acos);
      if (!at && !ac && !is(u,at_asin)) return is(u,at_abs) || is(u,at_sin) || is(u,at_cos) || is(u,at_tan)?iv_not():false;
      if (!angle_radian(CTX)) return iv_why("Set Radians for this one");
      const unary_function_ptr * const o=at?at_inferieur_strict:at_inferieur_egal;
      const gen hp=cst_pi_over_2;
      iv_where(symb_and(SYM2(o,ac?gen(0):-hp,R),SYM2(o,R,ac?gen(cst_pi):hp)));
      R=SYM(at?at_tan:ac?at_cos:at_sin,R);
    }
    iv_line(r,E,R);
  }
  return false;
}
// undef: not this call (or appmsg_)
static NOINL gen iv_(const gen & call,bool show){
  if (!is(call,at_of) || arg(call).type!=_VECT || arg(call)._VECTptr->size()!=2 || !named(arg(call,0),"invf")) return undef;
  appmsg_=0; *ivdom_=0; ivodd_=false; ivshow_=show;
  gen f=arg(call,1);
  if (is(f,at_equal)) f=arg(f,1); // (y=2x+1)
  f=ev(f);
  gen v(idn("x")),* const old=var_,r=undef;
  const gen y(idn("y"));
  if (f.type==_VECT) appmsg_="Type a function of x";
  else if (!dep(f,v)){ const vecteur ids=lidnt(f); if (ids.size()==1 && evf(ids.front()).type!=_DOUBLE_ && !(ids.front()==y)) v=ids.front(); }
  if (!appmsg_ && dep(f,y)) appmsg_="Write f without the letter y";
  if (appmsg_) return undef;
  var_=&v;
  if (!dep(f,v)) iv_not(); // (a constant)
  else {
    const gen F=ev(sub(f,v,y));
    iv0_=symb_equal(y,f);
    iv_line(R_IVSWAP,F,X);
    r=v;
    if (!iv_solve(F,y,r)) r=undef;
    if (!appmsg_){ // f^-1(f(t)) = t at the numbers t where f has a value; a value twice, or up and down: no inverse
      const bool one=lidnt(f).size()==1 || is_undef(r);
      double a,b;
      int n=0,up=0,dn=0;
      int bad=0; // (one alone can be the numbers' own error: e^x near 0)
      for (unsigned i=0;i<sizeof IVT/sizeof *IVT;++i){
        if (!iv_num(f,v,IVT[i],a)) continue;
        if (iv_num(f,v,IVT[i]+1e-3,b)){ if (b>a) ++up; else if (b<a) ++dn; }
        if (is_undef(r)) continue;
        const bool real=iv_num(r,v,a,b);
        if (!real && ivodd_) continue;
        ++n;
        if (!real || fabs(b-IVT[i])>1e-6*(1+fabs(IVT[i]))) ++bad;
      }
      if (one && (is_undef(r) || 3*bad>n || !n)){
        r=undef;
        appmsg_=up && dn && !has_op(f,*at_inv) && is_one(dnm(f))?"Not one-to-one: no inverse":"No formula found for the inverse";
      }
    }
    if (show && !is_undef(r)){
      if (*ivdom_) S(R_IVDOM,txt(ivdom_+8));
      PL(R_IVANS,"f^(-1)*(%0)=%1",X,r);
    }
  }
  var_=old;
  return appmsg_?gen(undef):r;
}
