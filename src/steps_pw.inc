// steps_pw.inc - included by steps.cc: piecewise functions (giac's piecewise(c1,f1,c2,f2,...[,else]), typed
// cases(f1,c1,...): answer.cc). The line is cut where a condition changes; between two cuts one piece holds,
// found by a number put in the conditions. From that: their steps, a derivative that says nothing at a
// corner, an antiderivative whose pieces meet.
std::string cases_text(const gen & g); // answer.cc: g printed, a piecewise function as cases(...)

struct pwl { vecteur lo,hi,f,i; unsigned size() const { return i.size(); } int at(int k) const { return i[k].val; } }; // on (lo[k],hi[k]) the piece i[k], f[k] (i -1: none)
// where c changes: the numbers x is compared with; false: a condition not understood
static NOINL bool pw_cuts(const gen & c,vecteur & b){
  if (c.type!=_SYMB || arg(c).type!=_VECT) return !dep(c);
  if (is(c,at_and) || is(c,at_ou)){ EACH(it,*arg(c)._VECTptr) if (!pw_cuts(*it,b)) return false; return true; }
  if (arg(c)._VECTptr->size()!=2 || !(is(c,at_superieur_strict) || is(c,at_superieur_egal) || is(c,at_inferieur_strict) || is(c,at_inferieur_egal) || is(c,at_equal))) return false;
  const gen u=arg(c,0),v=arg(c,1);
  vecteur z;
  if (u==X) z.push_back(ev(v)); else if (v==X) z.push_back(ev(u)); else z=meet(u,v);
  EACH(it,z){ if (evf(*it).type!=_DOUBLE_) return false; if (!equalposcomp(b,*it)) b.push_back(*it); }
  return true;
}
// the piece of v that holds at x=c: its number, -1 none, -2 not known
static NOINL int pw_at(const vecteur & v,const gen & c){
  for (unsigned i=0;2*i<v.size();++i){
    if (2*i+1==v.size()) return i;
    if (is(v[2*i],at_equal)){ if (is_zero(rn(sub(arg(v[2*i],0)-arg(v[2*i],1),X,c)))) return i; continue; } // (x=1: a point of its own)
    gen t=ev(sub(v[2*i],X,c));
    if (!is_zero(t) && !is_one(t)) t=ev(sub(v[2*i],X,evf(c)));
    if (is_one(t)) return i;
    if (!is_zero(t)) return -2;
  }
  return -1;
}
static NOINL gen pw_f(const vecteur & v,int i){ return i<0?gen(undef):2*i+1==(int)v.size()?v[2*i]:v[2*i+1]; }
static NOINL bool pw_split(const vecteur & v,pwl & P){
  vecteur b;
  for (unsigned i=0;i+1<v.size();i+=2) if (!pw_cuts(v[i],b)) return false;
  for (unsigned i=1;i<b.size();++i)
    for (unsigned j=i;j && is_strictly_greater(b[j-1],b[j],CTX);--j) swapgen(b[j-1],b[j]);
  for (unsigned i=0;i<=b.size();++i){
    const gen lo=i?b[i-1]:gen(minus_inf),hi=i<b.size()?b[i]:gen(plus_inf);
    const int k=pw_at(v,b.empty()?gen(0):!i?hi-1:i==b.size()?lo+1:(lo+hi)/2);
    if (k==-2) return false;
    if (P.size() && P.at(P.size()-1)==k && pw_at(v,lo)==k){ P.hi.back()=hi; continue; } // (the same piece goes on)
    P.lo.push_back(lo); P.hi.push_back(hi); P.f.push_back(pw_f(v,k)); P.i.push_back(k);
  }
  return true;
}
// the pieces g[k] on P's intervals as one function; in: an end belongs to the piece that holds there, false: ends[k] says so
// for the cut between k-1 and k
static NOINL gen pw_make(const vecteur & v,const pwl & P,const vecteur & g,const vecteur * ends){
  vecteur w;
  for (unsigned k=0;k<P.size();++k){
    if (P.at(k)<0) continue;
    gen a=undef,b=undef;
    if (!is_inf(P.lo[k])) a=symbolic(pw_at(v,P.lo[k])==P.at(k) && (!ends || is_one((*ends)[k]))?at_superieur_egal:at_superieur_strict,makesequence(X,P.lo[k]));
    if (!is_inf(P.hi[k])) b=symbolic(pw_at(v,P.hi[k])==P.at(k) && (!ends || is_one((*ends)[k+1]))?at_inferieur_egal:at_inferieur_strict,makesequence(X,P.hi[k]));
    if (is_undef(a) && is_undef(b)) return g[k];
    w.push_back(is_undef(a)?b:is_undef(b)?a:SYM2(at_and,a,b));
    w.push_back(g[k]);
    if (ends && k+1<P.size() && is_one((*ends)[k+1])){ // (a point between two pieces, with its own value: x^2*sin(1/x), 0 at 0)
      const int m=pw_at(v,P.hi[k]);
      if (m!=P.at(k) && m!=P.at(k+1)){ w.push_back(symb_equal(X,P.hi[k])); w.push_back((*ends)[P.size()+1+k+1]); }
    }
  }
  return SYM(at_piecewise,gen(w,_SEQ__VECT));
}
static NOINL gen pw_short(const gen & g){ // simplified when that is shorter: 2x+2 for 2(x+1), but (x+1)^9 as it is
  const gen a=norm(g),b=norm(rn(g));
  return pr(b).size()<=pr(a).size()?b:a;
}
// an expression with piecewise functions in it (2 times one, the sum of two, x times one): one piecewise function, cut
// wherever one of them changes; show: each part's line and the whole as steps
static NOINL bool pw_one(const gen & e,vecteur & v,bool show){
  static const unary_function_ptr * const ops[]={at_equal,at_superieur_strict,at_superieur_egal,at_inferieur_strict,at_inferieur_egal,at_derive,at_integrate,at_limit,at_sum};
  const vecteur ps=lop(e,at_piecewise);
  if (e.type!=_SYMB || ps.empty()) return false;
  vecteur ids,b;
  gen rest=e;
  EACH(it,ps){
    if (arg(*it).type!=_VECT) return false;
    const vecteur & w=*arg(*it)._VECTptr;
    EACH(jt,w) if (has_op(*jt,*at_piecewise)) return false;
    for (unsigned i=0;i+1<w.size();i+=2) if (!pw_cuts(w[i],b)) return false;
    ids.push_back(identificateur("pw"+print_INT_(ids.size())));
    rest=subst(rest,*it,ids.back(),true,CTX);
  }
  for (unsigned i=0;i<sizeof(ops)/sizeof(*ops);++i) if (has_op(rest,*ops[i])) return false;
  if (b.empty()) return false;
  for (unsigned i=1;i<b.size();++i)
    for (unsigned j=i;j && is_strictly_greater(b[j-1],b[j],CTX);--j) swapgen(b[j-1],b[j]);
  // between the cuts and at them (2i: the i-th interval, 2i+1: the cut after it): the piece of each that holds
  const int n=2*b.size()+1;
  vecteur key;
  for (int i=0;i<n;++i){
    const int k=i/2;
    const gen c=i&1?b[k]:!k?b[0]-1:i==n-1?b[k-1]+1:(b[k-1]+b[k])/2;
    vecteur t;
    EACH(it,ps){ int q=pw_at(*arg(*it)._VECTptr,c); if (q==-2) return false; if ((i&1) && q>=0 && !finv(ev(sub(pw_f(*arg(*it)._VECTptr,q),X,c)))) q=-1; t.push_back(q); } // (x*(1/x) has no value at 0)
    key.push_back(t);
  }
  v.clear();
  for (int i=0;i<n;){
    int j=i;
    while (j+1<n && key[j+1]==key[i]) ++j;
    vecteur fs;
    bool all=true;
    for (unsigned q=0;q<ps.size();++q){ const int k=key[i][q].val; all=all && k>=0; fs.push_back(pw_f(*arg(ps[q])._VECTptr,k)); }
    if (all){
      const gen typed=norm(subst(subst(rest,ids,fs,true,CTX),X,i==j && (i&1)?b[i/2]:X,true,CTX)),f=pw_short(ev(typed));
      gen lo=undef,hi=undef,c;
      if (i) lo=symbolic(i&1?at_superieur_egal:at_superieur_strict,makesequence(X,b[(i-1)/2]));
      if (j<n-1) hi=symbolic(j&1?at_inferieur_egal:at_inferieur_strict,makesequence(X,b[j/2]));
      c=is_undef(lo)?hi:is_undef(hi)?lo:i==j && (i&1)?symb_equal(X,b[i/2]):gen(SYM2(at_and,lo,hi));
      if (is_undef(c)) return false; // (the same everywhere)
      if (show){ const std::string s=pr(typed),t=pr(f); S(v.empty()?R_PWSEG:R_PWNEXT,SYM2(at_piecewise,c,s==t?f:txt(s+"="+t))); }
      v.push_back(c); v.push_back(f);
    }
    i=j+1;
  }
  if (v.empty()) return false;
  if (show) S(R_PWONE,SYM(at_piecewise,gen(v,_SEQ__VECT)));
  return true;
}
// g worked out is one piecewise function: its conditions and pieces in v
static NOINL bool pw_of(const gen & g,vecteur & v,bool show=false){
  const gen e=is(g,at_piecewise)?g:ev(g);
  if (e.type!=_SYMB) return false;
  if (!is(e,at_piecewise)) return pw_one(e,v,show);
  if (arg(e).type!=_VECT) return false;
  v=*arg(e)._VECTptr;
  EACHW(it,v) if (has_op(*it,*at_piecewise)) return false;
  return v.size()>1;
}
static NOINL void pw_row(const vecteur & v,int i){ // "this piece": f if c
  const gen f=pw_f(v,i);
  S(R_PWON,2*i+1==(int)v.size()?txt("cases("+pr(norm(f))+")"):SYM2(at_piecewise,v[2*i],norm(f)));
}
static NOINL gen pw_end(const gen & f,const gen & c,int d){ // f at c, or its limit from the side d
  const gen y=ev(sub(f,X,c));
  return finv(y)?y:ev(SYM(at_limit,gen(makevecteur(f,X,c,d),_SEQ__VECT)));
}
static NOINL gen pw_sub(const gen & op){ // op's own steps, a level in; its value
  const size_t m=mark();
  ++depth_;
  gen r=one(norm(op));
  --depth_;
  if (is_undef(r)){ cut(m); r=ev(op); }
  return r;
}
// the derivative (der) or an antiderivative of the function v; show: as steps. undef: not worked out here
static NOINL gen pw_calc(const vecteur & v,bool der,bool show){
  pwl P;
  if (!pw_split(v,P)) return undef;
  vecteur g,seen;
  for (unsigned k=0;k<P.size();++k){
    if (P.at(k)<0){ g.push_back(undef); continue; }
    const gen op=symbolic(der?at_derive:at_integrate,makesequence(P.f[k],X));
    int o=-1;
    for (unsigned j=0;j<k;++j) if (P.at(j)==P.at(k)) o=j;
    if (show && o<0) pw_row(v,P.at(k));
    gen r=o>=0?g[o]:ev(op);
    if (show && o<0) pw_sub(op);
    if (is_undef(r) || (!der && has_op(r,*at_integrate))) return undef;
    g.push_back(der?pw_short(r):r);
  }
  vecteur ends(2*P.size()+2,zero); // (then the derivatives there)
  bool moved=false;
  for (unsigned k=1;k<P.size();++k){
    if (P.at(k-1)<0 || P.at(k)<0) continue;
    const gen c=P.lo[k],at=symb_equal(X,c);
    if (der){
      const gen l=pw_end(P.f[k-1],c,-1),r=pw_end(P.f[k],c,1);
      const gen m=pw_f(v,pw_at(v,c)),y=is_undef(m)?m:ev(sub(m,X,c));
      gen dl=ev(sub(g[k-1],X,c)),dr=ev(sub(g[k],X,c));
      if (!finv(dl) && finv(y)) dl=pw_end(ratq(P.f[k-1]-y,X-c),c,-1); // (by its definition)
      if (!finv(dr) && finv(y)) dr=pw_end(ratq(P.f[k]-y,X-c),c,1);
      if (!finv(l) || !finv(r) || is_undef(y) || !is_zero(rn(l-r)) || !is_zero(rn(l-y))){ if (show) S(R_PWJUMP,at); }
      else if (!finv(dl) || !finv(dr) || !is_zero(rn(dl-dr))){ if (show) S(R_PWCORN,at); }
      else { ends[k]=plus_one; ends[P.size()+1+k]=dl; if (show) S(R_PWMEET,at); }
    }
    else {
      const gen d=rn(ev(sub(g[k-1],X,c)-sub(g[k],X,c)));
      if (!finv(d)) continue;
      if (!is_zero(d)){ g[k]=symb_plus(g[k],d); moved=true; }
    }
  }
  const gen r=pw_make(v,P,g,der?&ends:0);
  if (show) S(moved?R_PWJOIN:R_PWRES,r);
  return r;
}
// the n-th derivative, or an antiderivative
static NOINL gen pw_times(vecteur v,bool der,int n,bool show){
  gen r=pw_calc(v,der,show);
  while (--n>0 && !is_undef(r)) r=pw_of(r,v)?pw_calc(v,der,show):ev(SYM2(at_derive,r,X));
  return r;
}
static NOINL int pw_order(const vecteur & a,bool der){ // diff(f,x): 1, diff(f,x,2): 2; 0: not one of these
  if (a.size()==2) return 1;
  return der && a.size()==3 && a[2].type==_INT_ && a[2].val>0 && a[2].val<10?a[2].val:0;
}
// the intervals l and r of P on the left and right of p; d: one side alone
static NOINL void pw_sides(const pwl & P,const gen & p,int d,int & l,int & r){
  l=r=-1;
  for (unsigned k=0;k<P.size();++k){
    if (is_inf(p)?p==P.hi[k]:is_strictly_greater(p,P.lo[k],CTX) && is_greater(P.hi[k],p,CTX)) l=k;
    if (is_inf(p)?p==P.lo[k]:is_strictly_greater(P.hi[k],p,CTX) && is_greater(p,P.lo[k],CTX)) r=k;
  }
  if (is_inf(p) || d) (is_inf(p)?(l<0?l:r):d<0?r:l)=l<0?r:l; // (one side: that one)
  if (d>0 && !is_inf(p)) l=r;
}
// a limit ([left, right] when they differ) or an integral over an infinite interval; undef: giac's
static NOINL gen pw_whole(const vecteur & v,const vecteur & a,bool lim){
  pwl P;
  if (!pw_split(v,P)) return undef;
  const gen p=ev(a[2]);
  if (lim){
    const gen d=a.size()>3?ev(a[3]):zero;
    int l,r;
    pw_sides(P,p,d.type==_INT_?d.val:0,l,r);
    if (l<0 || r<0 || P.at(l)<0 || P.at(r)<0) return undef;
    if (P.at(l)==P.at(r)){ vecteur w(a); w[0]=P.f[l]; return ev(SYM(at_limit,gen(w,_SEQ__VECT))); }
    const gen L=ev(SYM(at_limit,gen(makevecteur(P.f[l],X,p,-1),_SEQ__VECT))),R=ev(SYM(at_limit,gen(makevecteur(P.f[r],X,p,1),_SEQ__VECT)));
    if (undone(L) && !is_inf(L)) return undef;
    if (undone(R) && !is_inf(R)) return undef;
    return L==R || is_zero(rn(L-R))?L:gen(makevecteur(L,R));
  }
  const gen q=ev(a[3]);
  if (!is_inf(p) && !is_inf(q)) return undef;
  gen s=0;
  for (unsigned k=0;k<P.size();++k){
    const gen l=is_greater(p,P.lo[k],CTX)?p:P.lo[k],h=is_greater(P.hi[k],q,CTX)?q:P.hi[k];
    if (!is_strictly_greater(h,l,CTX) || is_zero(P.f[k])) continue;
    if (P.at(k)<0) return undef;
    s=s+ev(symbolic(at_integrate,makesequence(P.f[k],X,l,h)));
  }
  return s;
}
// 2 times a piecewise function, the sum of two, ... as one, not inside a call; undef: not that
static NOINL gen pw_alone(const gen & g,bool show,GIAC_CONTEXT){
  if (!(is(g,at_plus) || is(g,at_prod) || is(g,at_neg) || is(g,at_binary_minus) || is(g,at_division) || is(g,at_inv) || is(g,at_pow))) return undef;
  ctx_=contextptr;
  gen e=g;
  if (!has_op(g,*at_piecewise)){ // (f(x)+g(x), defined as piecewise functions)
    const vecteur c=lop(g,at_of);
    bool any=false;
    EACH(it,c) any=any || !lidnt(arg(*it).type==_VECT?gen(arg(*it)._VECTptr->back()):arg(*it)).empty();
    if (!any) return undef;
    e=ev(g);
    if (!has_op(e,*at_piecewise)) return undef;
  }
  gen x=0,* const old=var_;
  const vecteur ps=lop(e,at_piecewise);
  EACH(it,ps){ // the letter of the conditions
    if (arg(*it).type!=_VECT) return undef;
    const vecteur ids=lidnt(arg(*it,0));
    if (ids.size()!=1 || (!is_zero(x) && !(x==ids[0]))) return undef;
    x=ids[0];
  }
  if (x.type!=_IDNT) return undef;
  var_=&x;
  vecteur v;
  const bool ok=!is(e,at_piecewise) && pw_one(ev(e),v,show);
  var_=old;
  return ok?gen(SYM(at_piecewise,gen(v,_SEQ__VECT))):undef;
}
// analyze.cc: g with piecewise functions in it as one; undef: not worked out
gen steps_pw_join(const gen & g,const gen & x_,GIAC_CONTEXT){
  gen x=x_,* const old=var_;
  ctx_=contextptr; var_=&x;
  vecteur v;
  const bool ok=pw_one(g,v,false);
  var_=old;
  return ok?gen(SYM(at_piecewise,gen(v,_SEQ__VECT))):undef;
}
// answer.cc: diff(f,x), integrate(f,x), a limit or an integral over an infinite interval of a piecewise function; undef: not one
gen steps_pw_value(const gen & g,GIAC_CONTEXT){
  const bool lim=is(g,at_limit);
  { const gen r=pw_alone(g,false,contextptr); if (!is_undef(r)) return r; }
  if (!(is(g,at_derive) || is(g,at_integrate) || lim) || arg(g).type!=_VECT || arg(g)._VECTptr->size()<2 || arg(g,1).type!=_IDNT) return undef;
  const vecteur a=*arg(g)._VECTptr;
  const bool whole=lim?a.size()>2:is(g,at_integrate) && a.size()==4 && (is_inf(ev(a[2])) || is_inf(ev(a[3]))); // (not for others: it works the inside of a double integral out)
  const int n=whole?1:pw_order(a,is(g,at_derive));
  if (!n) return undef;
  gen x=arg(g,1),* const old=var_;
  vecteur v;
  ctx_=contextptr; var_=&x;
  const gen r=pw_of(arg(g,0),v)?whole?pw_whole(v,a,lim):pw_times(v,is(g,at_derive),n,false):undef;
  var_=old;
  return r;
}
// analyze.cc: g cut into its pieces: e[i] on (lo[i],hi[i]), undef where none holds; in: 1 where lo[i], then hi[i] belongs to it; false: a condition not understood
bool steps_pw_pieces(const gen & g,const gen & x_,vecteur & lo,vecteur & hi,vecteur & e,vecteur * in,GIAC_CONTEXT){
  if (!is(g,at_piecewise) || arg(g).type!=_VECT) return false;
  gen x=x_,* const old=var_;
  ctx_=contextptr; var_=&x;
  pwl P;
  const bool ok=pw_split(*arg(g)._VECTptr,P);
  for (unsigned k=0;ok && in && k<P.size();++k) for (int s=0;s<2;++s){ const gen & c=s?P.hi[k]:P.lo[k]; in->push_back(!is_inf(c) && P.at(k)>=0 && pw_at(*arg(g)._VECTptr,c)==P.at(k)?1:0); }
  var_=old;
  lo=P.lo; hi=P.hi; e=P.f;
  return ok;
}
// f(1) of a function defined as one: that function, x=1; 0: not one
static NOINL gen pw_user(const gen & g){
  if (!is(g,at_of) || arg(g).type!=_VECT || arg(g)._VECTptr->size()!=2 || arg(g,0).type!=_IDNT || evf(arg(g,1)).type!=_DOUBLE_) return 0;
  if (!is(ev(arg(g,0)),at_program)) return 0;
  const gen x(idn("x")),f=ev(SYM2(at_of,arg(g,0),x));
  return is(f,at_piecewise)?SYM2(at_subst,f,symb_equal(x,arg(g,1))):gen(0);
}
static NOINL bool pw_steps(const gen & input){
  if (!is_undef(pw_alone(input,true,CTX))) return true;
  const gen us=pw_user(input),g=is_zero(us)?input:us;
  if (is(g,at_equal) && !lop(g,at_abs).empty() && lidnt(g).size()==1) return pw_steps(SYM2(at_solve,g,lidnt(g)[0])); // (typed alone)
  if (g.type!=_SYMB || arg(g).type!=_VECT || arg(g)._VECTptr->size()<2) return false;
  const vecteur & a=*arg(g)._VECTptr;
  gen x=a[1],c;
  vecteur v;
  pwl P;
  if (is(g,at_subst) && is(x,at_equal)){ c=arg(x,1); x=arg(x,0); }
  if (x.type!=_IDNT) return false;
  gen * const old=var_;
  var_=&x;
  const size_t m0=mark();
  bool ok=false;
  if (is(g,at_solve)){
    gen q=a[0];
    if (is(q,at_equal) && !has_op(q,*at_piecewise)){ // |x-2|+|x+1|=5: each one as a piecewise function
      const vecteur ab=lop(ev(q),at_abs);
      gen e=ev(q);
      unsigned n=0;
      EACH(it,ab){
        const gen A=rn(arg(*it));
        if (!dep(A)) continue;
        if (!polyf(A) || !only_x(A) || !is_one(degx(A))){ n=0; break; }
        const gen r=ratn(-co(A,0)/co(A,1)),p=SYM(at_piecewise,makesequence(symbolic(spos(co(A,1))?at_superieur_egal:at_inferieur_egal,makesequence(x,r)),A,rn(-A)));
        S(n?R_ALINE:R_PWABS,*it,p);
        if (n) out_->back().a=symb_equal(*it,p);
        e=subst(e,*it,p,true,CTX);
        ++n;
      }
      if (n==1){ // (|x-1|=x+3: two cases, abs_steps)
        const gen u(idn("u__")),t=sub(ev(q),ab[0],u);
        if (ab.size()>1 || !dep(t) || arg(t,0)==u || arg(t,1)==u) n=0;
      }
      if (n) q=e; else cut(m0);
    }
    vecteur ps=lop(is(q,at_equal)?q:ev(q),at_piecewise);
    if (ps.size()>1 && is(q,at_equal)){ // (several: all on one side, as one function)
      const gen d=symb_plus(arg(q,0),symb_neg(arg(q,1)));
      S(R_QSTD,norm(d));
      if (pw_of(d,v,true)){ q=symb_equal(SYM(at_piecewise,gen(v,_SEQ__VECT)),0); ps=vecteur(1,arg(q,0)); }
    }
    if (ps.size()==1 && is(q,at_equal) && pw_of(ps[0],v) && pw_split(v,P)){
      vecteur r;
      ok=true;
      for (unsigned k=0;ok && 2*k<v.size();++k){
        const gen e=subst(q,ps[0],pw_f(v,k),true,CTX);
        pw_row(v,k);
        if (!dep(e)){ // (a number = a number)
          const bool t=is_zero(rn(ev(arg(e,0)-arg(e,1))));
          S(t?R_PWALL:R_PWNEV,symb_equal(ev(arg(e,0)),ev(arg(e,1))));
          if (t && 2*k+1<v.size()) r.push_back(v[2*k]);
          continue;
        }
        const size_t m=mark();
        ++depth_;
        if (!eq_steps(SYM2(at_solve,e,x))) cut(m);
        --depth_; var_=&x; rel_=0;
        const gen s=solv(e,x);
        if (s.type!=_VECT){ ok=false; break; }
        if (s._VECTptr->empty()) continue;
        EACH(it,*s._VECTptr){
          const gen u=is(*it,at_equal)?arg(*it,1):*it;
          if (evf(u).type!=_DOUBLE_){ ok=false; break; }
          const bool in=pw_at(v,u)==(int)k;
          S(in?R_PWIN:R_PWOUT,symb_equal(x,u));
          if (in && !equalposcomp(r,symb_equal(x,u))) r.push_back(symb_equal(x,u));
        }
      }
      if (ok) S(R_PWRES,r.empty()?txt("none"):r.size()==1?r[0]:gen(r,_SEQ__VECT));
    }
  }
  else if (!pw_of(a[0],v,true) || !pw_split(v,P)) ;
  else if (is(g,at_subst)){
    const int i=pw_at(v,c);
    if (i>=0){
      const gen f=norm(pw_f(v,i));
      pw_row(v,i); out_->back().rule=R_PWPICK;
      S(R_SUBV,dep(f)?line3("%0=%1",subst(f,x,txt("("+pr(c)+")"),true,CTX),ev(sub(f,x,c))):f,0);
      ok=true;
    }
  }
  else if ((is(g,at_derive) || is(g,at_integrate)) && pw_order(a,is(g,at_derive))) ok=!is_undef(pw_times(v,is(g,at_derive),pw_order(a,is(g,at_derive)),true));
  else if (a.size()==4 && is(g,at_integrate)){
    gen A=ev(a[2]),B=ev(a[3]);
    vecteur I;
    const bool back=is_strictly_greater(A,B,CTX); // (from 3 to 0: the pieces from the right)
    if (back) swapgen(A,B);
    ok=is_strictly_greater(B,A,CTX);
    int k1=0;
    for (unsigned n=0;ok && n<P.size();++n){
      const unsigned k=back?P.size()-1-n:n;
      const gen l=is_greater(A,P.lo[k],CTX)?A:P.lo[k],h=is_greater(P.hi[k],B,CTX)?B:P.hi[k];
      if (!is_strictly_greater(h,l,CTX)) continue;
      if (P.at(k)<0) ok=false; // (not defined all the way)
      I.push_back(symbolic(at_integrate,makesequence(norm(P.f[k]),x,back?h:l,back?l:h))); k1=P.at(k);
    }
    if (ok && !I.empty()){
      if (I.size()==1){ pw_row(v,k1); out_->back().rule=R_PWPICK; } else S(R_PWSPL,g,symb_plus(I));
      vecteur r;
      EACH(it,I){ if (I.size()>1) S(R_PART,*it); r.push_back(pw_sub(*it)); }
      const gen s=ev(symb_plus(r));
      if (I.size()>1) S(R_EQV,symb_plus(r),bigp(s)?s:nrm(s));
    }
  }
  else if (is(g,at_limit) && a.size()>=3){
    const gen p=ev(a[2]);
    const int d=a.size()>3 && ev(a[3]).type==_INT_?ev(a[3]).val:0;
    int l,r;
    pw_sides(P,p,d,l,r);
    if (l>=0 && r>=0 && P.at(l)>=0 && P.at(r)>=0){
      const bool one1=P.at(l)==P.at(r);
      gen w[2],q[2];
      for (int s=0;s<(one1?1:2);++s){
        const int h=s?r:l;
        pw_row(v,P.at(h));
        vecteur la=makevecteur(P.f[h],x,p);
        if (!one1) la.push_back(s?1:-1); else if (d) la.push_back(d);
        q[s]=SYM(at_limit,gen(la,_SEQ__VECT));
        w[s]=pw_sub(q[s]);
      }
      if (!one1){
        if (is_zero(rn(w[0]-w[1]))) S(R_PWBOTH,symb_equal(g,w[0]));
        else S(R_LDNE,symb_equal(q[0],w[0]),symb_equal(q[1],w[1]));
      }
      ok=true;
    }
  }
  var_=old;
  if (!ok) cut(m0);
  return ok;
}
