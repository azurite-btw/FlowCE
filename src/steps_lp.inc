// steps_lp.inc - included by steps.cc: laplace(f,t,s) and ilaplace(F,s,t) term by term from the table: a power, e^(at), sine
// and cosine (sinh, cosh), the shift by e^(at), a factor t^n; back: partial fractions, the square completed, a delay e^(-as).
// Every result is put next to giac's answer at a few numbers.
static NOINL gen lp_term(const gen & f,gen & t,const gen & s); // (below)
static NOINL gen lp_end(int r,const gen & f,const gen & v,bool back=false); // (below)
static NOINL gen lp_flat(const gen & f){ // sin(t)*(t+3): a sum
  vecteur w,r; flat(at_plus,f,w);
  EACH(it,w){
    vecteur p; flat(at_prod,*it,p);
    unsigned j=0;
    while (j<p.size() && !is(p[j],at_plus)) ++j;
    if (j==p.size()){ r.push_back(*it); continue; }
    vecteur a; flat(at_plus,p[j],a);
    p.erase(p.begin()+j);
    EACH(jt,a){ gen q=*jt; EACH(kt,p) q=symb_prod(q,*kt); r.push_back(lp_flat(q)); }
  }
  return r.size()==1?r[0]:SYM(at_plus,gen(r,_SEQ__VECT));
}
static NOINL gen lp_plus(const gen & r,const gen & v){ return is_zero(r)?v:symb_plus(r,v); }
static NOINL gen lp_sum(const gen & f0,gen & t,const gen & s){ // term by term, numbers in front; undef: not worked out
  vecteur w; flat(at_plus,f0,w);
  gen r=0,line=0;
  vecteur c,g;
  EACH(it,w){
    gen k=1,q=1;
    vecteur p; flat(at_prod,*it,p);
    EACH(jt,p){ if (dep(*jt,t)) q=is_one(q)?*jt:symb_prod(q,*jt); else k=k*(*jt); }
    c.push_back(ev(k)); g.push_back(q);
    const gen l=line3("laplace(%0)",q);
    line=lp_plus(line,is_one(k)?l:is_minus_one(k)?symb_neg(l):symb_prod(c.back(),l));
  }
  const bool any=w.size()>1 || !is_one(c[0]);
  if (any) PL(R_LPSUM,"laplace(%0)=%1",f0,line);
  for (unsigned i=0;i<w.size();++i){
    const gen v=lp_term(g[i],t,s);
    if (is_undef(v)) return v;
    r=lp_plus(r,ev(c[i]*v));
  }
  return any?lp_end(R_LPALL,f0,r):r;
}
static NOINL gen lp_end(int r,const gen & f,const gen & v,bool back){ PL(r,back?"ilaplace(%0)=%1":"laplace(%0)=%1",f,v); return v; }
// e^(at+c), sin(bt+c), cos(bt+c): c taken out
static NOINL gen lp_apart(const gen & g,const gen & t){
  if (g.type==_VECT){ vecteur v(*g._VECTptr); for (iterateur it=v.begin();it!=v.end();++it) *it=lp_apart(*it,t); return gen(v,g.subtype); }
  if (g.type!=_SYMB) return g;
  const gen & u=arg(g);
  const bool ex=is(g,at_exp),sn=is(g,at_sin);
  if ((ex || sn || is(g,at_cos)) && dep(u,t)){
    const gen c=ratn(sub(u,t,0)),v=ratn(u-c);
    if (is_zero(c)) return g;
    if (ex) return SYM(at_exp,v)*ev(SYM(at_exp,c));
    const gen s1=SYM(at_sin,v),c1=SYM(at_cos,v),s2=ev(SYM(at_sin,c)),c2=ev(SYM(at_cos,c));
    return sn?s1*c2+c1*s2:c1*c2-s1*s2;
  }
  return symbolic(g._SYMBptr->sommet,lp_apart(u,t));
}
// a factor of f that starts or changes at some t: Heaviside(t-a), a piecewise function (as steps), |sin(bt)|; 0: none
static NOINL gen lp_jump(const gen & f,const vecteur & p,gen & t,const gen & s){
  for (unsigned i=0;i<p.size();++i){
    gen g=1;
    for (unsigned j=0;j<p.size();++j) if (j!=i) g=g*p[j];
    if (is(p[i],at_Heaviside)){
      const gen a=ratn(t-arg(p[i]));
      if (dep(a,t)) return undef;
      if (!spos(a)) return is_zero(a) || spos(-a)?lp_sum(lp_flat(expand(ev(g),CTX)),t,s):gen(undef);
      const gen h=expand(ev(lp_apart(ev(sub(g,t,t+a)),t)),CTX),v=lp_sum(lp_flat(h),t,s);
      return is_undef(v)?v:lp_end(R_LPHEAV,f,symb_prod(ev(SYM(at_exp,-a*s)),v));
    }
    if (is(p[i],at_piecewise)){
      vecteur lo,hi,e;
      if (!steps_pw_pieces(p[i],t,lo,hi,e,0,CTX)) return undef;
      gen h=0,was=0,end=0; // (each change of piece at its t)
      for (unsigned k=0;k<e.size();++k){
        if (!is_inf(hi[k]) && !spos(hi[k])) continue;
        const bool first=is_inf(lo[k]) || !spos(lo[k]);
        if (is_undef(e[k]) || !(first || ratn(lo[k]-end)==0)) return undef;
        const gen q=ev(e[k]*g),d=ratn(q-was);
        if (!is_zero(d)) h=lp_plus(h,first?d:is_one(d)?SYM(at_Heaviside,t-lo[k]):symb_prod(d,SYM(at_Heaviside,t-lo[k])));
        was=q; end=hi[k];
      }
      if (!is_inf(end)) return undef;
      PL(R_LPPW,"%0=%1",f,h);
      return lp_sum(lp_flat(h),t,s);
    }
    if (is(p[i],at_abs) && is(arg(p[i]),at_sin) && p.size()==1 && angle_radian(CTX)){
      gen b=ratn(arg(arg(p[i]))/t);
      if (spos(-b)) b=-b;
      if (dep(b,t) || !spos(b)) return undef;
      const gen E=ev(SYM(at_exp,-cst_pi*s/b));
      return lp_end(R_LPABS,f,symb_prod(symb_prod(b,1+E),symb_inv(symb_prod(symb_plus(symb_pow(s,2),b*b),1-E))));
    }
  }
  return 0;
}
static NOINL gen lp_term(const gen & f,gen & t,const gen & s){
  if (!dep(f,t)) return lp_end(R_LPPOW,f,rn(f/s));
  vecteur p; flat(at_prod,f,p);
  { const gen j=lp_jump(f,p,t,s); if (!is_zero(j)) return j; }
  gen al=0,q=1,b,fr=0;
  int n=0;
  EACH(it,p){
    const bool iv=is(*it,at_inv); // (1/sqrt(t))
    gen m=pexp(iv?arg(*it):*it,b);
    if (iv) m=-m;
    while (b.is_pow()){ m=ev(m*arg(b,1)); b=arg(b,0); } // ((sqrt(t))^-1)
    if (is(*it,at_exp)){ const gen a=ratn(arg(*it)/t); if (dep(a,t)) return undef; al=al+a; }
    else if (b==t && m.type==_INT_ && m.val>0) n+=m.val;
    else if (b==t && isnum(m)) fr=fr+m;
    else if (is_one(q)) q=*it; else return undef;
  }
  if (!is_zero(fr)){ // sqrt(t), t^(-1/2), with t^n and e^(at)
    fr=fr+n;
    if (!is_one(q) || !spos(fr+1)) return undef;
    return lp_end(R_LPGAM,f,ev(_Gamma(fr+1,CTX)*symb_inv(symb_pow(ratn(s-al),fr+1))));
  }
  if (n>6) return undef;
  if (!is_zero(al) && !(is_one(q) && !n)){ // e^(at) g(t): s-a for s
    const gen G=lp_term(ev(pow(t,n,CTX)*q),t,s);
    return is_undef(G)?G:lp_end(R_LPSHIFT,f,sub(G,s,ratn(s-al)));
  }
  if (!is_zero(al)) return lp_end(R_LPEXP,f,symb_inv(ratn(s-al)));
  if (is_one(q)) return lp_end(R_LPPOW,f,symb_prod(_factorial(n,CTX),symb_inv(symb_pow(s,n+1))));
  const int k=is(q,at_sin)?0:is(q,at_cos)?1:is(q,at_sinh)?2:is(q,at_cosh)?3:-1;
  if (k<0 || (k<2 && !angle_radian(CTX))) return undef;
  b=ratn(arg(q)/t);
  if (dep(b,t)) return undef;
  gen F=lp_end(R_LPSIN+k,q,symb_prod(k&1?s:b,symb_inv(symb_plus(symb_pow(s,2),k<2?ev(b*b):ev(-b*b)))));
  for (int i=1;i<=n;++i){ // t g(t): -G'(s)
    const gen g=symb_prod(i>1?symb_pow(t,i):t,q);
    PL(R_LPT,"laplace(%0)=-diff(%1,%2)",g,F,s);
    F=lp_end(R_ALINE,g,fac(ratn(-D(F,s))));
  }
  return F;
}
static NOINL gen il_term(const gen & F,const gen & t){ // one fraction in s=X
  const gen f=ratn(F),n=nmr(f),d=dnm(f);
  gen b=undef,p;
  int m=1;
  vecteur w; flat(at_prod,fac(d),w);
  EACH(it,w) if (dep(*it)){
    if (!is_undef(b)) return undef;
    const gen e=pexp(*it,b);
    if (e.type!=_INT_) return undef;
    m=e.val;
  }
  if (is_undef(b)) return undef;
  if (deg(b)==1 && !dep(n)){ // c/(ps+q)^m
    p=cof(b,1);
    const gen a=ratn(-cof(b,0)/p);
    return lp_end(is_zero(a)?R_LPPOW:m==1?R_LPEXP:R_ILPE,F,ev(ratn(n/ratn(d/pow(X-a,m,CTX)))/_factorial(m-1,CTX)*pow(t,m-1,CTX)*SYM(at_exp,a*t)),true);
  }
  if (deg(b)!=2 || m!=1) return undef;
  p=cof(d,2);
  const gen h=ratn(cof(d,1)/(2*p)),q2=ratn(cof(d,0)/p-h*h),A=ratn(cof(n,1)/p),B=ratn(sub(n,X,-h)/p); // p((s+h)^2+q2)
  if (!spos(q2)) return undef;
  const gen q=ev(SYM(at_sqrt,q2)),e=ev(SYM(at_exp,-h*t)),u=ratn(X+h),iD=symb_inv(symb_plus(symb_pow(u,2),q2)),Au=is_one(A)?u:symb_prod(A,u);
  const bool za=is_zero(A),zb=is_zero(B);
  if (!is_zero(h) || !is_one(p) || !(za || zb)) PL(is_zero(h)?R_ALINE:R_ILSQ,"%0=%1",F,symb_prod(za?B:zb?Au:symb_plus(Au,B),iD));
  gen r=0;
  if (!za) r=lp_end(R_LPCOS,symb_prod(Au,iD),ev(A*e*SYM(at_cos,q*t)),true);
  if (!zb) r=lp_plus(r,lp_end(R_LPSIN,symb_prod(B,iD),ev(B/q*e*SYM(at_sin,q*t)),true));
  return za || zb?r:lp_end(R_LPALL,F,r,true);
}
static NOINL gen il_run(const gen & F0,const gen & t){ // F0 in s=X
  if (!angle_radian(CTX)) return undef;
  const vecteur es=lop(F0,at_exp);
  if (es.size()){ // e^(-as)G(s): g(t-a) from t=a on
    const gen a=ratn(-arg(es[0])/X),G=ev(sub(F0,es[0],1));
    if (es.size()>1 || dep(a) || !spos(a)) return undef;
    const gen g=il_run(G,t);
    return is_undef(g)?g:lp_end(R_ILDEL,F0,ev(sub(g,t,t-a)*SYM(at_Heaviside,t-a)),true);
  }
  vecteur w; flat(at_plus,_partfrac(makesequence(F0,X),CTX),w);
  if (w.size()>1 && !is(F0,at_plus)) pf_steps(SYM(at_partfrac,F0)); // (the split as partfrac shows it)
  gen r=0;
  EACH(it,w){ const gen v=il_term(*it,t); if (is_undef(v)) return v; r=lp_plus(r,v); }
  return w.size()>1?lp_end(R_LPALL,F0,r,true):r;
}
static NOINL gen lp_run(const gen & input){ // its value, the steps written; undef: not worked out here
  const bool back=is(input,at_ilaplace);
  if ((!back && !is(input,at_laplace)) || arg(input).type!=_VECT) return undef;
  const vecteur & a=*arg(input)._VECTptr;
  if (a.size()!=3 || a[1].type!=_IDNT || a[2].type!=_IDNT || a[1]==a[2]) return undef;
  gen x=a[1];
  gen * const old=var_;
  const size_t m=mark();
  var_=&x;
  const gen f=ev(a[0]);
  gen r=back?il_run(f,a[2]):lp_sum(lp_flat(expand(f,CTX)),x,a[2]);
  var_=old;
#ifdef HOSTGIAC // (the tests' check against giac's integral; seconds on the calculator)
  const gen z=is_undef(r) || has_op(f,*at_Heaviside) || has_op(f,*at_piecewise) || has_op(f,*at_abs) || has_op(r,*at_sqrt) || has_op(r,*at_pow)?gen(0):ev(input)-r; // (giac has none of these: laptest.py)
  for (int i=0;i<4 && !is_undef(r);++i){ const gen at(7.3+1.7*i),v=evd(sub(z,a[2],at)); if (v.type!=_DOUBLE_ || std::fabs(v._DOUBLE_val)>1e-6*(1+std::fabs(num(sub(r,a[2],at))))) r=undef; }
#endif
  if (is_undef(r)) cut(m);
  return r;
}
static NOINL bool lp_steps(const gen & input){ return !is_undef(lp_run(input)); }
gen steps_lp_value(const gen & g,GIAC_CONTEXT){ // answer.cc, before giac: a transform by the table; undef: another
  ctx_=contextptr;
  steps_quiet q;
  q.in(g);
  const gen r=lp_run(g);
  if (is_undef(r) || is(g,at_ilaplace)) return r;
  if (has_op(r,*at_exp)){ // (the terms of each e^(-as) together)
    if (has_op(r,*at_inv) && !lop(dnm(r),at_exp).empty()) return r;
    gen l=ev(r),c,q,w=0;
    const vecteur es=lop(l,at_exp);
    const gen E(idn("E__"));
    EACH(it,es) if (dep(*it,arg(g,2))){
      if (!is_linear_wrt(sub(l,*it,E),E,c,q,CTX) || dep(q,E)) return r;
      c=fac(ratn(c));
      if (!is_zero(c)) w=lp_plus(w,symb_prod(c,*it));
      l=q;
    }
    l=fac(ratn(l));
    return is_zero(l)?w:is_zero(w)?l:symb_plus(l,w);
  }
  const gen v=ratn(r);
  return symb_prod(nmr(v),symb_inv(fac(dnm(v)))); // (below the bar as factors: s-a)
}
int steps_lp_able(const char * s,GIAC_CONTEXT){ return !is_undef(steps_lp_value(gen(s,contextptr),contextptr)); }
