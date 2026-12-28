// steps_de.inc - included by steps.cc: desolve's steps, first order: y'=g(x)h(y) by separating the variables, y'+Py=Q by an
// integrating factor, with or without y(a)=b. giac's solution ends them, once it fits the line it is solved from.
struct deq { gen x,y,F,M,N,g,h,P,Q,x0,y0; bool ic,std; }; // y'=F, as typed N y'+M=0; F=g*h (h undef: not separable) and -P*y+Q (P undef: not linear); std: typed as y'=... 
static NOINL bool de_put(const gen & g,const gen & y,const gen & D,gen & r){ // g with D for y'; false: y''
  if (g.type==_VECT){
    vecteur v(*g._VECTptr);
    for (iterateur it=v.begin();it!=v.end();++it){ gen t; if (!de_put(*it,y,D,t)) return false; *it=t; }
    r=gen(v,g.subtype); return true;
  }
  r=g;
  if (g.type!=_SYMB) return true;
  if (is(g,at_derive)){
    const gen f=arg(g);
    if (f.type==_VECT && f._VECTptr->size()!=2) return false;
    r=D; return (f.type==_VECT?f[0]:f)==y;
  }
  if (is(g,at_of) && arg(g).type==_VECT && arg(g,0)==y){ r=y; return true; } // (y(x))
  gen t;
  if (!de_put(arg(g),y,D,t)) return false;
  r=symbolic(g._SYMBptr->sommet,t);
  return true;
}
// F's factors with x alone in g, with y alone in h; false: one with both
static NOINL bool de_split(const gen & F,const gen & x,const gen & y,gen & g,gen & h){
  g=h=1;
  for (int k=0;k<2;++k){
    vecteur w;
    flat(at_prod,fac(k?dnm(F):nmr(F)),w);
    EACH(it,w){
      const bool dy=dep(*it,y);
      if (dy && dep(*it,x)) return false;
      gen & r=dy?h:g;
      r=k?r/(*it):r*(*it);
    }
  }
  return true;
}
// g is 0 for every x and y: by three points first (simplify took 50 s on the calculator with sines, which end here)
static NOINL bool de_zero(const gen & g,const gen & x,const gen & y){
  bool num=true;
  for (int i=0;i<3 && num;++i){
    const gen v=evd(sub(sub(g,x,gen(0.37+0.29*i)),y,gen(0.61+0.17*i)));
    num=v.type==_DOUBLE_ && std::fabs(v._DOUBLE_val)<1e30;
    if (num && std::fabs(v._DOUBLE_val)>1e-3) return false;
  }
  return (num && (has_op(g,*at_sin) || has_op(g,*at_cos) || has_op(g,*at_tan))) || is_zero(smp(g));
}
static NOINL bool de_args(const gen & typed,vecteur & a,unsigned most=3){ // desolve's one to three arguments
  const gen input=typed.type==_SYMB && has_num_coeff(arg(typed))?symbolic(typed._SYMBptr->sommet,exact(arg(typed),CTX)):typed; // (0.1y: y/10)
  if (!is(input,at_desolve)) return false;
  a=arg(input).type==_VECT && arg(input).subtype==_SEQ__VECT?*arg(input)._VECTptr:vecteur(1,arg(input));
  return !a.empty() && a.size()<=most;
}
static NOINL bool de_base(const gen & typed,deq & e){ // first order: read
  vecteur a;
  if (!de_args(typed,a)) return false;
  vecteur q;
  if (a[0].type==_VECT) q=*a[0]._VECTptr; else if (is(a[0],at_and)) q=*arg(a[0])._VECTptr; else q.push_back(a[0]);
  if (q.empty() || q.size()>2 || !is(q[0],at_equal)) return false;
  const vecteur ds=lop(q[0],at_derive);
  if (ds.empty()) return false;
  const gen d=arg(ds[0]);
  e.y=d.type==_VECT?d[0]:d;
  e.x=a.size()==3?a[1]:d.type==_VECT && d._VECTptr->size()==2?d[1]:gen(idn("x"));
  if (e.x.type!=_IDNT || e.y.type!=_IDNT || (a.size()>1 && !(a.back()==e.y))) return false;
  const gen D(idn("D__"));
  gen l,r,p,s;
  if (!de_put(arg(q[0],0),e.y,D,l) || !de_put(arg(q[0],1),e.y,D,r)) return false;
  if (!is_linear_wrt(ev(l)-ev(r),D,p,s,CTX) || is_zero(p)) return false;
  e.std=l==D && !dep(r,D); e.N=p; e.M=s;
  e.F=e.std?ev(r):fac(-s/p);
  if (dep(e.F,D) || !finv(e.F)) return false;
  e.ic=q.size()==2;
  if (e.ic){
    if (!is(q[1],at_equal) || !is(arg(q[1],0),at_of) || !(arg(arg(q[1],0),0)==e.y)) return false;
    e.x0=ev(arg(arg(q[1],0),1)); e.y0=ev(arg(q[1],1));
    if (e.x0.type==_VECT || !finv(e.y0)) return false;
  }
  e.h=e.P=undef;
  if (!de_split(e.F,e.x,e.y,e.g,e.h)){
    e.h=undef;
    for (int i=0;i<2 && is_undef(e.h);++i){ // e^(x-y): F(x,b)F(a,y)/F(a,b)
      const gen k=ev(sub(sub(e.F,e.x,i),e.y,i));
      if (!finv(k) || is_zero(k)) continue;
      const gen g=ev(sub(e.F,e.y,i)),h=ev(sub(e.F,e.x,i))/k;
      if (finv(g) && finv(h) && de_zero(e.F-g*h,e.x,e.y)){ e.g=g; e.h=h; }
    }
  }
  if (!is_undef(e.h) && evf(e.g).type==_DOUBLE_ && spos(-e.g) && dep(ev(SYM2(at_derive,e.h,e.y)),e.y)){ e.g=-e.g; e.h=-e.h; } // (dy/(y-y^2)=dx, not dy/(y^2-y)=-dx)
  if (is_linear_wrt(e.F,e.y,p,s,CTX)){ e.P=rn(-p); e.Q=rn(s); }
  return true;
}
static NOINL bool de_read(const gen & typed,deq & e){ return de_base(typed,e) && (!is_undef(e.h) || !is_undef(e.P)); } // separable or linear
// second order, a*y''+b*y'+c*y=g(x) with numbers a, b, c, with or without two values (y(0)=1, y'(0)=0)
struct deq2 { gen x,y,a,b,c,g,eq,F; int n; gen at[2],val[2]; bool der[2],ce,lin; vecteur k; }; // k: the numbers before y, y', y''...; ce: a x^2 y''+b x y'+c y; lin: such an equation, else y''=F with D__ for y'
static NOINL int d2_order(const gen & g,const gen & y){ // y, y', y'': 0, 1, 2; -1: something else
  if (g==y) return 0;
  if (!is(g,at_derive)) return -1;
  const gen f=arg(g);
  if (f.type!=_VECT){ const int k=d2_order(f,y); return k<0?k:k+1; }
  const int k=d2_order(f[0],y);
  if (k<0 || f._VECTptr->size()>3) return -1;
  return f._VECTptr->size()==3?(f[2].type==_INT_?k+f[2].val:-1):k+1;
}
static NOINL gen d2_put(const gen & g,const gen & y,const vecteur & D){ // y', y''... as the letters D[1], D[2]... (D[0]: y)
  if (g.type==_VECT){ vecteur v(*g._VECTptr); for (iterateur it=v.begin();it!=v.end();++it) *it=d2_put(*it,y,D); return gen(v,g.subtype); }
  if (g.type!=_SYMB) return g;
  const int k=d2_order(g,y);
  if (k>0) return k<int(D.size())?D[k]:gen(undef);
  if (is(g,at_of) && arg(g).type==_VECT){ const int j=d2_order(arg(g,0),y); if (j>=0) return j<int(D.size())?D[j]:gen(undef); }
  return symbolic(g._SYMBptr->sommet,d2_put(arg(g),y,D));
}
// g's sign with its letters > 0: 1, -1; 0: either (b^2-4c)
static NOINL int de_sign(const gen & g){
  gen v=evd(g);
  if (v.type==_DOUBLE_) return spos(g)?1:-1;
  const vecteur ids=lidnt(g);
  int s=1;
  for (int k=0;k<2;++k){
    vecteur t; flat(at_plus,evx(k?dnm(g):nmr(g)),t);
    int r=0;
    EACH(it,t){
      v=*it;
      EACH(jt,ids) if (evd(*jt).type!=_DOUBLE_) v=sub(v,*jt,1);
      const int q=spos(ev(v))?1:-1;
      if (r && q!=r) return 0;
      r=q;
    }
    s*=r;
  }
  return s;
}
static NOINL bool d2_lin(deq2 & e,gen t,const gen & D1,const gen & D2){ // numbers or letters before y, y', y''
  gen r;
  if (!is_linear_wrt(t,D2,e.a,r,CTX) || is_zero(e.a)) return false;
  e.F=-r/e.a;
  t=r;
  if (!is_linear_wrt(t,D1,e.b,r,CTX)) return false;
  t=r;
  if (!is_linear_wrt(t,e.y,e.c,r,CTX) || dep(r,e.y) || dep(r,D1) || dep(r,D2)) return false;
  gen a=rn(e.a),b=rn(e.b),c=rn(e.c),g=rn(-r);
  if (dep(makevecteur(a,b,c),e.y) || dep(makevecteur(a,b,c),D1)) return false;
  if (dep(a,e.x) || dep(b,e.x) || dep(c,e.x)){ // x^2 y''+x y'-y=0 (Cauchy, Euler)
    const gen A=ratn(a/pow(e.x,2)),a0=dep(A,e.x)?gen(1):A,f=ratn(a0*pow(e.x,2)/a);
    e.ce=true;
    a=a0; b=ratn(b*f/e.x); c=ratn(c*f); g=ratn(g*f);
    if (dep(b,e.x) || dep(c,e.x)) return false;
  }
  if (de_sign(a)<0){ a=rn(-a); b=rn(-b); c=rn(-c); g=rn(-g); }
  e.a=a; e.b=b; e.c=c; e.g=g;
  e.k=makevecteur(c,b,a);
  return true;
}
static NOINL bool d2_read(const gen & typed,deq2 & e,bool more){ // more: of order 3 to 6, without values
  vecteur a;
  if (!de_args(typed,a)) return false;
  vecteur q;
  if (a[0].type==_VECT) q=*a[0]._VECTptr; else q.push_back(a[0]);
  if (q.empty() || (q.size()!=1 && (more || q.size()!=3)) || !is(q[0],at_equal)) return false;
  const vecteur ds=lop(q[0],at_derive);
  if (ds.empty()) return false;
  gen d=ds[0];
  e.x=a.size()==3?a[1]:gen(idn("x"));
  while (is(d,at_derive)) d=arg(d).type==_VECT?arg(d,0):arg(d);
  e.y=d; e.eq=q[0];
  if (e.x.type!=_IDNT || e.y.type!=_IDNT || (a.size()>1 && !(a.back()==e.y))) return false;
  const gen D1(idn("D__")),D2(idn("E__"));
  vecteur Ds(1,e.y);
  Ds.push_back(D1); Ds.push_back(D2);
  for (int i=3;more && i<7;++i) Ds.push_back(gen(identificateur("D__"+print_INT_(i))));
  gen t=ev(d2_put(arg(q[0],0),e.y,Ds))-ev(d2_put(arg(q[0],1),e.y,Ds)),r;
  e.ce=false; e.k.clear();
  if (more){
    if (has_op(t,*at_derive) || has_op(t,*at_of) || is_undef(t)) return false;
    for (unsigned i=0;i<Ds.size();++i){
      gen c;
      if (!is_linear_wrt(t,Ds[i],c,r,CTX) || !isnum(c=rn(c))) return false;
      e.k.push_back(c); t=r;
    }
    while (!e.k.empty() && is_zero(e.k.back())) e.k.pop_back();
    e.g=rn(-r); e.n=0;
    if (e.k.size()<4 || dep(e.g,e.y)) return false;
    if (spos(-e.k.back())){ e.g=rn(-e.g); for (unsigned i=0;i<e.k.size();++i) e.k[i]=rn(-e.k[i]); }
    return true;
  }
  if (has_op(t,*at_derive) || has_op(t,*at_of) || is_undef(t)) return false;
  e.F=undef;
  e.lin=d2_lin(e,t,D1,D2);
  if (!e.lin && (is_undef(e.F) || dep(e.F,D2))) return false;
  e.n=q.size()-1;
  for (int i=0;i<e.n;++i){
    const gen & w=q[i+1];
    if (!is(w,at_equal) || !is(arg(w,0),at_of)) return false;
    const int k=d2_order(arg(arg(w,0),0),e.y);
    if (k<0 || k>1) return false;
    e.der[i]=k; e.at[i]=ev(arg(arg(w,0),1)); e.val[i]=ev(arg(w,1));
    if (evf(e.at[i]).type!=_DOUBLE_ || !finv(e.val[i])) return false;
  }
  return true;
}
static NOINL gen dn_value(const gen & input,bool other=false); // (steps_dn.inc)
static NOINL int ds_kind(const gen & typed,int & n); // (steps_ds.inc)
static NOINL bool dn_run(const gen & input,vecteur & out);
static unsigned de_seen_; // the last equation dn_value solved, by its text's sum
static NOINL unsigned de_sum(const gen & g){ const std::string t=pr(g); unsigned r=1; for (unsigned i=0;i<t.size();++i) r=r*31+(unsigned char)t[i]; return r; }
int steps_de_able(const char * s,GIAC_CONTEXT){ // offered: read and of a kind known here
  ctx_=contextptr;
  const gen g(s,contextptr);
  deq e;
  int n;
  if (const int k=ds_kind(g,n)) return k>0 && n==2 && (de_sum(g)==de_seen_ || !is_zero(dn_value(g)));
  return de_sum(g)==de_seen_ || de_read(g,e) || !is_zero(dn_value(g));
}
// two solutions r and -r as roots of their square, newc: with another constant (C1/2, -1/C1...) where that is shorter:
// sqrt(C1*exp(-4x)-1), not sqrt(-C1^2+C1*exp(-4x))/C1
static NOINL void de_pair(vecteur & v,bool newc){
  if (v.size()!=2 || pr(v[0]).find("sqrt(")==std::string::npos || !is_zero(smp(v[0]+v[1]))) return;
  const gen C(idn("c_0"));
  gen w=rn(_lin(expand(symb_pow(v[0],2),CTX),CTX));
  if (pr(w).find("sqrt(")!=std::string::npos) return;
  const gen cs[]={C,C/2,2*C,symb_inv(C)},w0=w;
  unsigned best=~0u;
  for (int i=0;i<(newc?8:0);++i){
    const gen u=rn(sub(w0,C,i&1?-cs[i/2]:cs[i/2]));
    const unsigned n=pr(u).size()+(dep(nmr(u),C) && dep(dnm(u),C)?20:0); // (1/(C1*exp(2x)+1), not C1/(C1+exp(2x)))
    if (n<best){ best=n; w=u; }
  }
  const gen r=ev(SYM(at_sqrt,w));
  if (taille(r,400)<taille(v[0],400)){ v[0]=r; v[1]=ev(-r); }
}
static NOINL gen de_plain(const gen & g){
  if (has_op(g,*at_sin) || has_op(g,*at_cos) || has_op(g,*at_tan)){ const gen t=ratn(_tan2sincos(g,CTX)); if (taille(t,40)<40) return t; }
  const gen r=smp(g); return pr(r).find("sqrt(1-")!=std::string::npos || pr(r).find("^2+1)")!=std::string::npos?ratn(g):r; } // (sin(x), not sqrt(1-cos(x)^2))
