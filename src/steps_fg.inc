// steps_fg.inc - included by steps.cc with the vectors pack (fg_domain in steps_m3c.inc calls it)
// the domain of f and g combined where a sine, a cosine or a tan is in a condition: in (P>=0) and ne (P!=0) of cdomc
static NOINL bool fg_trig1(const vecteur & in,const vecteur & ne,std::string & s){
  gen x=X;
  if (!angle_radian(CTX)) return false;
  bool one=in.size()==1; // (ne: only where that tan has no value)
  EACH(it,ne) one=one && has_op(in[0],*at_tan) && is(*it,at_cos);
  if (one){ // sqrt(sin(x)), ln(cos(x)): one turn
    const gen L=ev(gen(pr(ratn(arg(in[0],0))),CTX)),R=arg(in[0],1);
    vecteur fs; tr_find(L,fs);
    if (fs.size()!=1 || !ineq_trig(L,R,rel_of(in[0]))) return false;
    const step_t & l=out_->back();
    if (l.rule==R_NALL) s="all real numbers";
    else if (l.rule==R_NNONE) return false;
    else { // 0<=x<=pi: 2pi n<=x<=pi+2pi n
      const turn_of tn(fs[0],L,R);
      const std::string t=pr(l.a)+",",v=pr(x);
      vecteur lo,hi;
      std::vector<std::string> o1,o2;
      const char * p=t.c_str(),* q;
      const unsigned vn=v.size();
      for (;(q=strchr(p,','));p=q+1){
        const char * a=p,* b=q;
        while (a<q && !strchr("<=",*a)) ++a;
        if (a==q) return false;
        while (!strchr("<=",b[-1])) --b;
        const char * k=a;
        while (strchr("<=",*k)) ++k; // (after the first sign: x, or the value of x=a)
        const bool two=k<b && !strncmp(k,v.c_str(),vn);
        lo.push_back(gen(two?std::string(p,a-p):std::string(b,q-b),CTX));
        hi.push_back(two?gen(std::string(b,q-b),CTX):gen(undef));
        o1.push_back(std::string(a,k-a)); o2.push_back(two?std::string(k+vn,b-k-vn):std::string("="));
      }
      unsigned n=lo.size();
      if (n>1 && is_zero(lo[0]) && !is_undef(hi[0]) && o1[0]=="<=" && zr(hi[n-1]-*turn_)){ // (cos(x)>0: -pi/2<x<pi/2)
        --n; lo[0]=ratn(ev(lo[n])-*turn_); o1[0]=o1[n];
      }
      gen h=ratn(*turn_/int(n)); // (tan(3x)>0: one interval, pi/3 further each time)
      for (unsigned i=1;i<n;++i) if (o1[i]!=o1[0] || o2[i]!=o2[0] || is_undef(hi[i]) || is_undef(hi[0]) || !zr(ev(lo[i]-lo[0])-int(i)*h) || !zr(ev(hi[i]-hi[0])-int(i)*h)) h=*turn_;
      if (!(h==*turn_)) n=1;
      for (unsigned i=0;i<n;++i){
        if (i) s+=",";
        const std::string a=pr(tr_plus(ratn(lo[i]),h));
        s+=is_undef(hi[i])?v+"="+a:a+o1[i]+v+o2[i]+pr(tr_plus(ratn(hi[i]),h));
      }
    }
    return true;
  }
  EACH(it,in){ // sqrt(x)/sin(x): x>=0
    if (has_op(*it,*at_sin) || has_op(*it,*at_cos) || has_op(*it,*at_tan)) return false;
    const gen r=solv(*it,x);
    if (r.type!=_VECT || r._VECTptr->size()!=1) return false;
    if (r[0]==x) continue;
    if (!s.empty()) s+=",";
    s+=piece(r[0],x);
  }
  vecteur c;
  EACH(it,ne){
    vecteur w;
    { const gen q=norm(*it); if (tr_fn(q)) w.push_back(q); else flat(at_prod,fac(nmr(ratn(q))),w); }
    EACH(jt,w){
      gen P=*jt;
      if (is(P,at_neg)) P=arg(P);
      if (is(P,at_pow) && !dep(arg(P,1))) P=arg(P,0);
      if (!dep(P)) continue;
      vecteur fs,z; tr_find(P,fs);
      if (fs.empty()){ const gen r=croots(solv(symb_equal(P,0),x),x); EACH(kt,*r._VECTptr) if (!equalposcomp(c,*kt)) c.push_back(*kt); continue; }
      if (fs.size()!=1) return false;
      const turn_of tn(fs[0],P,zero);
      trsol_=&z;
      const bool ok=tr_one(fs[0],P,zero);
      trsol_=0;
      if (!ok) return false;
      const unsigned n=z.size();
      if (!n) continue;
      const gen h=ratn(*turn_/int(n));
      bool even=true; // (0 and pi: pi n)
      for (unsigned i=1;i<n;++i) even=even && zr(z[i]-z[0]-int(i)*h);
      for (unsigned i=0;i<(even?1:n);++i){ const gen t=tr_plus(z[i],even?h:*turn_); if (!equalposcomp(c,t)) c.push_back(t); }
    }
  }
  if (c.empty() && s.empty()) s="all real numbers";
  EACH(it,c){ if (!s.empty()) s+=","; s+=pr(x)+"!="+pr(*it); }
  return true;
}
static NOINL bool fg_trig(const vecteur & in,const vecteur & ne,std::string & s,bool show){
  if (show) return fg_trig1(in,ne,s);
  const gen x=X;
  steps_quiet q;
  q.in(x); q.x=x;
  return fg_trig1(in,ne,s);
}
