// steps_la.inc - included by steps.cc after steps_m3c.inc (FLOWCE_VECTORS, HOSTGIAC): matrices worked out by rows (rref, inv, det,
// eigenvalues and eigenvectors) and functions of several letters (curl, div, crit, a limit at a point of the plane).
static NOINL void LA(int r,const gen & g){ VL(r,vprint(g)); }
static NOINL gen la_num(const gen & g){ return vsimp(rn(g)); }
static NOINL bool la_zero(const gen & g){ return is_zero(rn(g)); }
static NOINL bool la_neg(const gen & g){ return is_strictly_positive(-g,CTX); }
static NOINL gen & la_at(vecteur & M,unsigned i,unsigned j){ return (*M[i]._VECTptr)[j]; }
// a typed matrix, its rows copied; letters: they may be in it. Decimals: none (giac's own rounding)
static NOINL bool la_mat(const gen & g,vecteur & M,bool letters){
  const gen a=ev(g);
  if (!ckmatrix(a) || a._VECTptr->size()>5 || a._VECTptr->size()<2 || a._VECTptr->front()._VECTptr->size()>6) return false;
  M.clear();
  EACH(it,*a._VECTptr){
    vecteur r;
    EACH(jt,*it->_VECTptr){
      if (has_num_coeff(*jt) || has_i(*jt) || (!letters && evf(*jt).type!=_DOUBLE_)) return false;
      r.push_back(*jt);
    }
    M.push_back(gen(r));
  }
  return true;
}
static NOINL std::string la_row(int i){ char b[8]; sprintf(b,"R_%d",i+1); return b; }
static NOINL void la_swap(vecteur & M,int i,int j,int r){
  swapgen(M[i],M[j]);
  VL(r,SF("%0->%1,%1->%0",la_row(i).c_str(),la_row(j).c_str()));
}
// row i minus k times row j
static NOINL void la_sub(vecteur & M,int i,const gen & k,int j,int r){
  const bool n=la_neg(k);
  const gen a=n?rn(-k):k;
  const std::string s=is_one(a)?std::string():vatom(a,1);
  VL(r,SF(n?"%0+%1%2->%0":"%0-%1%2->%0",la_row(i).c_str(),s.c_str(),la_row(j).c_str()));
  for (unsigned c=0;c<M[i]._VECTptr->size();++c) la_at(M,i,c)=rn(la_at(M,i,c)-k*la_at(M,j,c));
}
// the row at or below r to use for column c: r itself with 1, else one with 1, else -1, else any but 0 (of these the one with the most zeros); -1: none
static NOINL int la_pick(vecteur & M,int r,int c){
  int best=-1,q=0;
  for (unsigned i=r;i<M.size();++i){
    const gen & a=la_at(M,i,c);
    if (la_zero(a)) continue;
    int w=is_one(a)?300:is_minus_one(a)?200:100;
    if (w==300 && int(i)==r) return r;
    if (int(i)==r) w+=50; // (no swap without a reason)
    EACH(it,*M[i]._VECTptr) w+=is_zero(*it);
    if (w>q){ q=w; best=i; }
  }
  return best;
}
// M reduced in its first n columns; its rank. piv: the columns that got a leading 1
static NOINL int la_reduce(vecteur & M,int n,vecteur & piv){
  int r=0;
  for (int c=0;c<n && r<int(M.size());++c){
    const int p=la_pick(M,r,c);
    if (p<0) continue;
    if (p!=r){ la_swap(M,r,p,R_LASWAP); LA(R_ALINE,gen(M)); }
    const gen a=la_at(M,r,c);
    if (!is_one(a)){
      const gen k=rn(gen(1)/a);
      VL(R_LASCALE,SF("%0%1->%1",is_minus_one(k)?"-":vatom(k,1).c_str(),la_row(r).c_str()));
      for (unsigned j=0;j<M[r]._VECTptr->size();++j) la_at(M,r,j)=rn(k*la_at(M,r,j));
      LA(R_ALINE,gen(M));
    }
    bool any=false;
    for (unsigned i=0;i<M.size();++i) if (int(i)!=r && !la_zero(la_at(M,i,c))){ const gen k=la_at(M,i,c); la_sub(M,i,k,r,any?R_ALINE:R_LACLEAR); any=true; }
    if (any) LA(R_ALINE,gen(M));
    piv.push_back(c);
    ++r;
  }
  return r;
}
static NOINL bool la_rref(const gen & g){
  vecteur M,piv;
  if (!la_mat(g,M,false)) return false;
  const size_t m=mark();
  la_reduce(M,M[0]._VECTptr->size(),piv);
  LA(m==mark()?R_LAIS:R_LARREF,gen(M));
  return true;
}
// a determinant's value, its steps shown: 2x2 by ad-bc, 3x3 along the row or column with the most zeros, larger as a triangle
static NOINL gen la_minor(vecteur & M,int i,int j){
  vecteur w;
  for (int a=0;a<int(M.size());++a){
    if (a==i) continue;
    vecteur r;
    for (int b=0;b<int(M.size());++b) if (b!=j) r.push_back(la_at(M,a,b));
    w.push_back(gen(r));
  }
  return gen(w);
}
static NOINL std::string la_two(vecteur & M){ return SF("%0%1-%2%3",vpp(la_at(M,0,0)).c_str(),vpp(la_at(M,1,1)).c_str(),vpp(la_at(M,0,1)).c_str(),vpp(la_at(M,1,0)).c_str()); }
static NOINL gen la_two_of(vecteur & M){ return ev(la_at(M,0,0)*la_at(M,1,1)-la_at(M,0,1)*la_at(M,1,0)); }
static NOINL gen la_det(vecteur M,const std::string & A="det(A)="){ // A: what it is called
  const int n=M.size();
  const std::string D="det("+vprint(gen(M))+")";
  if (n==2){
    const gen v=ev(expand(la_two_of(M),CTX));
    VL(R_LADET2,D+"="+la_two(M));
    VL(R_ALINE,A+vprint(v));
    return v;
  }
  if (n==3){
    int best=0,z=-1;
    for (int k=0;k<6;++k){ // (rows 0 to 2, columns 3 to 5)
      int q=0;
      for (int j=0;j<3;++j) q+=la_zero(k<3?la_at(M,k,j):la_at(M,j,k-3));
      if (q>z){ z=q; best=k; }
    }
    std::string s,t;
    vecteur parts;
    for (int j=0;j<3;++j){
      const int a=best<3?best:j,b=best<3?j:best-3;
      const gen e=la_at(M,a,b);
      if (la_zero(e)) continue;
      const bool odd=(a+b)&1;
      vecteur w=*la_minor(M,a,b)._VECTptr;
      const char * const sg=odd?"-":s.empty()?"":"+";
      const std::string f=vpp(e);
      s+=sg; s+=f; s+="det("; s+=vprint(gen(w)); s+=")";
      t+=sg; t+=f; t+="("; t+=la_two(w); t+=")";
      parts.push_back(ev(expand((odd?-e:e)*la_two_of(w),CTX)));
    }
    if (parts.empty()){ VL(R_LAZERO,D+"=0"); return 0; }
    VL(R_LACOF,D);
    VL(R_ALINE,A+s);
    VL(R_ALINE,A+t);
    gen v=0;
    EACH(it,parts) v=v+*it;
    v=ev(expand(v,CTX));
    if (parts.size()>1) VL(R_ALINE,A+vssum(parts));
    VL(R_ALINE,A+vprint(v));
    return v;
  }
  int sw=0;
  for (int c=0;c<n;++c){
    const int p=la_pick(M,c,c);
    if (p<0){ LA(R_LAZERO,gen(M)); VL(R_ALINE,A+"0"); return 0; }
    if (p!=c){ la_swap(M,c,p,R_LADSW); ++sw; LA(R_ALINE,gen(M)); }
    bool any=false;
    for (int i=c+1;i<n;++i) if (!la_zero(la_at(M,i,c))){ const gen k=rn(la_at(M,i,c)/la_at(M,c,c)); la_sub(M,i,k,c,any?R_ALINE:R_LADCLR); any=true; }
    if (any) LA(R_ALINE,gen(M));
  }
  std::string s=sw&1?"-":"";
  gen v=sw&1?-1:1;
  for (int c=0;c<n;++c){ s+=vpp(la_at(M,c,c)); v=rn(v*la_at(M,c,c)); }
  VL(R_LADIAG,A+s+"="+vprint(v));
  return v;
}
static NOINL bool la_inv(const gen & g){
  vecteur M,piv;
  if (!la_mat(g,M,true)) return false;
  const int n=M.size();
  if (int(M[0]._VECTptr->size())!=n) return false;
  if (n==2){
    const gen d=la_det(M);
    if (la_zero(d)){ VL(R_LANOINV,"det(A)=0"); return true; }
    const gen a=makevecteur(makevecteur(la_at(M,1,1),rn(-la_at(M,0,1))),makevecteur(rn(-la_at(M,1,0)),la_at(M,0,0)));
    VL(R_LAINV2,SF("A^(-1)=1/%0*%1",vatom(d,1).c_str(),vprint(a).c_str()));
    vecteur w;
    EACH(it,*a._VECTptr) w.push_back(makevecteur(rn((*it)[0]/d),rn((*it)[1]/d)));
    LA(R_LAINV,gen(w));
    return true;
  }
  if (n>4 || !la_mat(g,M,false)) return false;
  for (int i=0;i<n;++i) for (int j=0;j<n;++j) M[i]._VECTptr->push_back(i==j?1:0);
  LA(R_LAAUG,gen(M));
  if (la_reduce(M,n,piv)<n){ LA(R_LANOINV,gen(M)); return true; }
  for (int i=0;i<n;++i) M[i]=gen(vecteur(M[i]._VECTptr->begin()+n,M[i]._VECTptr->end()));
  LA(R_LAINV,gen(M));
  return true;
}
// giac's eigenvectors, the columns of P (its order changes from one time to the next): by their eigenvalues, the smallest first; l: these
static NOINL gen la_order(const gen & A,const gen & P,vecteur & l){
  const unsigned n=P._VECTptr->size(),m=P._VECTptr->front()._VECTptr->size();
  vecteur C;
  l.clear();
  for (unsigned c=0;c<m;++c){
    vecteur v;
    for (unsigned i=0;i<n;++i) v.push_back(P[i][c]);
    unsigned i=0;
    while (i<n && la_zero(v[i])) ++i;
    if (i==n) return P;
    gen s=0;
    for (unsigned j=0;j<n;++j) s=s+A[i][j]*v[j];
    s=rn(s/v[i]);
    if (evf(s).type!=_DOUBLE_) return P;
    unsigned k=l.size();
    while (k && is_strictly_greater(l[k-1],s,CTX)) --k;
    l.insert(l.begin()+k,s); C.insert(C.begin()+k,gen(v));
  }
  return _tran(gen(C),CTX);
}
gen steps_la_order(const gen & A,const gen & P,GIAC_CONTEXT){ ctx_=contextptr; vecteur l; return ckmatrix(A) && ckmatrix(P) && A._VECTptr->size()==P._VECTptr->size()?la_order(A,P,l):P; }
// the real eigenvalues of M, 2x2 or 3x3, in order; B: M-lambda I
static NOINL bool la_values(vecteur & M,const gen & l,vecteur & B,vecteur & L){
  const unsigned n=M.size();
  B.clear(); L.clear();
  for (unsigned i=0;i<n;++i){ vecteur r=*M[i]._VECTptr; r[i]=rn(r[i])-l; B.push_back(gen(r)); }
  vecteur c;
  if (n==2){
    const gen t=rn(la_at(M,0,0)+la_at(M,1,1)),h=rn(t*t-4*la_two_of(M));
    if (la_neg(h)) return false;
    const gen q=ev(SYM(at_sqrt,h));
    c=makevecteur(rn((t-q)/2),rn((t+q)/2));
  }
  else {
    gen p=0;
    for (int j=0;j<3;++j){ vecteur w=*la_minor(B,0,j)._VECTptr; p=p+(j&1?-1:1)*la_at(B,0,j)*la_two_of(w); }
    const gen s=solv(ev(expand(p,CTX)),l);
    if (s.type!=_VECT) return false;
    c=*s._VECTptr;
  }
  EACH(it,c){
    const gen v=rn(is(*it,at_equal)?arg(*it,1):*it);
    if (evf(v).type!=_DOUBLE_ || has_num_coeff(v) || pr(v).find("rootof")!=std::string::npos) return false; // (no formula: decimals)
    if (equalposcomp(L,v)) continue;
    unsigned k=L.size();
    while (k && is_strictly_greater(L[k-1],v,CTX)) --k;
    L.insert(L.begin()+k,v);
  }
  return !L.empty();
}
// the vectors K sends to 0, K reduced with its leading 1s in the columns piv: one for each other column, without fractions
static NOINL void la_kernel(vecteur & K,const vecteur & piv,vecteur & out){
  const unsigned n=K.size();
  for (unsigned f=0;f<n;++f){
    if (equalposcomp(piv,gen(int(f)))) continue;
    vecteur v(n,0);
    v[f]=1;
    gen d=1;
    for (unsigned r=0;r<piv.size();++r){ const gen e=rn(-la_at(K,r,f)); v[piv[r].val]=e; d=lcm(d,_denom(e,CTX)); }
    EACHW(it,v) *it=rn(d*(*it));
    out.push_back(gen(v));
  }
}
// eigenvectors as the columns of a matrix, by their eigenvalues; undef: not n of them, or not worked out here
static NOINL gen la_vectors(vecteur & M,const vecteur & L,bool show){
  const unsigned n=M.size();
  vecteur C;
  const size_t m=mark();
  EACH(it,L){
    vecteur K,piv,v;
    for (unsigned i=0;i<n;++i){ vecteur r=*M[i]._VECTptr; r[i]=rn(r[i]-*it); K.push_back(gen(r)); }
    VL(R_LAEVEC,SF("\xce\xbb=%0",vprint(*it).c_str()));
    VL(R_ALINE,SF("A-\xce\xbbI=%0",vprint(gen(K)).c_str()));
    ++depth_;
    la_reduce(K,n,piv);
    --depth_;
    la_kernel(K,piv,v);
    for (unsigned i=0;i<v.size();++i){ LA(i?R_ALINE:R_LAFREE,v[i]); C.push_back(v[i]); }
  }
  if (!show) cut(m);
  return C.size()==n?_tran(gen(C),CTX):gen(undef);
}
static NOINL bool la_small(const gen & g,vecteur & M){ return la_mat(g,M,false) && M.size()<4 && M[0]._VECTptr->size()==M.size(); }
// det(A-lambda I)=0 and its solutions; vec: then each one's vectors, as the answer has them
static NOINL bool la_eigen(const gen & g,bool vec){
  vecteur M,B,L;
  if (!la_small(g,M)) return false;
  gen l(idn("lambda"));
  gen * const old=var_;
  const bool real=la_values(M,l,B,L);
  if (!real && vec) return false;
  if (!vec && (!real || (M.size()==3 && L.size()<3))){ // (one twice, or two that are not real: giac's)
    const gen e=ev(SYM(at_egvl,gen(M)));
    if (e.type!=_VECT) return false;
    L.clear();
    for (unsigned i=0;i<e._VECTptr->size();++i){
      const gen v=e[i].type==_VECT?rn(e[i][i]):rn(e[i]);
      if (has_num_coeff(v) || pr(v).find("rootof")!=std::string::npos) return false;
      if (equalposcomp(L,v)) continue;
      unsigned k=L.size();
      while (k && evf(v).type==_DOUBLE_ && is_strictly_greater(L[k-1],v,CTX)) --k;
      L.insert(L.begin()+k,v);
    }
  }
  const size_t m=mark();
  VL(R_LACHAR,"det(A-\xce\xbb" "I)=0");
  const gen q=symb_equal(la_det(B,"det(A-\xce\xbb" "I)="),0);
  var_=&l;
  S(R_LAEQ,q,0);
  { const size_t m1=mark(); ++depth_; allz_=true; const bool ok=eq_steps(SYM2(at_solve,q,l)); allz_=false; --depth_; if (!ok) cut(m1); }
  { std::string s; EACH(it,L){ if (!s.empty()) s+=","; s+="\xce\xbb="; s+=vprint(*it); } VL(R_LAEIG,s); }
  var_=old;
  if (!vec) return true;
  const gen P=la_vectors(M,L,true);
  if (is_undef(P)){ cut(m); return false; }
  LA(R_LACOLS,P);
  return true;
}
static NOINL bool la_isegv(const gen & g){ return g.type==_SYMB && (!strcmp(g._SYMBptr->sommet.ptr()->s,"egv") || !strcmp(g._SYMBptr->sommet.ptr()->s,"eigenvects")); }
// egv(A): its answer, the steps' own (giac's took three seconds, in another order each time); undef: giac's
static NOINL gen la_egv(const gen & g){
  vecteur M,B,L;
  return la_isegv(g) && la_small(arg(g),M) && la_values(M,idn("lambda"),B,L)?la_vectors(M,L,false):gen(undef);
}
static NOINL gen la_problem(const gen & g){ // the header: A^(-1), not 1/A; 0: not a matrix's
  if (g.type!=_SYMB) return 0;
  if (is(g,at_inv) && ckmatrix(arg(g))) return txt(vprint(arg(g))+"^(-1)");
  const char * const n=g._SYMBptr->sommet.ptr()->s;
  return la_isegv(g) || !strcmp(n,"egvl") || !strcmp(n,"eigenvals") || !strcmp(n,"rref") || !strcmp(n,"det")?txt(vprint(g)):gen(0);
}
static NOINL bool la_steps(const gen & input){
  if (input.type!=_SYMB) return false;
  const char * const n=input._SYMBptr->sommet.ptr()->s;
  const gen & a=arg(input);
  const bool pw=is(input,at_pow) && a.type==_VECT && a._VECTptr->size()==2 && is_minus_one(ev(a[1]));
  if (!pw && strcmp(n,"rref") && strcmp(n,"det") && strcmp(n,"inv") && strcmp(n,"egvl") && strcmp(n,"eigenvals") && strcmp(n,"egv") && strcmp(n,"eigenvects")) return false;
  const gen g=pw?a[0]:a;
  const size_t m=mark();
  bool ok=false;
  if (pw || !strcmp(n,"inv")) ok=la_inv(g);
  else if (*n=='r') ok=la_rref(g);
  else if (*n=='d'){ vecteur M; ok=la_mat(g,M,true) && M[0]._VECTptr->size()==M.size() && (M.size()<4 || la_mat(g,M,false)); if (ok) la_det(M); }
  else ok=la_eigen(g,!strcmp(n,"egv") || !strcmp(n,"eigenvects"));
  if (!ok) cut(m);
  return ok;
}

