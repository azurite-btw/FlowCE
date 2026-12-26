// steps_de.inc - included by steps.cc: desolve's steps, first order: y'=g(x)h(y) by separating the variables, y'+Py=Q by an
// integrating factor, with or without y(a)=b. giac's solution ends them, once it fits the line it is solved from.
struct deq { gen x,y,F,g,h,P,Q,x0,y0; bool ic,std; }; // y'=F; F=g*h (h undef: not separable) and -P*y+Q (P undef: not linear); std: typed as y'=... 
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
    flat(at_prod,_factor(k?_denom(F,CTX):_numer(F,CTX),CTX),w);
    EACH(it,w){
      const bool dy=dep(*it,y);
      if (dy && dep(*it,x)) return false;
      gen & r=dy?h:g;
      r=k?r/(*it):r*(*it);
    }
  }
  return true;
}
static NOINL bool de_read(const gen & typed,deq & e){
  const gen input=typed.type==_SYMB && has_num_coeff(arg(typed))?symbolic(typed._SYMBptr->sommet,exact(arg(typed),CTX)):typed; // (0.1y: y/10)
  if (!is(input,at_desolve)) return false;
  const vecteur a=arg(input).type==_VECT && arg(input).subtype==_SEQ__VECT?*arg(input)._VECTptr:vecteur(1,arg(input));
  if (a.empty() || a.size()>3) return false;
  vecteur q;
  if (a[0].type==_VECT) q=*a[0]._VECTptr; else if (is(a[0],at_and)) q=*arg(a[0])._VECTptr; else q.push_back(a[0]);
  if (q.empty() || q.size()>2 || !is(q[0],at_equal)) return false;
  const vecteur ds=lop(q[0],at_derive);
  if (ds.empty()) return false;
  const gen d=arg(ds[0]);
  e.y=d.type==_VECT?d[0]:d;
  e.x=a.size()==3?a[1]:d.type==_VECT && d._VECTptr->size()==2?d[1]:gen(identificateur("x"));
  if (e.x.type!=_IDNT || e.y.type!=_IDNT || (a.size()>1 && !(a.back()==e.y))) return false;
  const gen D(identificateur("D__"));
  gen l,r,p,s;
  if (!de_put(arg(q[0],0),e.y,D,l) || !de_put(arg(q[0],1),e.y,D,r)) return false;
  if (!is_linear_wrt(ev(l)-ev(r),D,p,s,CTX) || is_zero(p)) return false;
  e.std=l==D && !dep(r,D);
  e.F=e.std?ev(r):_factor(-s/p,CTX);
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
      if (finv(g) && finv(h) && is_zero(_simplify(e.F-g*h,CTX))){ e.g=g; e.h=h; }
    }
  }
  if (!is_undef(e.h) && evf(e.g).type==_DOUBLE_ && is_strictly_positive(-e.g,CTX) && dep(ev(symbolic(at_derive,makesequence(e.h,e.y))),e.y)){ e.g=-e.g; e.h=-e.h; } // (dy/(y-y^2)=dx, not dy/(y^2-y)=-dx)
  if (is_linear_wrt(e.F,e.y,p,s,CTX)){ e.P=rn(-p); e.Q=rn(s); }
  return !is_undef(e.h) || !is_undef(e.P);
}
static NOINL gen d2_sort(const gen & g,const gen & x); // (below)
// second order, a*y''+b*y'+c*y=0 with numbers a, b, c, with or without two values (y(0)=1, y'(0)=0)
struct deq2 { gen x,y,a,b,c,eq; int n; gen at[2],val[2]; bool der[2]; };
static NOINL int d2_order(const gen & g,const gen & y){ // y, y', y'': 0, 1, 2; -1: something else
  if (g==y) return 0;
  if (!is(g,at_derive)) return -1;
  const gen f=arg(g);
  if (f.type!=_VECT){ const int k=d2_order(f,y); return k<0?k:k+1; }
  const int k=d2_order(f[0],y);
  if (k<0 || f._VECTptr->size()>3) return -1;
  return f._VECTptr->size()==3?(f[2].type==_INT_?k+f[2].val:-1):k+1;
}
static NOINL gen d2_put(const gen & g,const gen & y,const gen & D1,const gen & D2){ // y' and y'' as letters
  if (g.type==_VECT){ vecteur v(*g._VECTptr); for (iterateur it=v.begin();it!=v.end();++it) *it=d2_put(*it,y,D1,D2); return gen(v,g.subtype); }
  if (g.type!=_SYMB) return g;
  const int k=d2_order(g,y);
  if (k>0) return k==1?D1:k==2?D2:gen(undef);
  if (is(g,at_of) && arg(g).type==_VECT){ const int j=d2_order(arg(g,0),y); if (j>=0) return j==0?y:j==1?D1:j==2?D2:gen(undef); }
  return symbolic(g._SYMBptr->sommet,d2_put(arg(g),y,D1,D2));
}
static NOINL bool d2_read(const gen & typed,deq2 & e){
  const gen input=typed.type==_SYMB && has_num_coeff(arg(typed))?symbolic(typed._SYMBptr->sommet,exact(arg(typed),CTX)):typed;
  if (!is(input,at_desolve)) return false;
  const vecteur a=arg(input).type==_VECT && arg(input).subtype==_SEQ__VECT?*arg(input)._VECTptr:vecteur(1,arg(input));
  if (a.empty() || a.size()>3) return false;
  vecteur q;
  if (a[0].type==_VECT) q=*a[0]._VECTptr; else q.push_back(a[0]);
  if (q.empty() || (q.size()!=1 && q.size()!=3) || !is(q[0],at_equal)) return false;
  const vecteur ds=lop(q[0],at_derive);
  if (ds.empty()) return false;
  gen d=ds[0];
  e.x=a.size()==3?a[1]:gen(identificateur("x"));
  while (is(d,at_derive)) d=arg(d).type==_VECT?arg(d,0):arg(d);
  e.y=d; e.eq=q[0];
  if (e.x.type!=_IDNT || e.y.type!=_IDNT || (a.size()>1 && !(a.back()==e.y))) return false;
  const gen D1(identificateur("D__")),D2(identificateur("E__"));
  gen t=ev(d2_put(arg(q[0],0),e.y,D1,D2))-ev(d2_put(arg(q[0],1),e.y,D1,D2)),r;
  if (has_op(t,*at_derive) || !is_linear_wrt(t,D2,e.a,r,CTX) || is_zero(e.a)) return false;
  t=r;
  if (!is_linear_wrt(t,D1,e.b,r,CTX)) return false;
  t=r;
  if (!is_linear_wrt(t,e.y,e.c,r,CTX) || !is_zero(rn(r))) return false;
  e.a=rn(e.a); e.b=rn(e.b); e.c=rn(e.c);
  if (evf(e.a).type!=_DOUBLE_ || evf(e.b).type!=_DOUBLE_ || evf(e.c).type!=_DOUBLE_) return false;
  if (is_strictly_positive(-e.a,CTX)){ e.a=rn(-e.a); e.b=rn(-e.b); e.c=rn(-e.c); }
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
static NOINL gen d2_diff(const gen & g,const gen & x){ return ev(symbolic(at_derive,makesequence(g,x))); }
static NOINL gen d2_one(const gen & g){ return g.type==_VECT && g._VECTptr->size()==1?g._VECTptr->front():g; } // ([y]: y)
static NOINL bool d2_run(deq2 & e,const gen & input){
  const gen C1(identificateur("c_0")),C2(identificateur("c_1")),K1=txt("C1"),K2=txt("C2"),r(identificateur("r"));
  gen g=d2_one(ev(symbolic(input._SYMBptr->sommet,makesequence(e.eq,e.x,e.y)))); // (without its values: the constants in it; at_desolve itself would not quote y')
  if (!dep(g,C1) || !dep(g,C2)) return false;
  g=d2_sort(g,e.x);
  const gen s=d2_diff(g,e.x);
  if (!zn(_simplify(e.a*d2_diff(s,e.x)+e.b*s+e.c*g,CTX))) return false;
  S(R_D2TRY,line3("%0=exp(r*%1)",e.y,e.x)); S(R_ALINE,line3("%0'=r*exp(r*%1)",e.y,e.x)); S(R_ALINE,line3("%0''=r^2*exp(r*%1)",e.y,e.x));
  const gen p=norm(e.a*symb_pow(r,2)+e.b*r+e.c);
  S(R_D2CHAR,line3("%0=0",p));
  nest_eq(symb_equal(p,0),r);
  const gen D=rn(e.b*e.b-4*e.a*e.c),Y=sub(sub(g,C1,K1),C2,K2);
  S(is_zero(D)?R_D2ONE:spos(D)?R_D2REAL:R_D2CPX,line3("%0=%1",e.y,Y));
  if (!e.n) return true;
  gen q[2],m[2][2]; // (q: the solution, its derivative)
  q[0]=g; q[1]=norm(s);
  bool shown=false;
  for (int i=0;i<2;++i){
    const gen & h=q[e.der[i]];
    if (e.der[i] && !shown){ shown=true; S(R_D2DER,line3("%0'=%1",e.y,sub(sub(h,C1,K1),C2,K2))); }
    const gen v=sub(h,e.x,e.at[i]);
    for (int j=0;j<2;++j) m[i][j]=_simplify(ev(sub(sub(v,C1,1-j),C2,j)),CTX);
    S(R_DEIC,ev(m[i][0]*K1+m[i][1]*K2),e.val[i]);
  }
  const gen det=_simplify(m[0][0]*m[1][1]-m[0][1]*m[1][0],CTX);
  if (is_zero(det)) return false;
  const gen c1=_simplify((e.val[0]*m[1][1]-e.val[1]*m[0][1])/det,CTX),c2=_simplify((m[0][0]*e.val[1]-m[1][0]*e.val[0])/det,CTX),f=d2_one(ev(input));
  if (!zn(_simplify(f-sub(sub(g,C1,c1),C2,c2),CTX))) return false;
  S(R_D2SYS,line3("C1=%0,C2=%1",c1,c2));
  S(R_DESOL,symb_equal(e.y,f));
  return true;
}
int steps_de_able(const char * s,GIAC_CONTEXT){ // offered: read and of a kind known here
  ctx_=contextptr;
  const gen g(s,contextptr);
  { deq e; if (de_read(g,e)) return true; }
  deq2 e;
  return d2_read(g,e);
}
// giac's solutions v, made right: only those through the given point (sqrt(x^2+4), not -sqrt(x^2+4) too), and y'=(2x+1)(4-y),
// which giac leaves as an integral or, with a point, as nothing
static NOINL vecteur de_sols(deq & e,const gen & s){
  vecteur v=s.type==_VECT?*s._VECTptr:vecteur(1,s),w;
  gen p,q;
  if (!is_undef(e.h) && (v.empty() || has_op(s,*at_integrate)) && dep(e.h,e.y) && is_linear_wrt(e.h,e.y,p,q,CTX)){
    const gen G=ev(symbolic(at_integrate,makesequence(rn(p*e.g),e.x)));
    if (!finv(G) || has_op(G,*at_integrate)) return v;
    const gen r=rn(-q/p);
    return vecteur(1,symb_plus(r,e.ic?symb_prod(rn(e.y0-r),symbolic(at_exp,rn(G-ev(sub(G,e.x,e.x0))))):symb_prod(gen(identificateur("c_0")),symbolic(at_exp,G))));
  }
  if (!e.ic || v.size()<2) return v;
  EACH(it,v){
    const gen d=evalf_double(ev(sub(*it,e.x,e.x0))-e.y0,1,CTX);
    if (d.type!=_DOUBLE_ || std::fabs(d._DOUBLE_val)>=1e-3*(1+std::fabs(num(e.y0)))) continue;
    const gen m=evalf_double(sub(ev(symbolic(at_derive,makesequence(*it,e.x)))-sub(e.F,e.y,*it),e.x,e.x0+gen(0.3)),1,CTX); // (y'=x*sqrt(1-y^2): not -sin(x^2/2) too)
    if (m.type!=_DOUBLE_ || std::fabs(m._DOUBLE_val)<1e-2) w.push_back(*it);
  }
  return w.empty()?v:w;
}
// giac's c_0 and c_1 of a second order's solution g as books place them (its order changed from run to run): C1 with e^(rx), not
// x e^(rx), with the cosine, with the larger exponent
static NOINL gen d2_sort(const gen & g,const gen & x){
  const gen C1(identificateur("c_0")),C2(identificateur("c_1"));
  if (!dep(g,C1) || !dep(g,C2)) return g;
  const gen o=sub(sub(g,C1,0),C2,0),y1=sub(sub(g,C1,1),C2,0)-o,y2=sub(sub(g,C1,0),C2,1)-o;
  const double a=num(ev(sub(y1,x,0))),b=num(ev(sub(y2,x,0)));
  const bool za=std::fabs(a)<1e-6,zb=std::fabs(b)<1e-6;
  if (za!=zb?!za:!(num(ev(sub(y2,x,1)))>num(ev(sub(y1,x,1))))) return g;
  const gen t(identificateur("t__"));
  return sub(sub(sub(g,C1,t),C2,C1),t,C2);
}
gen steps_de_value(const gen & input,const gen & s,GIAC_CONTEXT){ // answer.cc: the solutions s of input as above
  ctx_=contextptr;
  deq e;
  if (de_read(input,e)) return gen(de_sols(e,s),_LIST__VECT);
  const gen f=arg(input),x=f.type==_VECT && f.subtype==_SEQ__VECT && f._VECTptr->size()==3?f[1]:gen(identificateur("x"));
  if (s.type!=_VECT) return d2_sort(s,x);
  vecteur v(*s._VECTptr);
  for (iterateur it=v.begin();it!=v.end();++it) *it=d2_sort(*it,x);
  return gen(v,s.subtype);
}
// giac's solutions s satisfy L(y)=R+c for one c (L in y, maybe x): the same number at three x. c: the constant of y(a)=b, or
// undef: any. sg: c is C1 (1), -C1 (-1) or something else (0)
static NOINL bool de_fits(const deq & e,const gen & s,const gen & L,const gen & R,const gen & c,int & sg){
  const gen C(identificateur("c_0")),d=sub(L,e.y,s)-R;
  const double cs[]={0.7,-1.1,0.3,-5};
  bool ok=false,p=true,m=true;
  for (int i=0;i<4;++i){
    double w=0; int n=0; bool same=true;
    for (int k=0;k<3;++k){
      const gen v=evalf_double(sub(sub(d,C,cs[i]),e.x,e.ic?e.x0+gen(0.04*(k+1)):gen(0.4+0.2*k)),1,CTX);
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
  const gen op=symbolic(at_integrate,makesequence(f,x));
  S(R_PART,op);
  const gen r=pw_sub(op);
  var_=old;
  return has_op(r,*at_integrate)?gen(undef):r;
}
static NOINL gen de_plus(const gen & r,const gen & c){ return is_zero(r)?c:is_zero(c)?r:symb_plus(r,c); }
static NOINL bool de_run(deq & e,const gen & input){
  const gen yp=txt(pr(e.y)+"'"),K=txt("C"),K1=txt("C1");
  if (e.ic && is_zero(_simplify(ev(sub(e.F,e.y,e.y0)),CTX))){ // (y(1)=1 of y'=x(1-y^2))
    S(R_DEZERO,yp,line3("%0=0",sub(e.F,e.y,txt("("+pr(e.y0)+")")))); S(R_DESOL,symb_equal(e.y,e.y0));
    return true;
  }
  const vecteur v=de_sols(e,ev(input));
  if (v.empty() || v.size()>2) return false;
  gen L,R,u=undef; // L=R+C; u: L is k*ln|u|
  const bool sep=!is_undef(e.h);
  if (sep){
    const gen ih=rn(1/e.h);
    if (!e.std) S(R_DEFORM,yp,e.F);
    if (!dep(e.h,e.y)){ // y'=g(x)
      const gen f=norm(e.F);
      S(R_DEINT,e.y,symbolic(at_integrate,makesequence(f,e.x)));
      L=e.y; R=pw_sub(symbolic(at_integrate,makesequence(f,e.x)));
      if (has_op(R,*at_integrate)) return false;
    }
    else {
      const gen dx=txt("d"+pr(e.x)),dy=txt("d"+pr(e.y)),l=norm(ih),r=norm(e.g);
      S(R_DESEP,symb_prod(l,dy),is_one(e.g)?dx:symb_prod(r,dx));
      S(R_DEINT,symbolic(at_integrate,makesequence(l,e.y)),symbolic(at_integrate,makesequence(r,e.x)));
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
    const gen m=_simplify(ev(symbolic(at_exp,J)),CTX);
    if (has_op(m,*at_integrate) || !is_zero(_simplify(ev(symbolic(at_derive,makesequence(m,e.x)))-e.P*m,CTX))) return false;
    S(R_DEMU,line3("exp(integrate(%0,%1))=%2",norm(e.P),e.x,m),0);
    const gen q=_simplify(m*e.Q,CTX);
    L=symb_prod(m,e.y);
    S(R_DEMUL,line3(is_one(m)?"%1'":"(%0*%1)'",m,e.y),q);
    S(R_DEINT,L,symbolic(at_integrate,makesequence(norm(q),e.x)));
    R=pw_sub(symbolic(at_integrate,makesequence(norm(q),e.x)));
    if (has_op(R,*at_integrate)) return false;
  }
  if (is_undef(R)) return false;
  gen c=undef;
  if (e.ic){
    const gen l=ev(sub(sub(L,e.y,e.y0),e.x,e.x0)),r=ev(sub(R,e.x,e.x0));
    c=_simplify(l-r,CTX);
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
    if (!is_undef(u)) S(R_DEEXP,u,symbolic(at_exp,de_plus(rn(R/t),K))); }
  vecteur out;
  const gen C(identificateur("c_0"));
  for (unsigned i=0;i<v.size();++i){
    gen t=v[i];
    if (dep(t,C) && !is(t,at_plus)){ const gen x=expand(t,CTX); if (finv(x) && is(x,at_plus)) t=x; }
    out.push_back(symb_equal(e.y,sub(t,C,K1)));
  }
  if (!(L==e.y) || e.ic) S(!sep?R_DEDIV:e.ic || sg?R_DESOL:R_DESOLC,out.size()==1?out[0]:gen(out,_SEQ__VECT));
  if (sep && !e.ic && dep(e.h,e.y)){ // y=0 of y'=y^2: divided by, and in none of the others
    const gen z=_solve(makesequence(symb_equal(_numer(e.h,CTX),0),e.y),CTX);
    if (z.type==_VECT && z._VECTptr->size()<4) EACH(it,*z._VECTptr){
      const gen r=is(*it,at_equal)?arg(*it,1):*it;
      if (evf(r).type!=_DOUBLE_ || (finv(sub(v[0],C,0)) && is_zero(_simplify(ev(sub(v[0],C,0))-r,CTX)))) continue;
      S(R_DELOST,symb_equal(e.y,r));
    }
  }
  return true;
}
static NOINL bool de_steps(const gen & input){
  deq e;
  deq2 e2;
  const bool one=de_read(input,e);
  if (!one && !d2_read(input,e2)) return false;
  gen * const old=var_;
  const size_t m=mark();
  var_=one?&e.x:&e2.x;
  const bool ok=one?de_run(e,input):d2_run(e2,input);
  var_=old;
  if (!ok) cut(m);
  return ok;
}
