// steps_nl.inc - included by steps.cc: systems of equations that are not all linear, 2 to 5 letters, by substitution (xy=6 and
// x+y=5; Lagrange's y=2kx, x=2ky, x^2+y^2=8, which giac does not solve): a letter alone is put into the others, a product
// that is 0 makes cases, an equation in one letter is solved.
static NOINL void nest_eq(const gen & q,const gen & x){ // the steps of q solved for x, inside this one; none: left out
  gen * const old=var_; gen v=x;
  const size_t m=mark();
  const int h=steps_method;
  var_=&v; ++depth_; steps_method=0;
  if (!eq_steps(SYM2(at_solve,q,x))) cut(m);
  --depth_; var_=old; steps_method=h; steps_methods=0; steps_method_name="";
}
struct nls { vecteur v; std::vector<vecteur> sol; int calls; bool bad; }; // the letters; the points; work done (bounded)
static NOINL gen nl_poly(const gen & e){ return nmr(rn(e)); } // e=0 without its denominator
static NOINL int nl_letters(const gen & e,const vecteur & v,int & k){ // how many of v are in e; the last one: k
  int n=0;
  for (unsigned i=0;i<v.size();++i) if (dep(e,v[i])){ ++n; k=i; }
  return n;
}
static NOINL gen nl_eq(const gen & e){ // e=0 as it reads best: x^2+y^2-5 = 0 as x^2+y^2=5
  vecteur t;
  gen f=evx(e),c=0;
  flat(at_plus,f,t);
  EACH(it,t) if (evf(*it).type==_DOUBLE_) c=c+*it;
  c=evn(c); f=eva(f,c);
  if (negp(f)){ f=evn(f); c=evn(c); }
  return symb_equal(norm(f),c);
}
static NOINL void nl_lines(int rule,const vecteur & E){ EACH(it,E){ const gen q=nl_eq(*it); S(rule,arg(q,0),arg(q,1)); rule=R_ACONT; } }
static NOINL bool nl_put(const vecteur & E,int skip,const gen & a,const gen & b,vecteur & F){ // b for a in the others; the ones always true left out
  for (int i=0;i<(int)E.size();++i){
    if (i==skip) continue;
    const gen p=nl_poly(sub(E[i],a,b));
    if (is_undef(p) || taille(p,300)>200) return false;
    if (!is_zero(p)) F.push_back(p);
  }
  return true;
}
static NOINL vecteur nl_eqs(const vecteur & v,const vecteur & p){ // x=1, y=2
  vecteur l;
  for (unsigned i=0;i<v.size();++i) l.push_back(symb_equal(v[i],p[i]));
  return l;
}
static NOINL bool nl_lin(const gen & e,const gen & x,gen & m,gen & b){ return dep(e,x) && is_linear_wrt(e,x,m,b,CTX); } // e=m x+b, x in it
// the points from the letters' values so far (P: pairs letter, value) once no equation is left
static NOINL bool nl_point(nls & s,const vecteur & P){
  vecteur p(s.v);
  EACH(k,P) EACHW(it,p) if (dep(*it,(*k)[0])) *it=ev(sub(*it,(*k)[0],(*k)[1])); // (each value holds letters found later only)
  EACHW(it,p){
    if (is_undef(*it) || is_inf(*it)){ S(R_NLNO,txt("0!=0")); return true; } // (a letter divided by is 0 there: its own case)
    *it=nrm(*it);
    if (evf(*it).type!=_DOUBLE_ || has_op(*it,*at_rootof)) return false; // (a letter is free: endless many)
  }
  const vecteur l=nl_eqs(s.v,p);
  S(R_NLPT,gen(l,_SEQ__VECT));
  for (unsigned j=0;j<s.sol.size();++j){
    bool same=true;
    for (unsigned i=0;i<p.size() && same;++i) same=std::fabs(num(p[i]-s.sol[j][i]))<1e-4*(1+std::fabs(num(p[i])));
    if (same) return true;
  }
  if (s.sol.size()>15) return false;
  s.sol.push_back(p);
  return true;
}
static NOINL bool nl_run(nls & s,const vecteur & E,const vecteur & P,int lev);
static NOINL bool nl_with(nls & s,const vecteur & E,int skip,const gen & a,const gen & b,const vecteur & P,int lev){ // a=b put in, then on
  vecteur F,Q(P);
  if (!nl_put(E,skip,a,b,F)) return false;
  if (a.type==_IDNT) Q.push_back(makevecteur(a,b)); else F.push_back(nl_poly(a-b)); // (y^2=5-x^2: y stays to be found)
  if (a.type==_IDNT) nl_lines(R_NLPUT,F);
  return nl_run(s,F,Q,lev+1);
}
static NOINL bool nl_run(nls & s,const vecteur & E,const vecteur & P,int lev){
  if (lev>11 || ++s.calls>90 || out_->size()>250 || interrupted || ctrl_c) return false;
  int k=0;
  const int n=E.size(),nv=s.v.size();
  gen m,b;
  EACH(it,E) if (!nl_letters(*it,s.v,k)){ // a number that is not 0
    if (zn(*it)) continue;
    S(R_NLNO,SYM2(at_different,*it,zero));
    return true;
  }
  if (!n) return nl_point(s,P);
  // an equation in one letter: solved, each value a case
  for (int i=0;i<n;++i) if (nl_letters(E[i],s.v,k)==1){
    const gen x=s.v[k],r=solv(E[i],x);
    if (r.type!=_VECT) return false;
    vecteur w;
    EACH(it,*r._VECTptr){
      const gen u=is(*it,at_equal)?arg(*it,1):*it;
      if (evf(u).type!=_DOUBLE_ || dep(u,x)) return false;
      if (has_op(u,*at_rootof) || (u.type==_DOUBLE_ && !has_num_coeff(E[i]))) return false;
      w.push_back(u);
    }
    const gen q=nl_eq(E[i]);
    if (!nl_lin(E[i],x,m,b)){ S(R_NLONE,q); nest_eq(q,x); } // (its own steps)
    if (w.empty()){ S(R_NLNONE,q); return true; }
    const bool more=w.size()>1;
    EACH(it,w){
      S(more?R_NLFOR:R_NLVAL,symb_equal(x,*it));
      depth_+=more;
      const bool ok=nl_with(s,E,i,x,*it,P,lev);
      depth_-=more;
      if (!ok) return false;
    }
    return true;
  }
  // a product that is 0: a case for each factor
  for (int i=0;i<n;++i){
    vecteur f,w;
    flat(at_prod,fac(E[i]),f);
    EACH(it,f){
      gen g=*it;
      if (is(g,at_neg)) g=arg(g);
      if (is(g,at_pow) && arg(g,1).type==_INT_) g=arg(g,0);
      if (nl_letters(g,s.v,k) && !equalposcomp(w,g)) w.push_back(g);
    }
    if (w.size()<2 || w.size()>4) continue;
    gen q=1;
    EACH(it,w) q=is_one(q)?*it:symb_prod(q,*it);
    S(R_NLPROD,q);
    EACH(it,w){
      S(R_NLFOR,nl_eq(*it));
      vecteur F(E); F[i]=nl_poly(*it);
      ++depth_;
      const bool ok=nl_run(s,F,P,lev+1);
      --depth_;
      if (!ok) return false;
    }
    return true;
  }
  // a letter alone: its coefficient a number, or one that is not 0 (2kx=1)
  int bi=-1,bk=0; gen bx; int best=1000;
  for (int i=0;i<n;++i) for (int j=0;j<nv;++j){
    if (!nl_lin(E[i],s.v[j],m,b)) continue;
    int c=0;
    const bool cst=!nl_letters(m,s.v,c);
    if (!cst && (nl_letters(b,s.v,c) || is_zero(b))) continue;
    const gen x=fac(-b/m);
    const int t=2*taille(x,100)+(cst?0:20)-j%2; // (y before x)
    if (t<best){ best=t; bi=i; bk=j; bx=x; }
  }
  if (bi>=0){
    const gen x=norm(bx);
    S(R_NLALONE,symb_equal(s.v[bk],x));
    return nl_with(s,E,bi,s.v[bk],x,P,lev);
  }
  // a square alone: x^2+y^2=5 and x^2-y^2=3
  const gen t(idn("t__"));
  for (int i=0;i<n;++i) for (int j=nv;--j>=0;){
    const gen & y=s.v[j];
    if (!dep(E[i],y)) continue;
    bool ok=true,used=false;
    vecteur F; // y^2 as t in each
    for (int l=0;l<n && ok;++l){ // y in squares only
      const gen e=evx(E[l]);
      ok=zn(e-evx(sub(e,y,-y)));
      F.push_back(evx(sub(e,y,SYM(at_sqrt,t))));
      used=used || (l!=i && dep(e,y));
    }
    if (!ok || !used || dep(F[i],y) || !nl_lin(F[i],t,m,b) || nl_letters(m,s.v,k)) continue;
    const gen r=rn(-b/m);
    vecteur G;
    for (int l=0;l<n;++l) if (l!=i){
      const gen w=nl_poly(sub(F[l],t,r));
      if (dep(w,y)){ ok=false; break; }
      if (!is_zero(w)) G.push_back(w);
    }
    if (!ok) continue;
    const gen y2=symb_pow(y,2);
    S(R_NLSQ,symb_equal(y2,r));
    nl_lines(R_NLPUT,G);
    G.push_back(nl_poly(y2-r));
    return nl_run(s,G,P,lev+1);
  }
  // the last way: a letter alone after dividing by another one, which is 0 in a case of its own (yz=2kx: k)
  best=1000; gen bm,bb;
  for (int i=0;i<n;++i) for (int j=0;j<nv;++j){
    gen c,d;
    if (!nl_lin(E[i],s.v[j],m,b) || nl_letters(m,s.v,k)!=1 || !nl_lin(m,s.v[k],c,d)) continue;
    const int t=taille(b,100)-j; // (the last letter: the multiplier)
    if (t<best){ best=t; bi=i; bk=j; bm=m; bb=b; }
  }
  if (bi<0) return false;
  for (int c=0;c<2;++c){
    S(R_NLFOR,c?SYM2(at_different,bm,zero):nl_eq(bm));
    ++depth_;
    bool ok;
    if (!c){ vecteur F(E); F[bi]=nl_poly(bm); F.push_back(bb); ok=nl_run(s,F,P,lev+1); }
    else { const gen x=norm(rn(-bb/bm)); S(R_NLALONE,symb_equal(s.v[bk],x)); ok=nl_with(s,E,bi,s.v[bk],x,P,lev); }
    --depth_;
    if (!ok) return false;
  }
  return true;
}
static NOINL bool nl_solve(nls & s,const vecteur & eqs,const vecteur & vars){
  s.v=vars; s.calls=0;
  if (vars.size()<2 || vars.size()>5 || eqs.size()<2 || eqs.size()>5) return false;
  vecteur E,O;
  EACH(it,vars) if (it->type!=_IDNT) return false;
  EACH(it,eqs){
    const gen e=is(*it,at_equal)?evs(arg(*it,0),arg(*it,1)):ev(*it),p=nl_poly(exact(e,CTX));
    if (taille(p,200)>100) return false;
    const vecteur ids=lidnt(p);
    EACH(jt,ids) if (!equalposcomp(vars,*jt)) return false;
    EACH(jt,vars){ const gen g=_degree(makesequence(p,*jt),CTX); if (g.type!=_INT_ || g.val<0 || g.val>4) return false; }
    const unary_function_ptr * const f[]={at_exp,at_ln,at_sin,at_cos,at_tan,at_abs};
    for (int i=0;i<6;++i) if (has_op(p,*f[i])) return false;
    E.push_back(p); O.push_back(e);
  }
  if (!nl_run(s,E,vecteur(0),0)) return false;
  for (unsigned j=0;j<s.sol.size();++j) EACH(it,O){ // (each point in each equation as typed: a denominator 0 there, none of this)
    const gen d=evd(ev(subst(*it,vars,s.sol[j],false,CTX)));
    if (d.type!=_DOUBLE_ || !(std::fabs(d._DOUBLE_val)<1e-3)) return false;
  }
  return true;
}
static NOINL bool nl_steps(const vecteur & eqs,const vecteur & vars){
  nls s;
  const size_t m=mark();
  const int d=depth_;
  if (!nl_solve(s,eqs,vars) || out_->size()-m>120){ // (too long to read)
    cut(m); depth_=d; return false; }
  if (s.sol.empty()){ S(R_NLNONE2,txt("no solution")); return true; }
  int r=s.sol.size()>1?R_NLSOLS:R_YSOL;
  for (unsigned j=0;j<s.sol.size();++j){
    S(r,gen(nl_eqs(vars,s.sol[j]),_SEQ__VECT)); r=R_ALINE;
  }
  return true;
}
// answer.cc: the solutions of a system giac leaves, a list of points; 0: not worked out here
gen steps_nl_value(const gen & g,GIAC_CONTEXT){
  if (!is(g,at_solve) || arg(g).type!=_VECT || arg(g)._VECTptr->size()!=2 || arg(g,0).type!=_VECT || arg(g,1).type!=_VECT) return 0;
  std::vector<step_t> t; gen x(idn("x"));
  ctx_=contextptr; out_=&t; depth_=0; var_=&x;
  nls s;
  if (!nl_solve(s,*arg(g,0)._VECTptr,*arg(g,1)._VECTptr)) return 0;
  vecteur r;
  for (unsigned j=0;j<s.sol.size();++j) r.push_back(gen(s.sol[j]));
  return r;
}