// ---- functions of several letters
static NOINL gen la_d(const gen & f,const gen & x){ return rn(ev(SYM2(at_derive,f,x))); }
static NOINL std::string la_ds(const gen & f,const gen & x){ return SF("diff(%0,%1)",vprint(f).c_str(),vprint(x).c_str()); }
static NOINL bool la_vars(const vecteur & a,unsigned n,vecteur & v){ // curl(F,[x,y,z]) or x, y, z
  if (a.size()>1){
    if (a[1].type!=_VECT || a[1]._VECTptr->size()!=n) return false;
    v=*a[1]._VECTptr;
  }
  else v=n==2?makevecteur(idn("x"),idn("y")):makevecteur(idn("x"),idn("y"),idn("z"));
  EACH(it,v) if (it->type!=_IDNT) return false;
  return true;
}
static NOINL gen la_curl(const gen & F,const vecteur & v,bool show){
  static const signed char A[3][4]={{2,1,1,2},{0,2,2,0},{1,0,0,1}}; // d F_a/d v_b - d F_c/d v_d
  const bool two=v.size()==2;
  vecteur r;
  for (int k=two?2:0;k<3;++k){
    const gen p=F[A[k][0]],q=F[A[k][2]];
    const gen & x=v[A[k][1]],& y=v[A[k][3]];
    const gen d=la_d(p,x),e=la_d(q,y),s=rn(d-e);
    if (show){
      VL(k==(two?2:0)?R_LACURL:R_ALINE,SF("%0-%1=%2-%3",la_ds(p,x).c_str(),la_ds(q,y).c_str(),vprint(d).c_str(),vsg(e).c_str())+"="+vprint(s));
    }
    r.push_back(s);
  }
  if (two) r=makevecteur(0,0,r[0]);
  bool z=true;
  EACH(it,r) if (!is_zero(*it)) z=false;
  if (show) DL(z?R_LACONS:R_LAVEC,"curl(F)","%0",vprint(gen(r)).c_str());
  return gen(r);
}
static NOINL gen la_div(const gen & F,const vecteur & v,bool show){
  vecteur t;
  gen s=0;
  for (unsigned i=0;i<v.size();++i){
    const gen d=la_d(F[i],v[i]);
    if (show) VL(i?R_ALINE:R_LADIV,la_ds(F[i],v[i])+"="+vprint(d));
    t.push_back(d); s=s+d;
  }
  s=rn(s);
  if (show){ VL(R_LAADD,"div(F)="+vssum(t)); if (vssum(t)!=vprint(s)) VL(R_ALINE,"div(F)="+vprint(s)); }
  return s;
}
static NOINL gen la_noexp(const gen & g){ // a factor e^u is never 0
  gen f=_factor(g,CTX);
  vecteur w,r;
  flat(at_prod,f,w);
  EACH(it,w) if (!is(*it,at_exp) && !(is(*it,at_inv) && !dep(arg(*it),idn("x")) && !dep(arg(*it),idn("y")))) r.push_back(*it);
  return r.empty()?gen(1):rn(ev(symb_prod(r)));
}
static NOINL gen la_at(const gen & g,const vecteur & v,const vecteur & p){ // g there, the powers of e worked out
  gen r=ev(subst(g,v,p,false,CTX));
  const vecteur w=lop(r,at_exp);
  EACH(it,w) r=sub(r,*it,ev(SYM(at_exp,rn(ev(expand(arg(*it),CTX))))));
  return vsimp(rn(r));
}
static NOINL std::string la_short(const gen & g){ // as it is or factored, the shorter
  const std::string a=vprint(g),b=has_op(g,*at_exp)?vprint(_factor(g,CTX)):a;
  return b.size()<a.size()?b:a;
}
// the critical points of f(x,y), each with the second derivatives' test: min=(1,1),saddle=(0,0)
static NOINL gen la_crit(const gen & f,const vecteur & v,bool show){
  const gen & x=v[0],& y=v[1],fx=la_d(f,x),fy=la_d(f,y);
  if (show){ VL(R_LAPART,la_ds(f,x)+"="+la_short(fx)); VL(R_ALINE,la_ds(f,y)+"="+la_short(fy)); }
  const gen px=la_noexp(rn(fx)),py=la_noexp(rn(fy)),one1(1);
  vecteur pts;
  if (is_zero(px) || is_zero(py)){ cm_="a whole line of critical points"; return undef; }
  if (dep(px,x) || dep(px,y) ? dep(py,x) || dep(py,y) : false){
    const gen q=SYM2(at_solve,gen(makevecteur(symb_equal(px,0),symb_equal(py,0))),gen(v));
    std::vector<step_t> * const o=out_; gen * const ov=var_; const int od=depth_;
    gen s=steps_nl_value(q,CTX);
    out_=o; var_=ov; depth_=od;
    if (s.type!=_VECT) s=ev(q);
    if (s.type!=_VECT){ cm_="could not be solved"; return undef; }
    vecteur l=*s._VECTptr;
    if (l.size()==2 && l[0].type!=_VECT) l=vecteur(1,gen(l));
    EACH(it,l){
      if (it->type!=_VECT || it->_VECTptr->size()!=2){ cm_="could not be solved"; return undef; }
      gen a=is((*it)[0],at_equal)?arg((*it)[0],1):(*it)[0],b=is((*it)[1],at_equal)?arg((*it)[1],1):(*it)[1];
      if (dep(a,x) || dep(a,y) || dep(b,x) || dep(b,y)){ cm_="a whole line of critical points"; return undef; }
      if (evf(a).type!=_DOUBLE_ || evf(b).type!=_DOUBLE_) continue; // (not real)
      const gen p=makevecteur(rn(a),rn(b)),t=evd(subst(gen(makevecteur(fx,fy)),v,*p._VECTptr,false,CTX));
      if (t.type!=_VECT || t[0].type!=_DOUBLE_ || t[1].type!=_DOUBLE_ || !(std::fabs(t[0]._DOUBLE_val)<1e-3) || !(std::fabs(t[1]._DOUBLE_val)<1e-3)) continue; // (f is not defined there)
      if (!equalposcomp(pts,p)) pts.push_back(p);
    }
    if (show){
      VL(R_LASET,vprint(px)+"=0,"+vprint(py)+"=0");
      const size_t m=mark();
      ++depth_;
      const bool ok=eq_steps(q);
      depth_=od; out_=o; var_=ov; rel_=0;
      if (!ok) cut(m);
    }
  }
  else if (show) VL(R_LASET,vprint(px)+"=0,"+vprint(py)+"=0");
  if (pts.empty()){ if (show) VL(R_LANOCRIT,"none"); else cm_="no critical point"; return show?txt("none"):gen(undef); }
  const gen a=la_d(fx,x),b=la_d(fy,y),c=la_d(fx,y),h=rn(a*b-c*c);
  if (show){
    VL(R_LASECOND,"f_(xx)="+la_short(a)); VL(R_ALINE,"f_(yy)="+la_short(b)); VL(R_ALINE,"f_(xy)="+la_short(c));
    VL(R_LAHESS,"D="+la_short(h));
  }
  std::string s;
  EACH(it,pts){
    const vecteur & p=*it->_VECTptr;
    const gen d=la_at(h,v,p),k=la_at(a,v,p),z=la_at(f,v,p);
    const std::string at=SF("(%0,%1)",vprint(p[0]).c_str(),vprint(p[1]).c_str());
    const bool none=la_zero(d),sad=!none && la_neg(d),mn=!none && !sad && !la_neg(k);
    if (show){
      VL(none?R_LATNO:sad?R_LASADDLE:mn?R_LAMIN:R_LAMAX,none || sad?SF("D%0=%1",at.c_str(),vprint(d).c_str()):SF("D%0=%1,f_(xx)%0=%2",at.c_str(),vprint(d).c_str(),vprint(k).c_str()));
      VL(R_ALINE,SF("f%0=%1",at.c_str(),vprint(z).c_str()));
    }
    if (!s.empty()) s+=",";
    s+=none?"unknown=":sad?"saddle=":mn?"min=":"max="; s+=at;
  }
  return txt(s);
}
// the calls' numbers in vcall: 15 curl, 16 div, 17 divergence, 18 crit, 19 extrema
static NOINL gen la_call(int k,const vecteur & a,bool show){
  vecteur v;
  if (k>17){
    if (a.empty() || a.size()>2 || a[0].type==_VECT){ cm_="Type a function of x and y"; return undef; }
    if (!la_vars(a,2,v)){ cm_="Two letters: crit(f,[x,y])"; return undef; }
    if (!dep(a[0],v[0]) || !dep(a[0],v[1])){ cm_="Not a function of two letters: use Analyze"; return undef; }
    return la_crit(a[0],v,show);
  }
  if (a.empty() || !isvec(a[0]) || !la_vars(a,a[0]._VECTptr->size(),v)){ cm_="Type a vector field: (P,Q) or (P,Q,R)"; return undef; }
  return k==15?la_curl(a[0],v,show):la_div(a[0],v,show);
}

