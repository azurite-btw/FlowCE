// steps_nl.inc - included by steps.cc: systems of equations that are not all linear, 2 to 5 letters, by substitution (xy=6 and
// x+y=5; Lagrange's y=2kx, x=2ky, x^2+y^2=8, which giac does not solve): a letter alone is put into the others, a product
// that is 0 makes cases, an equation in one letter is solved.
static NOINL void nest_eq(const gen & q,const gen & x){ // the steps of q solved for x, inside this one; none: left out
  gen * const old=var_; gen v=x;
  const size_t m=mark();
  const int h=steps_method;
  var_=&v; ++depth_; steps_method=0;
  if (!eq_steps(symbolic(at_solve,makesequence(q,x)))) cut(m);
  --depth_; var_=old; steps_method=h; steps_methods=0; steps_method_name="";
}
struct nls { vecteur v; std::vector<vecteur> sol; int calls; bool bad; }; // the letters; the points; work done (bounded)
static NOINL gen nl_poly(const gen & e){ // e=0 without its denominator, unless a letter is in it
  const gen r=rn(e);
  return _numer(r,CTX);
}
static NOINL int nl_letters(const gen & e,const vecteur & v,int & k){ // how many of v are in e; the last one: k
  int n=0;
  for (unsigned i=0;i<v.size();++i) if (dep(e,v[i])){ ++n; k=i; }
  return n;
}
static NOINL gen nl_eq(const gen & e){ // e=0 as it reads best: x^2+y^2-5 = 0 as x^2+y^2=5
  vecteur t;
  gen f=ev(expand(e,CTX)),c=0;
  flat(at_plus,f,t);
  EACH(it,t) if (evf(*it).type==_DOUBLE_) c=c+*it;
  c=ev(-c); f=ev(f+c);
  if (pr(f)[0]=='-' && !is_zero(f)){ f=ev(-f); c=ev(-c); }
  return SYM2(at_equal,norm(f),c);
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
// the points from the letters' values so far (P: pairs letter, value) once no equation is left
static NOINL bool nl_point(nls & s,const vecteur & P){
  vecteur p(s.v);
  for (unsigned k=0;k<P.size();++k) // (each value holds letters found later only)
    for (unsigned i=0;i<p.size();++i) if (dep(p[i],P[k][0])) p[i]=ev(sub(p[i],P[k][0],P[k][1]));
  vecteur l;
  for (unsigned i=0;i<p.size();++i){
    if (is_undef(p[i]) || is_inf(p[i])){ S(R_NLNO,txt("0!=0")); return true; } // (a letter divided by is 0 there: its own case)
    p[i]=nrm(p[i]);
    if (evf(p[i]).type!=_DOUBLE_) return false; // (a letter is free: endless many)
    if (pr(p[i]).find("rootof")!=std::string::npos) return false;
    l.push_back(symb_equal(s.v[i],p[i]));
  }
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
  if (F.size() && a.type==_IDNT) nl_lines(R_NLPUT,F);
  return nl_run(s,F,Q,lev+1);
}
static NOINL bool nl_run(nls & s,const vecteur & E,const vecteur & P,int lev){
  if (lev>11 || ++s.calls>90 || out_->size()>250 || interrupted || ctrl_c) return false;
  int k=0;
  EACH(it,E) if (!nl_letters(*it,s.v,k)){ // a number that is not 0
    if (zn(*it)) continue;
    S(R_NLNO,SYM2(at_different,*it,zero));
    return true;
  }
  if (E.empty()) return nl_point(s,P);
  // an equation in one letter: solved, each value a case
  for (int i=0;i<(int)E.size();++i) if (nl_letters(E[i],s.v,k)==1){
    const gen x=s.v[k];
    gen r=_solve(makesequence(E[i],x),CTX);
    if (r.type!=_VECT) return false;
    vecteur w;
    EACH(it,*r._VECTptr){
      const gen u=is(*it,at_equal)?arg(*it,1):*it;
      if (evf(u).type!=_DOUBLE_ || dep(u,x)) return false;
      if (has_op(u,*at_rootof) || (u.type==_DOUBLE_ && !has_num_coeff(E[i]))) return false;
      w.push_back(u);
    }
    gen m,b;
    if (!is_linear_wrt(E[i],x,m,b,CTX)){ // (its own steps)
      const gen q=nl_eq(E[i]);
      S(R_NLONE,q);
      nest_eq(q,x);
    }
    if (w.empty()){ S(R_NLNONE,nl_eq(E[i])); return true; }
    const bool more=w.size()>1;
    EACH(it,w){
      S(more?R_NLFOR:R_NLVAL,symb_equal(x,*it));
      if (more) ++depth_;
      const bool ok=nl_with(s,E,i,x,*it,P,lev);
      if (more) --depth_;
      if (!ok) return false;
    }
    return true;
  }
  // a product that is 0: a case for each factor
  for (int i=0;i<(int)E.size();++i){
    vecteur f,w;
    flat(at_prod,_factor(E[i],CTX),f);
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
      const gen e=nl_eq(*it);
      S(R_NLFOR,e);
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
  for (int i=0;i<(int)E.size();++i) for (unsigned j=0;j<s.v.size();++j){
    gen m,b;
    if (!dep(E[i],s.v[j]) || !is_linear_wrt(E[i],s.v[j],m,b,CTX)) continue;
    int c=0;
    const bool cst=!nl_letters(m,s.v,c);
    if (!cst && (nl_letters(b,s.v,c) || is_zero(b))) continue;
    const gen x=_factor(-b/m,CTX);
    const int t=2*taille(x,100)+(cst?0:20)-(int)j%2; // (y before x)
    if (t<best){ best=t; bi=i; bk=j; bx=x; }
  }
  if (bi>=0){
    const gen x=norm(bx);
    S(R_NLALONE,symb_equal(s.v[bk],x));
    return nl_with(s,E,bi,s.v[bk],x,P,lev);
  }
  // a square alone: x^2+y^2=5 and x^2-y^2=3
  for (int i=0;i<(int)E.size();++i) for (int j=s.v.size()-1;j>=0;--j){
    const gen & y=s.v[j];
    if (!dep(E[i],y)) continue;
    const gen t(identificateur("t__"));
    bool ok=E.size()>1,used=false;
    vecteur F; gen m,b;
    for (int l=0;l<(int)E.size() && ok;++l){ // y in squares only
      const gen e=ev(expand(E[l],CTX)),o=ev(expand(sub(e,y,-y),CTX));
      if (!zn(e-o)) ok=false;
      F.push_back(e);
      if (l!=i && dep(e,y)) used=true;
    }
    if (!ok || !used) continue;
    const gen u=ev(expand(sub(F[i],y,SYM(at_sqrt,t)),CTX));
    int c=0;
    if (dep(u,y) || !is_linear_wrt(u,t,m,b,CTX) || nl_letters(m,s.v,c)) continue;
    const gen r=rn(-b/m);
    vecteur G;
    for (int l=0;l<(int)F.size();++l) if (l!=i){
      const gen w=nl_poly(sub(ev(expand(sub(F[l],y,SYM(at_sqrt,t)),CTX)),t,r));
      if (dep(w,y)){ ok=false; break; }
      if (!is_zero(w)) G.push_back(w);
    }
    if (!ok) continue;
    S(R_NLSQ,symb_equal(symb_pow(y,2),r));
    if (!G.empty()) nl_lines(R_NLPUT,G);
    G.push_back(nl_poly(symb_pow(y,2)-r));
    return nl_run(s,G,P,lev+1);
  }
  // the last way: a letter alone after dividing by another one, which is 0 in a case of its own (yz=2kx: k)
  best=1000; gen bm,bb;
  for (int i=0;i<(int)E.size();++i) for (unsigned j=0;j<s.v.size();++j){
    gen m,b;
    if (!dep(E[i],s.v[j]) || !is_linear_wrt(E[i],s.v[j],m,b,CTX) || nl_letters(m,s.v,k)!=1) continue;
    gen c,d;
    if (!is_linear_wrt(m,s.v[k],c,d,CTX)) continue;
    const int t=taille(b,100)-(int)j; // (the last letter: the multiplier)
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
    const gen e=ev(is(*it,at_equal)?arg(*it,0)-arg(*it,1):*it);
    const gen p=nl_poly(exact(e,CTX));
    if (taille(p,200)>100) return false;
    const vecteur ids=lidnt(p);
    EACH(jt,ids) if (!equalposcomp(vars,*jt)) return false;
    EACH(jt,vars){ const gen g=_degree(makesequence(p,*jt),CTX); if (g.type!=_INT_ || g.val<0 || g.val>4) return false; }
    if (!lop(p,at_exp).empty() || !lop(p,at_ln).empty() || !lop(p,at_sin).empty() || !lop(p,at_cos).empty() || !lop(p,at_tan).empty() || !lop(p,at_abs).empty()) return false;
    E.push_back(p); O.push_back(e);
  }
  if (!nl_run(s,E,vecteur(0),0)) return false;
  for (unsigned j=0;j<s.sol.size();++j) EACH(it,O){ // (each point in each equation as typed: a denominator 0 there, none of this)
    const gen d=evalf_double(ev(subst(*it,vars,s.sol[j],false,CTX)),1,CTX);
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
    vecteur l;
    for (unsigned i=0;i<vars.size();++i) l.push_back(symb_equal(vars[i],s.sol[j][i]));
    S(r,gen(l,_SEQ__VECT)); r=R_ALINE;
  }
  return true;
}
// answer.cc: the solutions of a system giac leaves, a list of points; 0: not worked out here
gen steps_nl_value(const gen & g,GIAC_CONTEXT){
  if (!is(g,at_solve) || arg(g).type!=_VECT || arg(g)._VECTptr->size()!=2 || arg(g,0).type!=_VECT || arg(g,1).type!=_VECT) return 0;
  std::vector<step_t> t; gen x(identificateur("x"));
  ctx_=contextptr; out_=&t; depth_=0; var_=&x;
  nls s;
  if (!nl_solve(s,*arg(g,0)._VECTptr,*arg(g,1)._VECTptr)) return 0;
  vecteur r;
  for (unsigned j=0;j<s.sol.size();++j) r.push_back(gen(s.sol[j]));
  return r;
}