static NOINL gen de_mu(gen J){ // e^J, its k ln(u) as u^k
  gen m=1,k,o;
  const vecteur ls=lop(J,at_ln);
  EACH(it,ls){
    if (!it->is_symb_of_sommet(at_ln) || !is_linear_wrt(J,*it,k,o,CTX) || k.type!=_INT_) continue;
    m=m*pow(arg(*it),k,CTX); J=o;
  }
  if (!is_one(m)) return de_plain(m*ev(SYM(at_exp,ratn(J))));
  return de_plain(ev(SYM(at_exp,J))); }
// y'+P y=Q with a sine or cosine in P, by the integrating factor (giac's has sqrt(1-cos(x)^2) and floor, 40 s on the calculator)
static NOINL vecteur de_linear(const deq & e){
  if (is_undef(e.P) || !is_undef(e.h) || !(has_op(e.P,*at_sin) || has_op(e.P,*at_cos) || has_op(e.P,*at_tan))) return vecteur();
  gen x=e.x,* const old=var_;
  const size_t k=mark();
  var_=&x;
  gen J=pw_sub(SYM2(at_integrate,norm(e.P),x)); // (the steps' ln|sin(x)|, not giac's ln(1-cos(x)^2)/2)
  var_=old; cut(k);
  const vecteur as=lop(J,at_abs);
  EACH(it,as) J=sub(J,*it,arg(*it));
  const gen m=de_mu(J);
  if (has_op(m,*at_integrate) || !de_zero(ev(SYM2(at_derive,m,e.x))-e.P*m,e.x,e.y)) return vecteur();
  var_=&x;
  gen R=pw_sub(SYM2(at_integrate,norm(de_plain(m*e.Q)),x));
  if (has_op(R,*at_integrate)) R=pw_sub(SYM2(at_integrate,norm(smp(m*e.Q)),x)); // (sin(2x)cos(x))
  var_=old; cut(k);
  if (has_op(R,*at_integrate) || !finv(R)) return vecteur();
  const gen c=e.ic?smp(ev(sub(m,e.x,e.x0)*e.y0-sub(R,e.x,e.x0))):gen(idn("c_0"));
  if (!finv(c)) return vecteur();
  const gen a=de_plain(R/m),iv=de_plain(1/m),b=is_zero(c)?c:dep(dnm(iv),e.x)?symb_prod(c,symb_inv(m)):c*iv;
  return vecteur(1,is_zero(b)?a:is_zero(a)?b:symb_plus(a,b));
}
// giac's solutions v, made right: only those through the given point (sqrt(x^2+4), not -sqrt(x^2+4) too), and y'=(2x+1)(4-y),
// which giac leaves as an integral or, with a point, as nothing
static NOINL vecteur de_sols(deq & e,const gen & s){
  vecteur v=s.type==_VECT?*s._VECTptr:vecteur(1,s),w;
  gen p,q,r2;
  if (!is_undef(e.h) && (v.empty() || has_op(s,*at_integrate)) && dep(e.h,e.y) && is_linear_wrt(e.h,e.y,p,q,CTX)){
    const gen G=ev(SYM2(at_integrate,rn(p*e.g),e.x));
    if (!finv(G) || has_op(G,*at_integrate)) return v;
    const gen r=rn(-q/p);
    return vecteur(1,symb_plus(r,e.ic?symb_prod(rn(e.y0-r),SYM(at_exp,rn(G-ev(sub(G,e.x,e.x0))))):symb_prod(gen(idn("c_0")),SYM(at_exp,G))));
  }
  if (v.empty() && !is_undef(e.h) && is_quadratic_wrt(e.h,e.y,p,q,r2,CTX) && !is_zero(p) && lidnt(makevecteur(p,q,r2)).empty()){ // y'=2-y^2, its zeros roots: (y-a)/(y-b)=C*e^(...), giac left it in ln
    const gen D=ratn(q*q-4*p*r2),G=ev(SYM2(at_integrate,e.g,e.x));
    if (spos(D) && !zr(D) && finv(G) && !has_op(G,*at_integrate)){
      const gen s=ev(SYM(at_sqrt,D)),a=smp((-q-s)/(2*p)),b=smp((-q+s)/(2*p)),E=SYM(at_exp,rn(s*(e.ic?G-ev(sub(G,e.x,e.x0)):G)));
      gen k=1,F=E;
      if (!e.ic) F=symb_prod(gen(idn("c_0")),E);
      else {
        const gen w=smp(e.y0-b); // (y0 at a zero: y=y0, before)
        k=zr(w)?gen(0):smp((e.y0-a)/w);
      }
      if (!zr(k)){ // (b k-a F)/(k-F), b=-a: one factor
        const bool neg=!spos(k);
        const gen K=neg?smp(-k):k,N=is_zero(q)?symb_prod(neg?a:b,neg?symb_plus(F,-K):symb_plus(F,K)):neg?symb_plus(symb_prod(a,F),smp(b*K)):symb_plus(symb_prod(smp(-a),F),smp(b*k));
        return vecteur(1,symb_prod(N,symb_inv(neg?symb_plus(F,K):symb_plus(K,symb_neg(F)))));
      }
    }
  }
  if (!e.ic) de_pair(v,true);
  const gen C(idn("c_0")),eC=SYM(at_exp,C);
  if (!e.ic) for (iterateur it=v.begin();it!=v.end();++it) if (has_op(*it,*at_exp)){ // y'=e^(x-y): ln(e^x+C1), not ln(e^x-e^C1)
    if (dep(*it,C) && !dep(sub(*it,eC,1),C)) *it=ev(sub(*it,eC,-C));
  }
  if (!e.ic || v.size()<2) return v;
  EACH(it,v){
    const gen d=evd(ev(sub(*it,e.x,e.x0))-e.y0);
    if (d.type!=_DOUBLE_ || std::fabs(d._DOUBLE_val)>=1e-3*(1+std::fabs(num(e.y0)))) continue;
    const gen m=evd(sub(ev(SYM2(at_derive,*it,e.x))-sub(e.F,e.y,*it),e.x,e.x0+gen(0.3))); // (y'=x*sqrt(1-y^2): not -sin(x^2/2) too)
    if (m.type!=_DOUBLE_ || std::fabs(m._DOUBLE_val)<1e-2) w.push_back(*it);
  }
  return w.empty()?v:w;
}
gen steps_de_first(const gen & input,GIAC_CONTEXT){ // answer.cc, before giac: the solutions of the kinds solved in steps_dn.inc; 0: another
  ctx_=contextptr;
  { int n; if (ds_kind(input,n)){ const gen d=dn_value(input); return is_zero(d)?gen(vecteur(),_LIST__VECT):d; } } // (never giac's: 1)
  { deq e; if (de_base(input,e)){ steps_quiet q; q.in(input); const vecteur v=de_linear(e); if (!v.empty()) return gen(v,_LIST__VECT); } }
  return dn_value(input,true);
}
gen steps_de_value(const gen & input,const gen & s,GIAC_CONTEXT){ // answer.cc: the solutions s of input, a first order's, as above
  ctx_=contextptr;
  deq e;
  { int n; if (ds_kind(input,n)) return s; }
  if (!de_read(input,e)) return s;
  const bool no=s.type==_VECT?s._VECTptr->empty():is_zero(s); // (giac gave up, s=0 or empty: maybe as an exact one)
  const vecteur v=no && is_undef(e.h)?vecteur():de_sols(e,no?gen(vecteur()):s);
  if (!v.empty()) return gen(v,_LIST__VECT);
  const gen d=dn_value(input);
  return is_zero(d)?s:d;
}
// giac's solutions s satisfy L(y)=R+c for one c (L in y, maybe x): the same number at three x. c: the constant of y(a)=b, or
// undef: any. sg: c is C1 (1), -C1 (-1) or something else (0)
static NOINL gen de_letters(gen g,const gen & x){ // y'=-k(y-20): numbers for the letters besides x and the constant
  const vecteur ids=lidnt(g);
  EACH(it,ids) if (it->type==_IDNT && *it!=x && strcmp(it->_IDNTptr->id_name,"c_0") && evd(*it).type!=_DOUBLE_) g=sub(g,*it,gen(0.6+0.07*(it->_IDNTptr->id_name[0]%13)));
  return g;
}
static NOINL bool de_fits(const deq & e,const gen & s,const gen & L,const gen & R,const gen & c0,int & sg){
  const gen C(idn("c_0")),d=de_letters(sub(L,e.y,s)-R,e.x),c=is_undef(c0)?c0:de_letters(c0,e.x);
  const double cs[]={0.7,-1.1,0.3,-5};
  bool ok=false,p=true,m=true;
  for (int i=0;i<4;++i){
    double w=0; int n=0; bool same=true;
    for (int k=0;k<3;++k){
      const gen v=evd(sub(sub(d,C,cs[i]),e.x,e.ic?e.x0+gen(0.04*(k+1)):gen(0.4+0.2*k)));
      if (v.type!=_DOUBLE_ || !(std::fabs(v._DOUBLE_val)<1e6)) continue;
      const double t=v._DOUBLE_val,z=n?w:is_undef(c)?t:num(c);
      if (std::fabs(t-z)>1e-3*(1+std::fabs(z))) same=false; // (atan(tan(u)): another branch)
      w=t; ++n;
    }
    if (n<2 || !same) continue;
    ok=true;
    if (std::fabs(w-cs[i])>1e-3) p=false;
    if (std::fabs(w+cs[i])>1e-3) m=false;
  }
  sg=!ok?0:p?1:m?-1:0;
  return ok;
}
static NOINL gen de_int(const gen & f,gen & x){ // the integral as a part of the work; its value
  gen * const old=var_;
  var_=&x;
  const gen op=SYM2(at_integrate,f,x);
  S(R_PART,op);
  const gen r=pw_sub(op);
  var_=old;
  return has_op(r,*at_integrate)?gen(undef):r;
}
static NOINL gen de_plus(const gen & r,const gen & c){ return is_zero(r)?c:is_zero(c)?r:symb_plus(r,c); }
static const char * de_K_="C1"; // the constant's name (C2 in the second half of a second order's)
static NOINL gen de_giac(const deq & e,const gen & in){ // giac's solutions (a function named x: under another name, it found none)
  return ev(e.y==idn("x")?subst(in,e.y,idn("Y__"),true,CTX):in);
}
static NOINL bool de_run(deq & e,const gen & input){
  const gen yp=txt(pr(e.y)+"'"),K=txt("C"),K1=txt(de_K_);
  if (e.ic && is_zero(smp(ev(sub(e.F,e.y,e.y0))))){ // (y(1)=1 of y'=x(1-y^2))
    S(R_DEZERO,yp,line3("%0=0",sub(e.F,e.y,txt("("+pr(e.y0)+")")))); S(R_DESOL,symb_equal(e.y,e.y0));
    return true;
  }
  vecteur v=de_linear(e);
  if (v.empty()) v=de_sols(e,de_giac(e,input));
  if (v.empty() || v.size()>2) return false;
  gen L,R,u=undef; // L=R+C; u: L is k*ln|u|
  const bool sep=!is_undef(e.h);
  if (sep){
    const gen ih=rn(1/e.h);
    if (!e.std) S(R_DEFORM,yp,e.F);
    if (!dep(e.h,e.y)){ // y'=g(x)
      const gen f=norm(e.F);
      S(R_DEINT,e.y,SYM2(at_integrate,f,e.x));
      L=e.y; R=pw_sub(SYM2(at_integrate,f,e.x));
      if (has_op(R,*at_integrate)) return false;
    }
    else {
      const gen dx=txt("d"+pr(e.x)),dy=txt("d"+pr(e.y)),l=norm(ih),r=norm(e.g);
      S(R_DESEP,symb_prod(l,dy),is_one(e.g)?dx:symb_prod(r,dx));
      S(R_DEINT,SYM2(at_integrate,l,e.y),SYM2(at_integrate,r,e.x));
      L=de_int(l,e.y);
      if (is_undef(L)) return false;
      R=de_int(r,e.x);
    }
  }
  else {
    S(R_DESTD,symb_plus(yp,is_one(e.P)?e.y:is_minus_one(e.P)?symb_neg(e.y):symb_prod(norm(e.P),e.y)),e.Q);
    const gen I=de_int(norm(e.P),e.x);
    if (is_undef(I)) return false;
    gen J=I;
    const vecteur as=lop(I,at_abs);
    EACH(it,as) J=sub(J,*it,arg(*it)); // (x for |x|: a constant factor)
    const gen m=de_mu(J);
    if (has_op(m,*at_integrate) || !de_zero(ev(SYM2(at_derive,m,e.x))-e.P*m,e.x,e.y)) return false;
    S(R_DEMU,line3("exp(integrate(%0,%1))=%2",norm(e.P),e.x,m),0);
    const gen q=de_plain(m*e.Q);
    L=symb_prod(m,e.y);
    S(R_DEMUL,line3(is_one(m)?"%1'":"(%0*%1)'",m,e.y),q);
    S(R_DEINT,L,SYM2(at_integrate,norm(q),e.x));
    R=pw_sub(SYM2(at_integrate,norm(q),e.x));
    if (has_op(R,*at_integrate)) return false;
  }
  if (is_undef(R)) return false;
  gen c=undef;
  if (e.ic){
    const gen l=ev(sub(sub(L,e.y,e.y0),e.x,e.x0)),r=ev(sub(R,e.x,e.x0));
    c=smp(l-r);
    if (!finv(c)) return false;
    S(R_DECON,L,de_plus(R,K));
    S(R_DEIC,l,de_plus(r,K));
    S(R_EQV,K,c);
  }
  int sg=0,s1=0;
  for (unsigned i=0;i<v.size();++i){ if (!de_fits(e,v[i],L,R,c,s1)) return false; sg=i && s1!=sg?0:s1; }
  const gen k=e.ic?c:sg>0?K1:sg<0?symb_neg(K1):K;
  S(e.ic?R_DEPUT:R_DECON,L,de_plus(R,k));
  { gen f=L,t=1; // ln|u| or a number times it: |u|=e^(...)
    vecteur w; flat(at_prod,L,w);
    if (sep && !e.ic) EACH(it,w){ if (is(*it,at_ln) && is(arg(*it),at_abs)) u=arg(*it); else if (dep(*it,e.y)){ u=undef; break; } else t=t*(*it); }
    if (!is_undef(u)) S(R_DEEXP,u,SYM(at_exp,de_plus(rn(R/t),K))); }
  vecteur out;
  const gen C(idn("c_0"));
  for (unsigned i=0;i<v.size();++i){
    gen t=v[i];
    if (dep(t,C) && !is(t,at_plus)){ const gen x=expand(t,CTX); if (finv(x) && is(x,at_plus)) t=x; }
    out.push_back(symb_equal(e.y,sub(t,C,K1)));
  }
  if (!(L==e.y) || e.ic) S(!sep?R_DEDIV:e.ic || sg || de_K_[1]=='2'?R_DESOL:R_DESOLC,out.size()==1?out[0]:gen(out,_SEQ__VECT));
  if (sep && !e.ic && dep(e.h,e.y)){ // y=0 of y'=y^2: divided by, and in none of the others
    const gen z=solv(symb_equal(nmr(e.h),0),e.y);
    if (z.type==_VECT && z._VECTptr->size()<4) EACH(it,*z._VECTptr){
      const gen r=is(*it,at_equal)?arg(*it,1):*it;
      if (evf(r).type!=_DOUBLE_ || (finv(sub(v[0],C,0)) && is_zero(smp(ev(sub(v[0],C,0))-r)))) continue;
      S(R_DELOST,symb_equal(e.y,r));
    }
  }
  return true;
}
static NOINL bool de_steps(const gen & input){
  deq e;
  int n;
  if (!ds_kind(input,n) && de_read(input,e)){
    gen * const old=var_;
    const size_t m=mark();
    var_=&e.x;
    const bool ok=de_run(e,input);
    var_=old;
    if (ok) return true;
    cut(m);
  }
  vecteur v;
  return dn_run(input,v);
}
