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
  std::string t=pr(c);
  if (is(c,at_and) && arg(c).type==_VECT && arg(c)._VECTptr->size()==2){ // a<=x and x<=b: a<=x<=b
    const gen p=arg(c,0),q=arg(c,1);
    t=pr(p)+" and "+pr(q);
    if (arg(q,0)==X && (arg(p,0)==X || arg(p,1)==X)){
      const char * const o=is(q,at_inferieur_strict)?"<":"<=";
      t=pr(arg(p,0)==X?arg(p,1):arg(p,0))+o+pr(X)+o+pr(arg(q,1));
    }
  }
  t=(*ivdom_?ivdom_+std::string(" and "):std::string("domain: "))+t; // (the result page draws it as math)
  if (t.size()<sizeof ivdom_) strcpy(ivdom_,t.c_str());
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
static NOINL gen iv_less(const gen & R,const gen & B){ return R.is_pow() || (R.is_plus() && !lop(R,at_pow).empty())?ev(R-B):ratn(R-B); } // ((x-1)^2+2 as it is)
static NOINL gen iv_exp(const gen & R){ // e^R; x*ln(10): 10^x
  const vecteur l=lop(R,at_ln);
  if (l.size()==1 && !dep(l[0])){ const gen q=ratn(R/l[0]); if (lop(q,at_ln).empty()) return symb_pow(arg(l[0]),q); }
  return ev(SYM(at_exp,R));
}
static bool ivodd_; // a cube root was taken: giac's is not real for a negative number, the app's is
// f(y) = R solved for y; undef: not found (why: appmsg_, where that is known)
static NOINL gen iv_solve(gen E,const gen & y){
  gen R=X;
  const gen t(idn("t__i"));
  { const vecteur l=lop(E,at_exp); // (e^(2y)+e^y: (e^y)^2+e^y, one thing)
    gen b=undef;
    EACH(it,l) if (dep(*it,y) && (is_undef(b) || is_strictly_greater(ratn(arg(b)/arg(*it)),1,CTX))) b=*it;
    if (!is_undef(b)) EACH(it,l){ const gen q=ratn(arg(*it)/arg(b)); if (q.type==_INT_ && q.val>1) E=subst(E,*it,symb_pow(b,q),true,CTX); }
  }
  for (int turn=0;turn<12;++turn){
    if (E==y) return R;
    gen u=undef; // the one thing with y in it
    const vecteur l=lvar(E);
    EACH(it,l) if (dep(*it,y)){ if (!is_undef(u)) return undef; u=*it; }
    if (is_undef(u)) return undef;
    if (!(E==u)){ // a fraction in u
      const gen q=rn(sub(E,u,t)),N=nmr(q),Q=dnm(q);
      gen T=t,* const ov=var_;
      if (dep(q,y)) return undef;
      var_=&T; vecteur n=coeffs(N),d=coeffs(Q); var_=ov;
      if (!dep(N,t)) n=vecteur(1,N);
      if (!dep(Q,t)) d=vecteur(1,Q);
      if (n.empty() || d.empty()) return undef;
      const int dn=n.size()-1,dd=d.size()-1,m=dn>dd?dn:dd;
      gen h=0,a,b,c=0,e; // (a (u-h)^m + b)/(c (u-h)^m + e)
      if (!dd && m>1){ // a polynomial: a (u-h)^m + b
        a=ratn(n[0]/d[0]); h=ratn(-n[1]/(m*n[0])); e=1;
        const gen k=ratn(N/Q-a*pow(t-h,m,CTX));
        if (dep(k,t)) return undef;
        b=k;
      }
      else {
        for (int i=0;i<=dn;++i) if (i!=0 && i!=dn && !is_zero(n[i])) return undef;
        for (int i=0;i<=dd;++i) if (i!=0 && i!=dd && !is_zero(d[i])) return undef;
        if (dn && dd && dn!=dd) return undef;
        a=dn?n[0]:gen(0); b=n[dn]; c=dd?d[0]:gen(0); e=d[dd];
      }
      if (!(m&1) && u==y){ // u^2 = (-u)^2
        static char w[96];
        const std::string s1=pr(ratn(h-1)),s2=pr(ratn(h+1));
        appmsg_="Not one-to-one: no inverse";
        if (s1.size()+s2.size()<40){ strcpy(w,("Not one-to-one: f("+s1+") = f("+s2+")").c_str()); appmsg_=w; }
        return undef;
      }
      if (!(m&1) && !is(u,at_exp) && !is(u,at_sqrt)) return undef;
      const bool ex=m==2 && is(u,at_exp) && is_zero(c) && !is_zero(h); // (e^y)^2+e^y: e^y > 0 gives its values
      if (ex){
        if (spos(h)){ appmsg_="Not one-to-one: no inverse"; return undef; }
        iv_where(SYM2(spos(a)?at_superieur_strict:at_inferieur_strict,R,ratn(n[2]/d[0])));
      }
      const gen um=m==1?ev(u-h):symb_pow(iv_sh(u,h),m);
      if (is_zero(c)){
        const gen A=ratn(a/e),B=ratn(b/e);
        gen L=symb_prod(A,um);
        if (is_one(A)) L=um; else if (is_minus_one(A)) L=SYM(at_neg,um);
        if (ivshow_ && !is_zero(h)){ const gen w=is_zero(B)?L:symb_plus(L,B); if (pr(w)!=pr(E)) iv_line(R_IVSQ,w,R); }
        if (!is_zero(B)){ R=iv_less(R,B); iv_line(R_IVMOVE,L,R); }
        if (!is_one(A)){ R=is_minus_one(A)?ratn(-R):iv_fac(ratn(R/A)); iv_line(R_IVDIV,um,R); }
      }
      else {
        gen k=ratn(R*c-a),r=ratn(b-R*e);
        if (pr(r)[0]=='-'){ k=ratn(-k); r=ratn(-r); }
        if (ivshow_){
          S(R_IVMUL,line3("%0=%1*%2",ev(a*um+b),R,txt(par(ev(c*um+e)))));
          iv_line(R_IVCOL,symb_prod(um,k),r);
        }
        R=ratn(r/k);
        if (dep(dnm(R))){ // (x/(1-x), not -x/(x-1))
          gen p=nmr(R),q=dnm(R);
          if (pr(p)[0]=='-' && !p.is_plus()){ p=ratn(-p); q=ratn(-q); }
          R=symb_prod(p,symb_inv(q));
        }
        iv_line(R_IVDIV,um,R);
      }
      if (m>1){
        if (m&1) ivodd_=true; else if (!ex) iv_pos(R);
        const gen k=m==2?ev(SYM(at_sqrt,dnm(R))):gen(0); // (sqrt((4x+1)/4): sqrt(4x+1)/2)
        R=k.type==_INT_ && k.val>1?SYM(at_sqrt,nmr(R))/k:m==2?SYM(at_sqrt,R):symb_pow(R,symb_inv(gen(m)));
        iv_line(m==2?R_QROOT:R_IVROOT,iv_sh(u,h),R);
      }
      if (!is_zero(h)){ R=iv_less(R,ev(-h)); iv_line(R_IVMOVE,u,R); }
      E=u;
      continue;
    }
    // u itself undone
    const gen f=arg(u);
    int r=R_IVFN;
    gen n;
    if (is(u,at_ln)){ E=f; R=iv_exp(R); r=R_DEEXP; }
    else if (is(u,at_exp)){ E=f; R=ev(SYM(at_ln,R)); r=R_GLN; }
    else if (is(u,at_sqrt) || (u.is_pow() && !dep(arg(u,1),y) && ev(2*arg(u,1))==gen(1))){
      iv_pos(R);
      E=is(u,at_sqrt)?f:arg(u,0); R=iv_fac(rn(R*R)); r=R_RSQ;
    }
    else if (u.is_pow() && dep(arg(u,1),y) && !dep(arg(u,0),y)){ // b^y
      E=arg(u,1); R=symb_prod(SYM(at_ln,R),symb_inv(ev(SYM(at_ln,arg(u,0))))); r=R_GLN;
    }
    else if (u.is_pow() && (n=ev(symb_inv(arg(u,1)))).type==_INT_ && n.val>2){ // a cube root, a fourth root
      if (!(n.val&1)) iv_pos(R);
      E=arg(u,0); R=ev(symb_pow(R,n)); r=R_IVPOW;
    }
    else if (is(u,at_atan) || is(u,at_asin) || is(u,at_acos)){
      if (!angle_radian(CTX)){ appmsg_="Set Radians for this one"; return undef; }
      const bool ac=is(u,at_acos);
      const unary_function_ptr * const o=is(u,at_atan)?at_inferieur_strict:at_inferieur_egal;
      iv_where(symb_and(SYM2(o,ac?gen(0):gen(-cst_pi_over_2),R),SYM2(o,R,ac?gen(cst_pi):gen(cst_pi_over_2))));
      E=f; R=SYM(is(u,at_atan)?at_tan:ac?at_cos:at_sin,R);
    }
    else {
      if (is(u,at_abs) || is(u,at_sin) || is(u,at_cos) || is(u,at_tan)) appmsg_="Not one-to-one: no inverse";
      return undef;
    }
    iv_line(r,E,R);
  }
  return undef;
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
  if (f.type==_VECT){ appmsg_="Type a function of x"; return undef; }
  if (!dep(f,v)){ const vecteur ids=lidnt(f); if (ids.size()==1 && evf(ids.front()).type!=_DOUBLE_ && !(ids.front()==y)) v=ids.front(); }
  if (dep(f,y)){ appmsg_="Write f without the letter y"; return undef; }
  var_=&v;
  if (!dep(f,v)) appmsg_="Not one-to-one: no inverse"; // (a constant)
  else {
    const gen F=ev(sub(f,v,y));
    iv0_=symb_equal(y,f);
    iv_line(R_IVSWAP,F,X);
    r=iv_solve(F,y);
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
        appmsg_=up && dn && !has_op(f,*at_inv) && is_zero(dnm(f)-plus_one)?"Not one-to-one: no inverse":"No formula found for the inverse";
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
