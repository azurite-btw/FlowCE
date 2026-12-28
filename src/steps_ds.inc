// steps_ds.inc - included by steps.cc: systems of differential equations, x'=y and y'=-x typed one after the other or as y'=A*y+b with
// a matrix A (giac read the first as something else: 1). Two of them with numbers before x and y: one function is taken out, which
// leaves an equation of the second order, d2_run's. Three, or numbers that change with t: giac's matrix form, the answer alone.
struct dsq { gen x,x0; vecteur u,F,u0; bool mat; }; // u_i'=F_i in x; u(x0)=u0, or u0 empty
static NOINL int ds_find(const vecteur & u,gen f){ // the number of the function f or f(t) in u; -1: none
  if (is(f,at_of) && arg(f).type==_VECT) f=arg(f,0);
  for (unsigned i=0;i<u.size();++i) if (u[i]==f) return i;
  return -1;
}
static NOINL gen ds_put(const gen & g,const dsq & e,const vecteur & D){ // x', x'(t) as D_i, x(t) as x; undef: x''
  if (g.type==_VECT){ vecteur v(*g._VECTptr); for (iterateur it=v.begin();it!=v.end();++it) *it=ds_put(*it,e,D); return gen(v,g.subtype); }
  if (g.type!=_SYMB) return g;
  const bool d=is(g,at_derive);
  const gen f=d && arg(g).type==_VECT?arg(g,0):d?arg(g):g;
  if (d || is(g,at_of)){
    const int k=ds_find(e.u,f);
    if (k>=0) return d?D[k]:e.u[k];
    if (d) return undef;
  }
  return symbolic(g._SYMBptr->sommet,ds_put(arg(g),e,D));
}
// 0: no system, 1: read, -1: one not solved here
static NOINL int ds_read(const gen & typed,dsq & e){
  vecteur a,D;
  if (!de_args(typed,a,8)) return 0;
  vecteur q;
  if (a[0].type==_VECT) q=*a[0]._VECTptr; else flat(at_and,a[0],q);
  gen v=undef;
  unsigned n=0;
  bool second=false;
  EACH(it,q){
    const vecteur ds=lop(*it,at_derive);
    if (!ds.empty() && &*it==&q[n]) ++n;
    EACH(jt,ds){
      const gen d=arg(*jt),f=d.type==_VECT?d[0]:d,g=is(f,at_of) && arg(f).type==_VECT?arg(f,0):f;
      if (d.type==_VECT && d._VECTptr->size()==2) v=d[1]; else if (is(f,at_of) && arg(f,1).type==_IDNT) v=arg(f,1);
      if (g.type!=_IDNT) second=true;
      else if (ds_find(e.u,g)<0) e.u.push_back(g);
    }
  }
  if (e.u.empty()) return 0;
  e.mat=false;
  if (e.u.size()==1){ // y'=A*y+b
    if (n!=1 || q.size()>2 || second || !is(q[0],at_equal) || !is(arg(q[0],0),at_derive)) return 0;
    const gen y=e.u[0],w=makevecteur(idn("y1"),idn("y2"));
    if (pr(ev(arg(q[0],1))).find('[')==std::string::npos) return 0;
    e.x=a.size()==3?a[1]:is_undef(v)?gen(idn("x")):v;
    const gen r=ev(sub(arg(q[0],1),y,w));
    if (e.x.type!=_IDNT || r.type!=_VECT || r._VECTptr->size()!=2 || r[0].type==_VECT || r[1].type==_VECT || dep(r,y)) return 0;
    if (q.size()==2){
      if (!is(q[1],at_equal) || !is(arg(q[1],0),at_of) || !(arg(arg(q[1],0),0)==y)) return 0;
      const gen t=ev(arg(q[1],1));
      if (t.type!=_VECT || t._VECTptr->size()!=2) return 0;
      e.x0=ev(arg(arg(q[1],0),1)); e.u0=*t._VECTptr;
    }
    e.mat=true; e.u=*w._VECTptr; e.F=*r._VECTptr;
    return 1;
  }
  n=e.u.size();
  if (second || n>3 || (q.size()!=n && q.size()!=2*n)) return -1;
  if (a.size()>1 && a[1].type==_IDNT && (a.size()>2 || ds_find(e.u,a[1])<0)) v=a[1]; // (desolve([...],t,[x,y]))
  if (is_undef(v)) v=idn(ds_find(e.u,idn("x"))>=0 || (dep(q,idn("t")) && !dep(q,idn("x")))?"t":"x");
  if (v.type!=_IDNT || ds_find(e.u,v)>=0) return -1;
  e.x=v;
  static const char * const nd[]={"D__","E__","F__"};
  for (unsigned i=0;i<n;++i) D.push_back(idn(nd[i]));
  vecteur l;
  for (unsigned i=0;i<n;++i){
    if (!is(q[i],at_equal)) return -1;
    const gen t=ds_put(q[i],e,D);
    l.push_back(symb_equal(ev(arg(t,0)),ev(arg(t,1))));
    if (is_undef(arg(l[i],0)) || is_undef(arg(l[i],1))) return -1;
  }
  gen s=undef;
  { bool own=true; // (typed as x'=..., y'=...: nothing to solve)
    e.F=vecteur(n);
    vecteur seen(n);
    EACH(it,l){ const int k=ds_find(D,arg(*it,0)); own=own && k>=0; if (k>=0){ e.F[k]=arg(*it,1); seen[k]=1; } }
    EACH(it,seen) own=own && is_one(*it);
    EACH(it,D) own=own && !dep(e.F,*it);
    if (!own){ s=_linsolve(makesequence(l,D),CTX); if (s.type!=_VECT || s._VECTptr->size()!=n) return -1; e.F=*s._VECTptr; } }
  EACH(it,D) if (dep(e.F,*it)) return -1;
  if (!finv(e.F)) return -1;
  if (q.size()==n) return 1;
  e.u0=vecteur(n,undef);
  for (unsigned i=n;i<2*n;++i){ // x(0)=1, y(0)=0
    if (!is(q[i],at_equal) || !is(arg(q[i],0),at_of) || arg(arg(q[i],0)).type!=_VECT) return -1;
    const int k=ds_find(e.u,arg(arg(q[i],0),0));
    const gen p=ev(arg(arg(q[i],0),1)),w=ev(arg(q[i],1));
    if (k<0 || !finv(w) || evd(p).type!=_DOUBLE_ || (i>n && !is_zero(ratn(p-e.x0)))) return -1;
    e.x0=p; e.u0[k]=w;
  }
  EACH(it,e.u0) if (is_undef(*it)) return -1;
  return 1;
}
static NOINL gen ds_nums(gen g,const gen & x){ // c_0... and the letters as numbers
  static const char * const c[]={"c_0","c_1","c_2"};
  for (int i=0;i<3;++i) g=sub(g,idn(c[i]),gen(0.7-0.9*i));
  return de_letters(g,x);
}
static NOINL bool ds_ok(const dsq & e,const vecteur & s){ // s solves it: at a few numbers, and at x0
  int n=0;
  for (unsigned i=0;i<s.size();++i){
    if (!finv(s[i])) return false;
    const gen d0=ev(D(s[i],e.x)),z=ds_nums(ev(d0-subst(e.F[i],e.u,s,false,CTX)),e.x),d=ds_nums(d0,e.x);
    for (int k=0;k<2;++k){
      const gen p=e.u0.empty()?gen(0.23+0.31*k):ev(e.x0+gen(0.13*(k+1))),v=evd(sub(z,e.x,p)),w=evd(sub(d,e.x,p));
      if (v.type!=_DOUBLE_ || w.type!=_DOUBLE_) continue;
      if (std::fabs(v._DOUBLE_val)>1e-3*(1+std::fabs(w._DOUBLE_val))) return false;
      ++n;
    }
    if (!e.u0.empty()){
      const gen v=evd(sub(ds_nums(s[i]-e.u0[i],e.x),e.x,e.x0));
      if (v.type!=_DOUBLE_ || std::fabs(v._DOUBLE_val)>1e-3) return false;
    }
  }
  return n==2*int(s.size());
}
static NOINL gen ds_const(const gen & g){ return subst(g,makevecteur(idn("c_0"),idn("c_1")),makevecteur(txt("C1"),txt("C2")),false,CTX); }
static NOINL gen ds_tidy(const gen & g){ return ratn(g); } // (simplify: 26 of the 42 s of x'=x-5y,y'=x-3y on the calculator)
static NOINL bool ds_two(const dsq & e,vecteur & s){ // two, numbers or letters before x and y
  gen A[2][2],f[2];
  for (int i=0;i<2;++i){
    gen r=e.F[i],t;
    for (int j=0;j<2;++j){ if (!is_linear_wrt(r,e.u[j],A[i][j],t,CTX)) return false; r=t; }
    f[i]=ratn(r);
    if (dep(f[i],e.u[0]) || dep(f[i],e.u[1])) return false;
    for (int j=0;j<2;++j){ A[i][j]=rn(A[i][j]); if (dep(A[i][j],e.x) || dep(A[i][j],e.u[0]) || dep(A[i][j],e.u[1])) return false; }
  }
  const int k=!is_zero(A[0][1])?0:1,o=1-k; // u_k stays, u_o goes
  const bool ic=!e.u0.empty();
  if (is_zero(A[k][o])){ // each one alone
    S(R_DSONE,line3("%0'=%1",e.u[0],e.F[0])); PL(R_ALINE,"%0'=%1",e.u[1],e.F[1]);
    for (int i=0;i<2;++i){
      const vecteur v=dn_first(e.F[i],e.x,e.u[i],ic,e.x0,ic?e.u0[i]:gen(0));
      if (v.size()!=1) return false;
      s.push_back(i?sub(v[0],idn("c_0"),idn("c_1")):v[0]);
    }
    return true;
  }
  const gen & u=e.u[k],& w=e.u[o],& b=A[k][o];
  const gen up=txt(pr(u)+"'");
  PL(R_DSFOR,"%0=%1",w,positive_first(ratn((up-A[k][k]*u-f[k])/b)));
  deq2 d;
  d.x=e.x; d.y=u; d.a=1; d.b=ratn(-A[0][0]-A[1][1]); d.c=ratn(A[0][0]*A[1][1]-A[0][1]*A[1][0]);
  d.g=ratn(D(f[k],e.x)-A[o][o]*f[k]+b*f[o]);
  d.eq=d.F=undef; d.ce=false; d.lin=true; d.n=ic?2:0; d.k=makevecteur(d.c,d.b,d.a);
  PL(R_DSPUT,"%0=%1",dn_primes(d),d.g);
  if (ic){
    d.at[0]=d.at[1]=e.x0; d.der[0]=false; d.der[1]=true;
    d.val[0]=e.u0[k]; d.val[1]=ev(sub(subst(e.F[k],e.u,e.u0,false,CTX),e.x,e.x0));
    PL(R_DSAT,"%0'(%1)=%2",u,e.x0,d.val[1]);
  }
  vecteur r;
  if (!d2_run(d,r) || r.size()!=1) return false;
  const gen z=ev((D(r[0],e.x)-A[k][k]*r[0]-f[k])/b),C1(idn("c_0")),C2(idn("c_1"));
  gen p=ev(sub(sub(z,C1,0),C2,0)),W=ds_tidy(p);
  for (int i=0;i<2 && !ic;++i){ const gen t=ds_tidy(ev(sub(sub(z,i?C2:C1,1),i?C1:C2,0)-p)); W=i?symb_plus(W,C2*t):C1*t+W; if (i) W=ev(W); }
  const gen h=ratn(-d.b/2),E=ev(SYM(at_exp,h*e.x));
  if (!is_zero(h) && de_sign(ratn(d.b*d.b-4*d.c))<=0 && is_zero(d.g)){ // one power of e in all of it: in front
    const gen q=ds_tidy(ev(p/E)),q1=ic?gen(0):ds_tidy(ev((sub(sub(z,C1,1),C2,0)-p)/E)),q2=ic?gen(0):ds_tidy(ev((sub(sub(z,C2,1),C1,0)-p)/E));
    if (!has_op(makevecteur(q,q1,q2),*at_exp)) W=ic && is_zero(q)?gen(0):symb_prod(E,ic?q:symb_plus(C1*q1,C2*q2));
  }
  s=vecteur(2);
  s[k]=ic?ds_tidy(r[0]):r[0]; s[o]=W;
  PL(R_DSBACK,"%0=%1",w,ds_const(W));
  return true;
}
static NOINL bool ds_giac(const dsq & e,vecteur & s){ // giac's y'=A*y+b
  const unsigned n=e.u.size();
  vecteur A,f;
  EACH(it,e.F){
    vecteur a;
    gen r=*it,c,t;
    EACH(jt,e.u){ if (!is_linear_wrt(r,*jt,c,t,CTX)) return false; a.push_back(rn(c)); r=t; }
    if (evd(a).type!=_VECT || dep(a,e.x)) return false;
    EACH(jt,e.u) if (dep(a,*jt) || dep(r,*jt)) return false;
    A.push_back(a); f.push_back(ratn(r));
  }
  const gen y(idn("Y__"));
  gen r=symb_prod(gen(A,_MATRIX__VECT),y);
  bool z=true;
  EACH(it,f) if (!is_zero(*it)) z=false; // (z && is_zero: refused, v15_flagcheck)
  if (!z) r=symb_plus(r,f);
  gen q=symb_equal(SYM(at_derive,y),r);
  if (!e.u0.empty()) q=makevecteur(q,symb_equal(symb_of(y,e.x0),e.u0));
  r=ev(dn_call(q,e.x,y));
  while (r.type==_VECT && r._VECTptr->size()==1) r=r[0];
  if (r.type!=_VECT || r._VECTptr->size()!=n) return false;
  s.clear();
  EACH(it,*r._VECTptr) s.push_back(ds_tidy(*it));
  return true;
}
static NOINL bool ds_run(dsq & e,vecteur & out){
  vecteur s;
  const size_t m=mark();
  gen * const old=var_;
  var_=&e.x;
  bool ok=e.u.size()==2 && ds_two(e,s); // (checked by its own steps; tools/bench/dschk.py)
  if (!ok){ cut(m); ok=ds_giac(e,s) && ds_ok(e,s); }
  var_=old;
  if (!ok) return false;
  if (e.mat) out.push_back(gen(s));
  else for (unsigned i=0;i<s.size();++i) out.push_back(symb_equal(e.u[i],s[i]));
  return true;
}
static NOINL int ds_kind(const gen & typed,int & n){ dsq e; const int k=ds_read(typed,e); n=e.u.size(); return k; }
static NOINL bool ds_solve(const gen & input,vecteur & out,bool & ok){ // a system: ok, solved
  dsq e;
  const int k=ds_read(input,e);
  if (k) ok=k>0 && ds_run(e,out);
  return k!=0;
}
