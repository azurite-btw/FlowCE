// steps_dn.inc - included by steps.cc: the differential equations giac leaves, or answers in a form no book has: Bernoulli's,
// exact ones (with a factor in x or y alone where that makes them exact), y'=f(y/x), and a y''+b y'+c y=g(x). One run writes
// the steps and finds the solutions; the answer (steps_de_value) is that run's too, its steps thrown away.
static const gen * dn_in_; // the problem: its desolve (at_desolve itself would not quote y')
static NOINL gen dn_call(const gen & q,const gen & x,const gen & y){ return symbolic(dn_in_->_SYMBptr->sommet,makesequence(q,x,y)); }
static NOINL gen dn_int(const gen & f,gen & x){ // an integral as part of the work; undef: none
  if (!dep(f,x)) return symb_prod(f,x);
  return de_int(norm(f),x);
}
static NOINL gen dn_tidy(const gen & g){ const gen r=expand(g,CTX); return is_undef(r) || taille(r,400)>taille(g,400)?g:r; } // (2*x^2/2: x^2)
static NOINL gen dn_noabs(gen I){ const vecteur as=lop(I,at_abs); EACH(it,as) I=sub(I,*it,arg(*it)); return I; }
// s(x) solves y'=F, with c_0 any number: at a few x (one real value at least)
static NOINL bool dn_ok(const deq & e,const gen & s){
  const bool im=is(s,at_equal); // (F(x,y)=C1: at y between 1 and 2)
  const gen C(idn("c_0"));
  gen r;
  if (im){ const gen f=arg(s,0)-arg(s,1); r=sub(D(f,e.x)+D(f,e.y)*e.F,e.y,1.37*e.x+gen(0.8)); }
  else r=D(s,e.x)-sub(e.F,e.y,s);
  static const signed char cs[]={7,-13,60,-60,127,-127}; // (tenths: the root in y is real for some)
  int n=0;
  for (int i=0;i<18 && n<3;++i){
    const gen v=evd(sub(sub(r,C,gen(cs[i%6]*(i<6?0.1:4.))),e.x,e.ic?e.x0+gen(0.03*(i+1)):gen(0.35+0.11*(i%7))));
    if (v.type!=_DOUBLE_ || !(std::fabs(v._DOUBLE_val)<1e6)) continue;
    if (std::fabs(v._DOUBLE_val)>1e-4) return false;
    ++n;
  }
  return n>0;
}
// y'=g(x)h(y) whose solutions giac has not (all of): the integrals of dy/h(y) and g(x) dx, left as they are
static NOINL bool dn_sep(deq & e,vecteur & out){
  if (is_undef(e.h) || !dep(e.h,e.y)) return false;
  const gen l=norm(rn(1/e.h)),r=norm(e.g);
  S(R_DESEP,symb_prod(l,txt("d"+pr(e.y))),symb_prod(r,txt("d"+pr(e.x))));
  const gen L=de_int(l,e.y),R=dn_int(r,e.x);
  if (is_undef(L) || is_undef(R)) return false;
  gen c=idn("c_0");
  if (e.ic){ c=smp(sub(L,e.y,e.y0)-sub(R,e.x,e.x0)); if (!finv(c)) return false; }
  S(R_DECON,L,de_plus(R,e.ic?c:txt(de_K_)));
  out.push_back(symb_equal(L,de_plus(R,c)));
  return dn_ok(e,out[0]);
}
// the first order equation e1 for the letter u (e1.F, its point), solved with its own steps: its solutions
static NOINL vecteur dn_first(const gen & F,const gen & x,const gen & u,bool ic,const gen & x0,const gen & u0){
  gen q=symb_equal(SYM2(at_derive,u,x),F);
  if (ic) q=makevecteur(q,symb_equal(symb_of(u,x0),u0));
  const gen in=dn_call(q,x,u);
  deq e;
  vecteur v;
  if (!de_read(in,e)) return v;
  gen * const old=var_;
  var_=&e.x;
  const size_t m=mark();
  ++depth_;
  bool ok=de_run(e,in);
  if (ok) v=de_sols(e,de_giac(e,in));
  else { cut(m); ok=dn_sep(e,v); }
  --depth_;
  var_=old;
  if (!ok){ cut(m); v.clear(); }
  return v;
}
static NOINL bool dn_done(const deq & e,vecteur & out){ EACH(it,out) if (!dn_ok(e,*it)) return false; return !out.empty(); }
static NOINL bool dn_bernoulli(deq & e,vecteur & out){ // y'+P y=Q y^n
  gen & y=e.y;
  const gen T=EF("%1*diff(#0/%1,%1)",e.F,y);
  if (is_zero(T) || (e.ic && is_zero(e.y0))) return false;
  const gen m=EF("-%1*diff(#0,%1)/(#0)",T,y); // (1-n)
  if ((m.type!=_INT_ && m.type!=_FRAC) || is_zero(m)) return false;
  const gen Q=EF("-(#0)/#2*%1^#2",T,y,m),P=EF("#0*%1^(-#2)-(#3)/%1",Q,y,m,e.F),n=1-m;
  if (dep(Q,y) || dep(P,y)) return false;
  const gen un(idn("u")),u=e.x==un || y==un?gen(idn("w")):un;
  PL(R_DNBER,"%0'&1=#2*%0^#3",y,ev(P*y),Q,n);
  PL(R_DNBDIV,"%0'*%0^#3&1=%2",y,ev(P*symb_pow(y,m)),Q,-n);
  PL(R_DNLET,"%0=%1^#2,%0'=#2*%1^#3*%1'",u,y,m,-n);
  const gen p=EF("#0*#1",m,P),q=EF("#0*#1",m,Q);
  PL(R_DNLIN,"%0'&1=%2",u,ev(p*u),q);
  const vecteur us=dn_first(ev(q-p*u),e.x,u,e.ic,e.x0,e.ic?ev(symb_pow(e.y0,m)):gen(0));
  if (us.size()!=1 || is(us[0],at_equal)) return false;
  const gen U=rn(_lin(us[0],CTX)); // (exp(2x)*exp(-2x): 1)
  PL(R_DNBACK,"%0^#1=%2",y,m,sub(U,gen(idn("c_0")),txt(de_K_)));
  const bool neg=spos(-m),ev2=m.type==_INT_ && !(m.val&1);
  const gen w=neg?rn(1/U):U,a=neg?gen(-m):m; // y^a=w
  const gen r=is_one(a)?w:a==gen(2)?ev(SYM(at_sqrt,w)):ev(symb_pow(w,symb_inv(a)));
  if (!ev2 || !e.ic || num(e.y0)>0) out.push_back(r);
  if (ev2 && (!e.ic || num(e.y0)<0)) out.push_back(ev(-r));
  if (!e.ic) de_pair(out,false);
  return dn_done(e,out);
}
static NOINL bool dn_exact(deq & e,vecteur & out){ // M dx+N dy=0
  gen & x=e.x,& y=e.y,M=e.M,N=e.N,a;
  static const char FORM[]="#0*d%2+#1*d%3=0";
  for (int i=0;;++i){
    a=EF("diff(%0,%3)-diff(%1,%2)",M,N,x,y);
    if (is_zero(a)) break;
    if (i==1) return false;
    if (e.std || !finv(M)){ M=nmr(-e.F); N=dnm(-e.F); }
    // a factor in x alone, or y alone
    const gen px=EF("(diff(%0,%3)-diff(%1,%2))/(#1)",M,N,x,y),py=EF("(diff(%1,%2)-diff(%0,%3))/(#0)",M,N,x,y);
    const bool inx=!dep(px,y);
    if (!inx && dep(py,x)) return false;
    const gen & v=inx?x:y,& p=inx?px:py,mu=dn_noabs(EF("exp(integrate(%0,%1))",p,v));
    if (has_op(mu,*at_integrate)) return false;
    PL(R_DNFORM,FORM,M,N,x,y);
    if (!is_one(mu)) PL(R_DNMU,"exp(integrate(%0,%1))=%2",p,v,mu);
    M=EF("#0*#1",M,mu); N=EF("#0*#1",N,mu);
  }
  PL(R_DNMUL,FORM,M,N,x,y);
  const gen My=ratn(D(M,y));
  PL(R_DNTEST,"diff(%0,%1)=%2",M,y,My); PL(R_ALINE,"diff(%0,%1)=%2",N,x,My);
  gen A=dn_int(M,x);
  if (is_undef(A)) return false;
  A=dn_tidy(A);
  PL(R_DNPHI,"F=%0+k(%1)",A,y);
  const gen k1=EF("#0-diff(%1,%2)",N,A,y);
  if (dep(k1,x)) return false;
  PL(R_DNK,"%0+k'(%1)=%2",EF("diff(%0,%1)",A,y),y,N); PL(R_ALINE,"k'(%0)=%1",y,k1);
  const gen k=is_zero(k1)?gen(0):dn_int(k1,y);
  if (is_undef(k)) return false;
  const gen F=dn_tidy(ev(A+k));
  gen c=idn("c_0");
  if (e.ic){
    c=sub(sub(F,x,e.x0),y,e.y0); c=EF("%0",c);
    if (!finv(c)) return false;
    PL(R_DEIC,"C=%0",c);
  }
  out.push_back(symb_equal(F,c));
  return dn_done(e,out);
}
static NOINL bool dn_homog(deq & e,vecteur & out){ // y'=f(y/x): y=v x, x v'=f(v)-v
  const gen v(idn("v"));
  if (e.x==v || e.y==v) return false;
  const gen g=EF("%0-%1",dn_noabs(EF("%0",sub(e.F,e.y,e.x*v))),v); // (sqrt(x^2+y^2)=|x| sqrt(1+v^2): x > 0)
  if (dep(g,e.x) || (e.ic && is_zero(e.x0))) return false;
  PL(R_DNHOM,"%0'=%1",e.y,e.F);
  PL(R_DNLET,"%0=%1*%2,%0'=%1+%2*%1'",e.y,v,e.x);
  PL(R_DNLIN,"%0*%1'=%2",e.x,v,g);
  const vecteur vs=dn_first(ratn(g/e.x),e.x,v,e.ic,e.x0,e.ic?ev(e.y0/e.x0):gen(0));
  if (vs.size()>2) return false;
  EACH(it,vs) out.push_back(is(*it,at_equal)?sub(*it,v,e.y/e.x):ev(*it*e.x)); // (left as F(v,x)=C1: v=y/x put back)
  return dn_done(e,out);
}
// a y''+b y'+c y=g: y_p with letters for the numbers, by the kinds of terms in g (a polynomial, e^(ax), sin(bx), cos(bx))
static NOINL gen dn_left(const deq2 & e,gen y){
  gen r=0;
  for (unsigned i=0;i<e.k.size();++i){ if (i) y=D(y,e.x); r=r+e.k[i]*(e.ce?pow(e.x,int(i),CTX)*y:y); }
  return ev(r);
}
static NOINL int dn_times(const deq2 & e,const gen & r){ // how many times r solves the characteristic equation
  gen p=0;
  for (unsigned i=0;i<e.k.size();++i) p=p+e.k[i]*pow(X,int(i),CTX);
  int m=0;
  for (;m<7 && is_zero(smp(ev(sub(p,X,r))));++m) p=D(p,X);
  return m;
}
static NOINL gen dn_primes(const deq2 & e){ // a*y''+b*y'+c*y
  gen r=0;
  for (int i=e.k.size()-1;i>=0;--i){ gen t=i?txt(pr(e.y)+std::string(i,'\'')):e.y; if (e.ce && i) t=symb_prod(symb_pow(e.x,i),t); r=r+e.k[i]*t; }
  return ev(r);
}
static NOINL gen dn_one(const gen & t,const unary_function_ptr * o,gen & p){ // o's argument in the term t over x, taken out of p; undef: two of them
  const vecteur w=lop(t,o);
  if (w.empty()) return 0;
  const gen k=ratn(arg(w[0])/X);
  if (w.size()>1 || dep(k) || !(ratn(t/w[0])==ratn(sub(t,w[0],1)))) return undef; // (w[0] a factor once: not 1/cos(x))
  p=sub(p,w[0],1);
  return k;
}
static NOINL int dn_kind(const gen & t,gen & al,gen & be){ // the degree of the polynomial in it; -1: another kind
  gen p=t;
  al=dn_one(t,at_exp,p); be=dn_one(t,at_sin,p);
  const gen c=dn_one(t,at_cos,p);
  if (is_undef(al) || is_undef(be) || is_undef(c) || !(is_zero(be) || is_zero(c)) || !polyf(nmr(p)) || dep(dnm(p))) return -1;
  if (is_zero(be)) be=c;
  return !is_zero(be) && !angle_radian(CTX)?-1:deg(p);
}
static NOINL gen dn_coeffs(const deq2 & e){ // the particular solution; undef: g is of another kind
  vecteur t; flat(at_plus,evx(has_op(e.g,*at_pow)?_tlin(e.g,CTX):e.g),t); // (cos(x)^2: 1/2+cos(2x)/2)
  gen Y=0;
  if (!PU_){ PU_=new vecteur; PD_=new vecteur; }
  while (!t.empty()){
    gen al,be,a2,b2,g=0,T=0;
    int n=dn_kind(t[0],al,be);
    for (unsigned j=0;j<t.size();){ // the terms of its kind together
      const int k=dn_kind(t[j],a2,b2);
      if (k<0) return undef;
      if (!(a2==al && b2==be)){ ++j; continue; }
      if (k>n) n=k;
      g=g+t[j]; t.erase(t.begin()+j);
    }
    if (n>4) return undef;
    const bool tr=!is_zero(be);
    const gen bx=be*X,c=ev(SYM(at_cos,bx)),sn=ev(SYM(at_sin,bx)),ex=ev(SYM(at_exp,al*X));
    const int s=dn_times(e,al+cst_i*be); // (a root of the characteristic equation: once, twice)
    PU_->clear(); PD_->clear();
    for (int q=0;q<=int(tr);++q){
      gen P=0;
      for (int i=n;i>=0;--i) P=P+unknown()*pow(X,i,CTX);
      T=T+(tr?P*(q?sn:c):P);
    }
    T=symb_prod(symb_prod(s?symb_pow(X,s):gen(1),ex),T);
    S(s?R_DNTRYX:R_DNTRY,symb_equal(e.y,sh(ev(T))));
    const int N=n+3; // the sine as x^N: one polynomial to match
    gen l=dn_left(e,ev(T)),r=g,shown=0;
    for (int i=0;i<2;++i){
      gen & p=i?r:l;
      p=sub(p,ex,1);
      if (tr) p=sub(sub(p,c,1),sn,symb_pow(X,N));
      p=evx(p);
    }
    for (int i=deg(l);i>=0;--i) shown=shown+cof(l,i)*(i>=N?pow(X,i-N,CTX)*sn:tr?pow(X,i,CTX)*c:pow(X,i,CTX));
    S(R_DNPUT,sh(is_zero(al)?ev(shown):symb_prod(ex,ev(shown))),g);
    vecteur val(PU_->size());
    if (!pf_coeffs(r,l,val)) return undef;
    Y=Y+ev(subst(T,*PU_,val,false,CTX));
  }
  return Y;
}
static NOINL gen dn_vary(const deq2 & e,const gen & y1,const gen & y2){ // y_p=u y1+v y2: the constants as functions
  const gen W=EF("#0*diff(%1,%2)-#1*diff(%0,%2)",y1,y2,X);
  if (is_zero(W)) return undef;
  PL(R_DNVARY,"%0=u*%1+v*%2",e.y,y1,y2);
  PL(R_DNWRON,"W=%0",W);
  const gen h=EF("#0/(#1*#2)",e.ce?ev(e.g/pow(X,2)):e.g,e.a,W),f1=EF("-#0*#1",y2,h),f2=EF("#0*#1",y1,h);
  PL(R_DNUV,"u'=%0,v'=%1",f1,f2);
  gen u=dn_int(f1,X),v=dn_int(f2,X);
  if (is_undef(u) || is_undef(v)) return undef;
  u=dn_tidy(u); v=dn_tidy(v);
  PL(R_ALINE,"u=%0,v=%1",u,v);
  const gen Y=expand(ev(u*y1+v*y2),CTX),Z=nrm(Y);
  return taille(Z,400)<taille(Y,400) && !has_i(Z)?Z:Y;
}
static NOINL gen dn_base(const deq2 & e,const gen & r){ return e.ce?ev(symb_pow(e.x,r)):ev(SYM(at_exp,r*e.x)); }
static char dn_why_[40]; // "for k > 0", or empty
// sqrt(D), D's letters > 0 (named in dn_why_ where that matters), sD its sign then; undef: the sign depends on them
static NOINL gen dn_root(const gen & D,int & sD){
  sD=de_sign(D);
  const gen q=dn_noabs(ev(SYM(at_sqrt,fac(sD<0?gen(-D):D))));
  if (!sD){
    sD=1;
    if (pr(q).find("sqrt(")==std::string::npos) return is_zero(smp(q*q-D))?q:gen(undef); // ((a-b)^2)
    std::string w; // (b^2-4c: two real roots where it is positive)
    const gen q4=ratn(D/4),d=is_one(_denom(q4,CTX))?q4:D; // (4-4c: 2 sqrt(1-c))
    const std::string p=pr(positive_first(d));
    for (unsigned i=0;i<p.size();++i) if (p[i]!='*' || (i && isdigit((unsigned char)p[i-1]) && i+1<p.size() && isdigit((unsigned char)p[i+1]))) w+=p[i];
    if (w.size()>24) return undef;
    strcpy(dn_why_,"for "); strcat(dn_why_,w.c_str()); strcat(dn_why_," > 0");
    return ev((d==D?1:2)*SYM(at_sqrt,d));
  }
  std::string w;
  const vecteur ids=lidnt(D);
  EACH(it,ids) if (evd(*it).type!=_DOUBLE_ && de_sign(ev(sub(D,*it,-*it)))!=sD){ if (!w.empty()) w+=", "; w+=pr(*it); }
  if (w.size()>24) return undef;
  if (!w.empty()){ strcpy(dn_why_,"for "); strcat(dn_why_,w.c_str()); strcat(dn_why_," > 0"); }
  return q;
}
// each term with its letters over one denominator: sin(x)/(w^2-1), not 1/(w^2-1)*sin(x)
static NOINL gen d2_terms(const gen & g){
  vecteur t; flat(at_plus,g,t);
  for (iterateur it=t.begin();it!=t.end();++it) *it=ratn(*it);
  return ev(sumof(t));
}
static NOINL bool d2_run(deq2 & e,vecteur & out){
  const gen C1(idn("c_0")),C2(idn("c_1")),r(idn("r"));
  bool let=false;
  { const vecteur ids=lidnt(makevecteur(e.k,e.g)); EACH(it,ids) let=let || (*it!=e.x && evd(*it).type!=_DOUBLE_); }
  const vecteur C(makevecteur(C1,C2)),K(makevecteur(txt("C1"),txt("C2")));
  const gen b=e.ce?ratn(e.b-e.a):e.b,L=e.ce?ev(SYM(at_ln,e.x)):e.x; // (x^r=e^(r*ln(x)))
  const gen Dc=EF("$1^2-4*#0*#2",e.a,b,e.c),h=ratn(-b/(2*e.a)); // the roots: h, h+-w, h+-w*i
  gen g;
  int sD=0;
  const gen rD=is_zero(Dc)?gen(0):dn_root(Dc,sD);
  if (is_undef(rD)) return false;
  if (is_zero(Dc)) g=dn_base(e,h)*(C1+C2*L);
  else {
    const bool cx=sD<0;
    const gen w=lidnt(Dc).empty()?ev(SYM(at_sqrt,ratn((cx?-Dc:Dc)/(4*e.a*e.a)))):rn(rD/(2*e.a));
    g=cx?dn_base(e,h)*(C1*ev(SYM(at_cos,w*L))+C2*ev(SYM(at_sin,w*L))):C1*dn_base(e,ratn(h+w))+C2*dn_base(e,ratn(h-w));
  }
  const bool rhs=!is_zero(e.g);
  if (rhs) S(R_DNZERO,symb_equal(dn_primes(e),0));
  if (e.ce){ PL(R_CETRY,"%0=%1^r",e.y,e.x); PL(R_ALINE,"%0'=r*%1^(r-1)",e.y,e.x); PL(R_ALINE,"%0''=r*(r-1)*%1^(r-2)",e.y,e.x); }
  else { PL(R_D2TRY,"%0=exp(r*%1)",e.y,e.x); PL(R_ALINE,"%0'=r*exp(r*%1)",e.y,e.x); PL(R_ALINE,"%0''=r^2*exp(r*%1)",e.y,e.x); }
  const gen p=norm(e.a*symb_pow(r,2)+b*r+e.c);
  PL(R_D2CHAR,"%0=0",p);
  if (lidnt(gen(e.k)).empty()) nest_eq(symb_equal(p,0),r);
  else {
    const gen w=sD<0?cst_i*rn(rD/(2*e.a)):rn(rD/(2*e.a));
    if (is_zero(w)) PL(R_ALINE,"%0=%1",r,h); else PL(R_ALINE,"%0=%1,%0=%2",r,sD<0?ev(h+w):ratn(h+w),sD<0?ev(h-w):ratn(h-w));
  }
  PL(e.ce?is_zero(Dc)?R_CEONE:sD>0?R_CEREAL:R_CECPX:is_zero(Dc)?R_D2ONE:sD>0?R_D2REAL:R_D2CPX,"%0=%1",e.y,subst(g,C,K,false,CTX));
  if (rhs){
    const size_t m=mark();
    gen Y=e.ce?gen(undef):dn_coeffs(e);
    if (is_undef(Y)){ cut(m); Y=dn_vary(e,sub(sub(g,C1,1),C2,0),sub(sub(g,C1,0),C2,1)); }
    if (is_undef(Y)) return false;
    if (let) Y=d2_terms(Y);
    PL(R_DNPART,"%0=%1",e.y,Y);
    g=symb_plus(g,Y);
    PL(R_DNSUM,"%0=%1",e.y,subst(g,C,K,false,CTX));
  }
  const gen z=de_letters(sub(sub(dn_left(e,g)-e.g,C1,0.7),C2,-1.3),e.x); // (it solves the equation: at a few numbers)
  for (int i=0;i<4;++i){ const gen v=abs(evd(sub(z,e.x,gen(0.23+0.31*i))),CTX); if (v.type!=_DOUBLE_ || std::fabs(v._DOUBLE_val)>1e-5) return false; }
  if (e.n){
    vecteur q;
    bool shown=false;
    for (int i=0;i<2;++i){
      gen f=g;
      if (e.der[i]){
        f=ev(D(g,e.x));
        if (!shown){ shown=true; PL(R_D2DER,"%0'=%1",e.y,subst(f,C,K,false,CTX)); }
      }
      f=evx(EF("%0",sub(f,e.x,e.at[i])));
      S(R_DEIC,subst(f,C,K,false,CTX),e.val[i]);
      q.push_back(symb_equal(f,e.val[i]));
    }
    const gen c=_linsolve(makesequence(q,C),CTX);
    if (c.type!=_VECT || c._VECTptr->size()!=2 || dep(c,C1) || dep(c,C2)) return false;
    PL(R_D2SYS,"C1=%0,C2=%1",EF("%0",c[0]),EF("%0",c[1]));
    g=ev(subst(g,C,*c._VECTptr,false,CTX));
    if (let) g=d2_terms(g);
    PL(R_DESOL,"%0=%1",e.y,g);
  }
  out.push_back(g);
  return true;
}
// Y (constants c_0, c_1) solves y''=F: at a few numbers
static NOINL bool d2_ok(const deq2 & e,const gen & Y){
  const gen Y1=ev(D(Y,e.x)),Y2=ev(D(Y1,e.x)),r=Y2-sub(sub(e.F,gen(idn("D__")),Y1),e.y,Y);
  static const signed char cs[]={7,-13,19,4,-6,11,31,-27};
  int n=0;
  for (int i=0;i<16 && n<4;++i){
    const gen x=e.n?ev(e.at[0]+gen(0.04*(i+1))):gen(0.35+0.17*(i/4)),a=gen(cs[i%4*2]*0.1),b=gen(cs[i%4*2+1]*0.1);
    const gen v=evd(de_letters(sub(sub(sub(r,idn("c_0"),a),idn("c_1"),b),e.x,x),e.x)),s=evd(de_letters(sub(sub(sub(Y2,idn("c_0"),a),idn("c_1"),b),e.x,x),e.x));
    if (v.type!=_DOUBLE_ || s.type!=_DOUBLE_ || !(std::fabs(s._DOUBLE_val)<1e4)) continue;
    if (std::fabs(v._DOUBLE_val)>1e-3*(1+std::fabs(s._DOUBLE_val))) return false;
    ++n;
  }
  return n>1;
}
// y''=F without y (u=y', u'=F) or without x (u=y' as a function of y, y''=u du/dy): two equations of the first order
// y'=U, U^2=n+m/y with a root left (y''=-1/y^2, y > 0): the integral of dy/U for y > 0, as x=F(y); C1 in n: C1 > 0
static NOINL gen dn_fall(const gen & U,gen & y,const gen & K){
  gen n,m;
  const gen W=ratn(U*U);
  if (!dep(W,y) || !is_linear_wrt(ratn(W*y),y,n,m,CTX) || is_zero(n) || is_zero(m) || dep(n,y) || dep(m,y)) return undef;
  if (sub(n,K,gen(1)).type==_SYMB && evd(sub(n,K,gen(1))).type!=_DOUBLE_) return undef;
  const bool neg=!dep(n,K) && !spos(n);
  if (neg && !spos(m)) return undef;
  const gen p=neg?rn(-n):n,q=ev(SYM(at_sqrt,p)),r=SYM(at_sqrt,ratn(y*(n*y+m)));
  if (neg) return symb_plus(symb_neg(r/p),symb_prod(smp(m/(p*q)),SYM(at_asin,SYM(at_sqrt,ratn(p*y/m)))));
  return symb_plus(r/p,symb_prod(rn(-m/(p*q)),SYM(at_ln,symb_plus(SYM(at_sqrt,p*y),SYM(at_sqrt,ratn(p*y+m))))));
}
static NOINL bool d2_red(deq2 & e,vecteur & out){
  const gen u0(idn("u")),u=e.x==u0 || e.y==u0?gen(idn("w")):u0,c0(idn("c_0")),c1(idn("c_1")),K(idn("C1"));
  const bool ny=!dep(e.F,e.y);
  if (!ny && dep(e.F,e.x)) return false;
  const int d=e.n && e.der[0]?0:1; // (the value of y')
  if (e.n && (e.der[0]==e.der[1] || !(e.at[0]==e.at[1]))) return false;
  const gen Fu=sub(e.F,gen(idn("D__")),u),G=ratn(ny?Fu:Fu/u);
  PL(R_DNLET,ny?"%0=%1',%0'=%1''":"%0=%1',%1''=%0*diff(%0,%1)",u,e.y);
  PL(R_DNLIN,ny?"%0'=%1":"diff(%0,%2)=%1",u,G,e.y);
  const vecteur us=dn_first(G,ny?e.x:e.y,u,e.n,e.n?ny?e.at[0]:e.val[1-d]:gen(0),e.n?e.val[d]:gen(0));
  if (us.empty() || us.size()>2) return false;
  EACH(it,us){
    if (is(*it,at_equal)) return false;
    gen U=sub(*it,c0,K),A,B,C;
    const bool qu=is_quadratic_wrt(U,e.y,A,B,C,CTX);
    const gen Fy=ny || qu || (e.n && !spos(e.val[1-d]))?gen(undef):dn_fall(U,e.y,K);
    if (!is_undef(Fy)){
      const gen Y=e.n?e.val[1-d]:gen(1),s=spos(ev(sub(sub(U,K,gen(1)),e.y,Y)))?gen(1):gen(-1),x=ev(s*e.x),dy=txt("d"+pr(e.y));
      PL(R_DNBACK,"%0'=%1",e.y,U);
      S(R_DESEP,symb_prod(symb_inv(ev(s*U)),dy),is_one(s)?txt("d"+pr(e.x)):symb_neg(txt("d"+pr(e.x))));
      const gen c=e.n?smp(sub(Fy,e.y,Y)-s*e.at[0]):gen(c1);
      if (!finv(c)) return false;
      out.push_back(symb_equal(sub(Fy,K,c0),de_plus(x,c)));
      strcpy(dn_why_,dep(U,K)?"for y > 0, C1 > 0":"for y > 0");
      continue;
    }
    if (!ny && !qu){ // y''=k/y^3: y'^2=n+m/y^2, y^2=n (x+c)^2-m/n
      gen n,l,m;
      if (is_quadratic_wrt(smp(U*U*symb_pow(e.y,2)),e.y,n,l,m,CTX) && is_zero(l) && !is_zero(n) && !is_zero(m)){
        const gen Y0=e.n?e.val[1-d]:gen(1);
        const bool up=spos(Y0),same=!e.n || !spos(ev(-sub(U,e.y,Y0)*Y0)); // (y y'=+-sqrt(n y^2+m))
        const gen r=SYM(at_sqrt,ratn(n*symb_pow(e.y,2)+m)),s=same?gen(1):gen(-1),
          c=e.n?smp(s*ev(sub(r,e.y,Y0))/n-e.at[0]):gen(c1);
        if (!finv(c)) return false;
        PL(R_DNBACK,"%0'=%1",e.y,U);
        { const gen q=symb_prod(r,symb_inv(n)); S(R_DECON,same?q:gen(symb_neg(q)),de_plus(e.x,e.n?c:txt("C2"))); }
        const gen Y=SYM(at_sqrt,sub(ratn(n)*symb_pow(e.x+c,2)-ratn(m/n),K,c0));
        out.push_back(up?Y:gen(symb_neg(Y)));
        if (dep(n,K)) strcpy(dn_why_,"also with a minus sign");
        break;
      }
    }
    if (!ny && dep(U,K) && !qu && dep(ratn(U/K),K)){ // (y'=y^3+C1: giac's integral of 1/(y^3+C1) does not end; y'=+-sqrt(y^4/2+C1), y''=y^3: elliptic, left as an integral)
      if (e.n || us.size()!=2 || !is_zero(ratn(us[0]+us[1]))) return false;
      const bool neg=it!=us.begin();
      const gen i=symb_inv(SYM(at_sqrt,evx(ratn(U*U)))),dx=txt("d"+pr(e.x));
      PL(R_DNBACK,"%0'=%1",e.y,U);
      S(R_DESEP,symb_prod(i,txt("d"+pr(e.y))),neg?gen(symb_neg(dx)):dx);
      out.push_back(symb_equal(SYM2(at_integrate,sub(i,K,c0),e.y),symb_plus(neg?gen(-e.x):e.x,c1)));
      strcpy(dn_why_,"no formula for this integral");
      continue;
    }
    const bool sq=!ny && !e.n && qu && !is_zero(A) && is_zero(B) && !is_zero(C) && !dep(A,K) && !dep(ratn(C/K),K);
    if (sq) U=A*(symb_pow(e.y,2)+symb_pow(K,2)); // (y'=y^2+C1^2: C1*tan(C1*x), no roots of C1)
    if (sq) PL(R_DESOLC,"%0=%1",u,U);
    PL(R_DNBACK,"%0'=%1",e.y,U);
    vecteur ys;
    if (ny){
      gen Y=dn_int(norm(U),e.x);
      if (is_undef(Y)) return false;
      if (e.n){ // (|x-1| as 1-x, the side of the given point)
        const vecteur as=lop(Y,at_abs);
        EACH(jt,as){ const gen t=arg(*jt); Y=sub(Y,*jt,num(ev(sub(t,e.x,e.at[0])))<0?gen(-t):t); }
        Y=rn(ev(Y))+smp(e.val[1-d]-ev(sub(Y,e.x,e.at[0])));
      }
      else Y=symb_plus(Y,c0);
      ys.push_back(Y);
    }
    else {
      de_K_="C2";
      ys=dn_first(U,e.x,e.y,e.n,e.n?e.at[0]:gen(0),e.n?e.val[1-d]:gen(0));
      de_K_="C1";
    }
    if (ys.empty()) return false;
    EACH(jt,ys){
      if (is(*jt,at_equal)) return false;
      const gen Y0=sq?dn_noabs(ev(*jt)):*jt,Y=ev(sub(sub(Y0,c0,c1),K,c0));
      out.push_back(Y);
    }
  }
  EACH(it,out){
    if (is(*it,at_equal)){ S(R_DECON,sub(sub(arg(*it,0),c0,txt("C1")),c1,txt("C2")),sub(sub(arg(*it,1),c0,txt("C1")),c1,txt("C2"))); continue; }
    if (!d2_ok(e,*it)) return false;
    PL(R_DESOL,"%0=%1",e.y,sub(sub(*it,c0,txt("C1")),c1,txt("C2"))); }
  return true;
}
// order 3 to 6 with numbers before y, y', y''...: the characteristic equation factored, each root's terms
static NOINL bool hn_run(deq2 & e,vecteur & out){
  gen r=idn("r"),p=0,g=0;
  for (int i=e.k.size()-1;i>=0;--i) p=p+e.k[i]*pow(r,i,CTX);
  gen * const old=var_;
  var_=&r;
  const gen q=fac(p);
  vecteur w,C,K; flat(at_prod,q,w);
  bool ok=true;
  EACH(it,w){
    gen b;
    if (!dep(*it,r)) continue;
    const gen m=pexp(*it,b);
    const int d=deg(b);
    if (m.type!=_INT_ || d<1 || d>2){ ok=false; break; }
    const gen a=cof(b,d),h=ratn(-cof(b,d-1)/(d*a)),D2=d==2?ratn(h*h-cof(b,0)/a):gen(0);
    const bool cx=spos(-D2);
    const gen wr=d==2?ev(SYM(at_sqrt,cx?-D2:D2)):gen(0);
    for (int k=0;k<d;++k){
      gen t=0;
      for (int j=0;j<m.val;++j){ C.push_back(gen(identificateur("c_"+print_INT_(int(C.size()))))); K.push_back(txt("C"+print_INT_(int(C.size())))); t=t+C.back()*pow(e.x,j,CTX); }
      const gen x=cx?h:k?ratn(h-wr):ratn(h+wr);
      g=g+t*ev(SYM(at_exp,x*e.x))*(cx?ev(SYM(k?at_sin:at_cos,wr*e.x)):gen(1));
    }
  }
  var_=old;
  if (!ok) return false;
  const bool rhs=!is_zero(e.g);
  if (rhs) S(R_DNZERO,symb_equal(dn_primes(e),0));
  PL(R_D2TRY,"%0=exp(r*%1)",e.y,e.x);
  PL(R_D2CHAR,"%0=0",norm(p)); PL(R_HNFAC,"%0=0",q);
  PL(R_HNROOT,"%0=%1",e.y,subst(g,C,K,false,CTX));
  if (rhs){
    const gen Y=dn_coeffs(e);
    if (is_undef(Y)) return false;
    PL(R_DNPART,"%0=%1",e.y,Y);
    g=symb_plus(g,Y);
    PL(R_DNSUM,"%0=%1",e.y,subst(g,C,K,false,CTX));
    const gen z=dn_left(e,Y)-e.g; // (Y solves the equation: at a few numbers; the rest comes from the roots)
    for (int i=0;i<4;++i){ const gen v=evd(sub(z,e.x,gen(0.23+0.31*i))); if (v.type!=_DOUBLE_ || std::fabs(v._DOUBLE_val)>1e-3) return false; }
  }
  out.push_back(g);
  return true;
}
// (hard: only where no formula exists: W without a double zero, of degree 3 or more)
// y''=F(y) with y(x0)=y0, y'(x0)=v0 and no formula: y'^2=W(y)=v0^2+2 times F's integral from y0; x-x0 is the integral of 1/sqrt(W) from y0 to y
static NOINL bool d2_quad(deq2 & e,vecteur & out,bool hard){
  const int d=e.der[0]?0:1;
  if (!e.n || e.der[0]==e.der[1] || !(e.at[0]==e.at[1]) || dep(e.F,e.x) || dep(e.F,idn("D__"))) return false;
  { gen * const old=var_; var_=&e.y; const bool ok=polyf(e.F); var_=old; if (!ok) return false; }
  const gen u(idn(e.y==idn("u")?"w":"u")),t(idn(e.x==idn("t") || e.y==idn("t")?"s":"t")),y0=e.val[1-d],v0=e.val[d];
  const gen A=ev(SYM2(at_integrate,e.F,e.y)),A0=ev(sub(A,e.y,y0)),W=evx(2*(A-A0)+v0*v0),s0=ev(is_zero(v0)?ev(sub(e.F,e.y,y0)):v0);
  if (evd(s0).type!=_DOUBLE_ || evd(y0).type!=_DOUBLE_) return false;
  if (hard && (is_strictly_greater(3,_degree(makesequence(W,e.y),CTX),CTX) || dep(_gcd(makesequence(W,ev(D(W,e.y))),CTX),e.y))) return false;
  if (is_zero(s0)){ PL(R_DESOL,"%0=%1",e.y,y0); out.push_back(y0); return true; } // (at rest where the force is 0)
  PL(R_DNLET,"%0=%1',%1''=%0*diff(%0,%1)",u,e.y);
  S(R_DESEP,symb_prod(u,txt("d"+pr(u))),symb_prod(e.F,txt("d"+pr(e.y))));
  S(R_DEINT,SYM2(at_integrate,u,u),SYM2(at_integrate,e.F,e.y));
  S(R_DECON,ev(symb_pow(u,2)/2),symb_plus(A,txt("C")));
  S(R_DEIC,ev(v0*v0/2),symb_plus(A0,txt("C")));
  S(R_DEPUT,ev(symb_pow(u,2)/2),evx(W/2));
  const gen r=SYM(at_sqrt,W),i=symb_inv(r),dx=txt("d"+pr(e.x));
  const bool neg=spos(-s0);
  PL(R_DNBACK,"%0'=%1",e.y,neg?gen(symb_neg(r)):r);
  S(R_DESEP,symb_prod(i,txt("d"+pr(e.y))),neg?gen(symb_neg(dx)):dx);
  const gen x=ev(e.x-e.at[0]),n=_degree(makesequence(W,e.y),CTX),c=ratn(W/pow(e.y,n,CTX));
  if (!dep(c,e.y) && spos(c) && spos(y0) && n!=2){ // (y'=c y^(n/2): a power)
    const gen q=1-n/2,Y=ev(SYM2(at_pow,smp(ev(symb_pow(y0,q))+(neg?-q:q)*ev(SYM(at_sqrt,c))*x),1/q));
    if (d2_ok(e,Y)){ PL(R_DESOL,"%0=%1",e.y,Y); out.push_back(Y); return true; }
  }
  const gen g=symb_equal(symbolic(at_integrate,makesequence(sub(i,e.y,t),t,y0,e.y)),neg?ev(-x):x);
  S(R_DEIC,arg(g,0),arg(g,1));
  out.push_back(g);
  strcpy(dn_why_,"left as an integral");
  return true;
}
static NOINL bool ds_solve(const gen & input,vecteur & out,bool & ok); // (steps_ds.inc)
static bool dn_other_; // not what giac solves: separable, linear
// input solved here: its solutions in out, its steps written; false: not one of these
static NOINL bool dn_run(const gen & input,vecteur & out){
  deq e;
  deq2 e2;
  gen * const old=var_;
  const size_t m=mark();
  bool ok=false;
  dn_in_=&input; *dn_why_=0;
  if (ds_solve(input,out,ok)) ;
  else if (de_base(input,e)){
    if (dn_other_ && !(is_undef(e.h) && is_undef(e.P))) return false;
    var_=&e.x;
    static bool (* const kinds[])(deq &,vecteur &)={dn_bernoulli,dn_sep,dn_exact,dn_homog};
    for (int i=0;i<4 && !ok;++i){ cut(m); out.clear(); ok=kinds[i](e,out); }
    if (ok){
      vecteur v;
      EACH(it,out) v.push_back(sub(is(*it,at_equal)?*it:symb_equal(e.y,*it),gen(idn("c_0")),txt("C1")));
      S(R_DESOL,v.size()==1?v[0]:gen(v,_SEQ__VECT));
    }
  }
  else if (d2_read(input,e2,false)){ var_=&e2.x; ok=e2.lin?d2_run(e2,out):d2_quad(e2,out,true) || d2_red(e2,out); if (!ok && !e2.lin){ cut(m); out.clear(); *dn_why_=0; ok=d2_quad(e2,out,false); } }
  else if (d2_read(input,e2,true)){ var_=&e2.x; ok=hn_run(e2,out); }
  var_=old;
  if (!ok) cut(m);
  return ok;
}
static NOINL gen dn_value(const gen & input,bool other){ // the solutions alone, a list; 0: none
  steps_quiet q;
  q.in(input);
  vecteur v;
  dn_other_=other;
  const bool ok=dn_run(input,v);
  dn_other_=false;
  if (!ok) return 0;
  de_seen_=de_sum(input);
  if (*dn_why_) steps_why=dn_why_;
  return gen(v,_LIST__VECT);
}