// ---- lim (x,y)->(a,b)
static NOINL gen la_lim1(const gen & h,const gen & t){ // a path's: t to 0
  const gen r=rn(h);
  if (dep(r,t)){ const gen z=ev(sub(r,t,0)); if (finv(z) && !is_zero(rn(sub(_denom(r,CTX),t,0)))) return rn(z); }
  gen v=dep(r,t)?ev(SYM(at_limit,makesequence(r,t,0,1))):r;
  v=rn(v);
  return v;
}
static NOINL void la_low(const gen & P,const gen & x,const gen & y,int & d,gen & form,int p=1,int r=1){ // the terms of the lowest degree d (x counts p times, y r times)
  const gen t(idn("t__")),q=ev(expand(subst(P,makevecteur(x,y),makevecteur(pow(t,p,CTX)*x,pow(t,r,CTX)*y),false,CTX),CTX));
  for (d=0;d<40;++d){ form=_coeff(makesequence(q,t,d),CTX); if (!la_zero(form)) return; }
}
static NOINL bool la_poly(const gen & P,const gen & x,const gen & y){
  const vecteur l=lvar(P);
  EACH(it,l) if (!(*it==x) && !(*it==y)) return false;
  return true;
}
static NOINL bool la_path(const gen & f,const gen & x,const gen & y,const gen & X1,const gen & Y1,const gen & t,const std::string & name,int r,bool show,vecteur & val){
  const gen v=la_lim1(ev(subst(f,makevecteur(x,y),makevecteur(X1,Y1),false,CTX)),t);
  if (v.type==_STRNG || is_undef(v) || has_op(v,*at_limit) || has_op(v,*at_bounded_function)) return false;
  if (show){ VL(r,name); VL(R_ALINE,SF("limit(%0,%1,0)=%2",vprint(rn(ev(subst(f,makevecteur(x,y),makevecteur(X1,Y1),false,CTX)))).c_str(),vprint(t).c_str(),vprint(v).c_str())); }
  val.push_back(v);
  return true;
}
static NOINL bool la_real(const gen & p,const gen & k){ // p(k)=0 for some real k, or not known
  if (!dep(p,k)) return is_zero(p);
  const gen a=_coeff(makesequence(p,k,2),CTX),b=_coeff(makesequence(p,k,1),CTX),c=_coeff(makesequence(p,k,0),CTX);
  if (la_zero(p-a*k*k-b*k-c)) return !la_neg(rn(b*b-4*a*c));
  const gen s=solv(p,k);
  return s.type!=_VECT || !s._VECTptr->empty();
}
// f=N/D near the origin, x=r^p cos(t), y=r^q sin(t): f-v is a power of r times what stays bounded if D's lowest terms are 0 at the origin alone
static NOINL bool la_polar(const gen & q0,const gen & x,const gen & y,const gen & v,int p,int q,bool show){
  const gen F=rn(q0-v),k(idn("m")),xy=makevecteur(x,y);
  std::string t="0";
  if (!la_zero(F)){
    int a=0,b=0; gen A,B;
    la_low(_numer(F,CTX),x,y,a,A,p,q); la_low(_denom(F,CTX),x,y,b,B,p,q);
    if (a<=b) return false;
    for (int i=0;i<4;i+=p==q?2:1){ const gen e(i&1?-1:1); if (la_real(rn(subst(B,xy,i<2?makevecteur(e,k):makevecteur(0,e),false,CTX)),k)) return false; }
    const gen B1=subst(B,xy,makevecteur(1,0),false,CTX),c=txt("cos(\xce\xb8)"),s=txt("sin(\xce\xb8)");
    const bool one=p==q && !(b&1) && la_zero(subst(B,xy,makevecteur(1,k),false,CTX)-pow(1+k*k,b/2,CTX)*B1); // (cos^2+sin^2=1)
    t=SF(a-b==1?"r*(%0)":"r^%1*(%0)",vprint(subst(rn(A/(one?B1:B)),xy,makevecteur(c,s),false,CTX)).c_str(),pr(gen(a-b)).c_str());
  }
  if (show){
    VL(R_LAPOLAR,SF("%0=%2*cos(\xce\xb8),%1=%3*sin(\xce\xb8)",vprint(x).c_str(),vprint(y).c_str(),p>1?"r^2":"r",q>1?"r^2":"r"));
    if (t!="0") VL(R_LABOUND,(is_zero(v)?t:vprint(v)+"+"+t)+"->"+vprint(v));
    VL(R_LALIM,vprint(v));
  }
  return true;
}
// 1: the value v, 0: does not exist, -1: not found
static NOINL int la_limit(const gen & f0,const vecteur & xy,const vecteur & ab,bool show,gen & v){
  const gen & x=xy[0],& y=xy[1];
  gen f=ev(f0);
  if (has_op(f,*at_sign) || has_op(f,*at_floor) || has_op(f,*at_piecewise)) return -1;
  { const gen g=rn(f);
    v=ev(subst(g,xy,ab,false,CTX));
    if (finv(v) && evf(v).type==_DOUBLE_){
      const gen c=ev(subst(f,xy,ab,false,CTX));
      if (show){ if (!finv(c)) VL(R_KCAN,vprint(f)+"="+vprint(g)); VL(R_LADIR,vprint(v)); }
      return 1;
    } }
  if (!is_zero(ab[0]) || !is_zero(ab[1])){
    f=rn(subst(f,xy,makevecteur(x+ab[0],y+ab[1]),false,CTX));
    if (show){ VL(R_LAMOVE,SF("%0->%1,%2->%3",vprint(x).c_str(),vprint(x+ab[0]).c_str(),vprint(y).c_str(),vprint(y+ab[1]).c_str())); LA(R_ALINE,f); }
  }
  const std::string sx=vprint(x),sy=vprint(y);
  const gen q=rn(f),N=_numer(q,CTX),D1=_denom(q,CTX);
  const gen zero2=0;
  const bool rat=la_poly(N,x,y) && la_poly(D1,x,y);
  if (!rat){ // one expression u in all of it: x*y, x^2+y^2
    const vecteur l=lvar(q);
    const gen u(idn("u"));
    vecteur T,I;
    bool ok=true;
    EACH(it,l) if (it->type==_SYMB && (dep(*it,x) || dep(*it,y))){ if (arg(*it).type==_VECT && !is(*it,at_pow)) ok=false; T.push_back(*it); I.push_back(identificateur("T"+print_INT_(I.size())+"__")); }
    for (int c=0;ok && c<2;++c){ // y with u=x^2+y^2, u=x*y in it
      const gen Y=c?u/x:ev(SYM(at_sqrt,u-x*x));
      vecteur W;
      EACH(it,T) W.push_back(arg(*it).type==_VECT?pow(rn(subst(arg(*it,0),y,Y,false,CTX)),arg(*it,1),CTX):gen(symbolic(it->_SYMBptr->sommet,rn(subst(arg(*it),y,Y,false,CTX)))));
      const gen h=ev(subst(rn(subst(subst(q,T,I,false,CTX),y,Y,false,CTX)),I,W,false,CTX));
      if (dep(h,x) || dep(h,y)) continue;
      v=rn(ev(SYM(at_limit,c?makesequence(h,u,0):makesequence(h,u,0,1))));
      if (!finv(v) || evf(v).type!=_DOUBLE_) continue;
      if (show){ VL(R_LAONE,c?"u="+vprint(x*y):SF("u=%0^2+%1^2",sx.c_str(),sy.c_str())); VL(R_ALINE,SF("limit(%0,u,0)=%1",vprint(h).c_str(),vprint(v).c_str())); }
      return 1;
    }
  }
  int m=0;
  gen Dm;
  if (rat) la_low(D1,x,y,m,Dm);
  if (!show && rat && (la_polar(q,x,y,0,1,1,false) || la_polar(q,x,y,0,2,1,false) || la_polar(q,x,y,0,1,2,false))){ v=0; return 1; }
  vecteur val;
  const gen k(idn("m"));
  if (!la_path(f,x,y,x,k*x,x,sy+"=m"+sx,R_LAPATH,show,val)) return -1;
  if (dep(val[0],k)){ if (show) VL(R_LADEP,vprint(val[0])); return 0; }
  if (!finv(val[0]) || evf(val[0]).type!=_DOUBLE_){ if (show) VL(R_LADNE,vprint(val[0])); return 0; }
  if (!la_path(f,x,y,zero2,y,y,sx+"=0",R_LAPATH,show,val)) return -1;
  if (!la_zero(val[1]-val[0])){ if (show) VL(R_LADIFF,vprint(val[0])+"!="+vprint(val[1])); return 0; }
  if (!rat) return -1;
  const gen w=rn(subst(Dm,xy,makevecteur(1,k),false,CTX)),w0=rn(subst(Dm,xy,makevecteur(0,1),false,CTX));
  vecteur rt;
  if (dep(w,k)){ const gen s=solv(w,k); if (s.type!=_VECT) return -1; EACH(it,*s._VECTptr){ const gen r=is(*it,at_equal)?arg(*it,1):*it; if (evf(r).type!=_DOUBLE_ || has_i(r)) return -1; rt.push_back(r); } }
  bool up=is_zero(w0);
  v=val[0];
  if (la_polar(q,x,y,v,1,1,show) || la_polar(q,x,y,v,2,1,show) || la_polar(q,x,y,v,1,2,show)) return 1;
  gen x0=0; // along the curves where the bottom is smallest: y=r x+m x^2..., x=x0+m y^2..., x0(y) where the bottom is 0
  { gen a,b; if (is_linear_wrt(D1,x,a,b,CTX) && !dep(a,y) && !is_zero(a)){ up=true; x0=rn(-b/a); }
    else if (is_linear_wrt(D1,y,a,b,CTX) && !dep(a,x) && !is_zero(a)) rt=vecteur(1,rn(-b/a/x)); }
  for (int d=2;d<=6;++d){
    vecteur c=rt;
    if (up) c.push_back(undef);
    EACH(it,c){
      const bool X1=is_undef(*it);
      const size_t m0=mark();
      const gen P=X1?x0+k*pow(y,d,CTX):*it*x+k*pow(x,d,CTX);
      vecteur w1;
      if (!la_path(f,x,y,X1?P:x,X1?y:P,X1?y:x,(X1?sx:sy)+"="+vprint(ev(P)),R_LAPATH,show,w1)) continue;
      const gen & z=w1[0];
      if (dep(z,k)){ if (show) VL(R_LADEP,vprint(z)); return 0; }
      if (!finv(z) || evf(z).type!=_DOUBLE_){ if (show) VL(R_LADNE,vprint(z)); return 0; }
      if (!la_zero(z-v)){ if (show) VL(R_LADIFF,vprint(v)+"!="+vprint(z)); return 0; }
      cut(m0);
    }
  }
  return -1;
}
// limit(f,[x,y],[a,b]): 0 no such limit, else la_limit's result + 2
static NOINL int la_lim(const gen & g,bool show,gen & v){
  if (!is(g,at_limit) || arg(g).type!=_VECT || arg(g)._VECTptr->size()!=3) return 0;
  const gen xy=arg(g,1),ab=ev(arg(g,2));
  if (xy.type!=_VECT || ab.type!=_VECT || xy._VECTptr->size()!=2 || ab._VECTptr->size()!=2) return 0;
  EACH(it,*xy._VECTptr) if (it->type!=_IDNT) return 0;
  EACH(it,*ab._VECTptr) if (evf(*it).type!=_DOUBLE_) return 1;
  return la_limit(arg(g,0),*xy._VECTptr,*ab._VECTptr,show,v)+2;
}
// rref(A), a limit in two letters...: have they steps (not worked out here: ans, the answer)? -1: another problem
int steps_la_able(const char * s,const char * ans,GIAC_CONTEXT){
  const gen g(s,contextptr);
  if (g.type!=_SYMB) return -1;
  ctx_=contextptr;
  const bool none=ans && strstr(ans,"could not");
  if (is(g,at_limit)) return arg(g).type==_VECT && arg(g)._VECTptr->size()>1 && arg(g,1).type==_VECT?!none:-1;
  const char * const n=g._SYMBptr->sommet.ptr()->s;
  const bool pw=is(g,at_pow) && arg(g).type==_VECT && is_minus_one(ev(arg(g,1))),eg=!strncmp(n,"egv",3) || !strncmp(n,"eigen",5);
  const gen a=pw?arg(g,0):arg(g);
  if ((!pw && !eg && strcmp(n,"rref") && strcmp(n,"det") && strcmp(n,"inv")) || a.type==_SYMB || !ckmatrix(ev(a))) return -1;
  vecteur M;
  if (!la_mat(a,M,true)) return 0;
  const unsigned r=M.size();
  if (!strcmp(n,"rref")) return la_mat(a,M,false);
  if (M[0]._VECTptr->size()!=r) return 0;
  if (eg) return r<4 && la_mat(a,M,false) && !(ans && (strpbrk(ans,".") || strstr(ans,"rootof") || strstr(ans,"not enough") || (la_isegv(g) && strstr(ans,"i"))));
  return r==2 || (*n=='d' && r==3) || ((*n=='d' || r<5) && la_mat(a,M,false));
}
