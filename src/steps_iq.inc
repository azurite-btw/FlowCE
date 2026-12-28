// steps_iq.inc - included by steps.cc: systems of inequalities in two letters, solve([y<-2,x^2-y>=0],[x,y]). Each side is
// a*y^2+b*y+c, a b c rational in x, |P(x)| and sqrt(P(x)). The plane is cut at every x where the borders' order can change; between two cuts one
// column tells all: a point between and on every two borders, and which inequalities hold there. From that: no solution,
// the inequalities not needed, the corners.
struct iqe { gen L,R,a,b,c; int rel; }; // L rel R (relop; 0: =), L-R=a*y^2+b*y+c
enum { IQN=6 };
struct iqs { gen x,y; std::vector<iqe> q; std::vector<unsigned char> pts; unsigned keep,typed; bool any; vecteur corners,tip; }; // typed: that many of q, after them P>=0 of each root; tip: P of each |P|
// pts: the inequalities that hold at each point tried; any: one of them holds somewhere
static NOINL bool iq_lin(const iqe & e){ return is_zero(e.a) && !is_zero(e.b); }
static NOINL bool iq_xonly(const iqe & e){ return is_zero(e.a) && is_zero(e.b); }
// 0: no system of inequalities, 1: read, -1: not of a kind solved here
static NOINL int iq_read(const gen & input,iqs & s,bool eqs=false){ // (eqs: equations alone too)
  if (!is(input,at_solve) || arg(input).type!=_VECT || arg(input)._VECTptr->size()!=2) return 0;
  const gen & l=arg(input,0),& u=arg(input,1);
  if (u.type!=_VECT || u._VECTptr->size()<2 || u[0].type!=_IDNT || u[1].type!=_IDNT) return 0;
  vecteur v;
  if (l.type==_VECT) EACH(it,*l._VECTptr) flat(at_and,*it,v); else flat(at_and,l,v); // (0<x<3: two)
  bool any=eqs;
  EACH(it,v){ if (!rel_of(*it) && !is(*it,at_equal)) return any?-1:0; any=any || rel_of(*it); }
  if (!any) return 0;
  if (v.size()>IQN || u._VECTptr->size()>2) return -1;
  s.x=u[0]; s.y=u[1];
  vecteur rad;
  EACH(it,v){
    iqe e;
    e.rel=rel_of(*it); e.L=ev(arg(*it,0)); e.R=ev(arg(*it,1));
    const gen g=rats(e.L,e.R);
    const vecteur w=lvar(g);
    EACH(k,w) if (!(*k==s.x) && !(*k==s.y)){ // (rational in x and y but for |P(x)| and roots)
      const bool ab=is(*k,at_abs);
      const gen P=ab?arg(*k):is(*k,at_sqrt) || (is(*k,at_pow) && arg(*k,1)==plus_one_half)?(is(*k,at_pow)?arg(*k,0):arg(*k)):gen(undef);
      if (is_undef(P) || dep(P,s.y)) return -1;
      const vecteur l=lvar(P);
      if (l.size()!=1 || !(l[0]==s.x) || dep(dnm(P),s.x)) return -1;
      vecteur & t=ab?s.tip:rad;
      if (!equalposcomp(t,P)) t.push_back(P);
    }
    const gen d=ratn(D(g,s.y));
    e.a=ratn(D(d,s.y)/2);
    if (dep(e.a,s.y)) return -1;
    e.b=ratn(sub(d,s.y,zero)); e.c=ratn(sub(g,s.y,zero));
    s.q.push_back(e);
  }
  s.typed=s.q.size();
  EACH(it,rad){ iqe e; e.rel=4; e.L=*it; e.R=e.a=e.b=0; e.c=*it; s.q.push_back(e); }
  if (s.q.size()>IQN) return -1;
  return 1;
}
static NOINL gen iq_f(const iqe & e){ const gen f=ratq(-e.c,e.b); return positive_first(dep(dnm(f),X)?f:expand(f,CTX)); } // the border y=f(x)
static NOINL gen iq_line(const gen & a,int rel,const gen & b){ return line3("%0@2%1",a,b,rel); }
// the inequality for y, or for x: y<=x^2; as typed when that takes cases. turned: divided by a negative number. rel 0: its border
static NOINL gen iq_text(const iqs & s,const iqe & e,int rel,bool * turned=0){
  gen k=0,f,v;
  if (iq_lin(e) && !dep(e.b,s.x)){ k=e.b; f=iq_f(e); v=s.y; }
  else if (iq_xonly(e)){
    gen al,be;
    if (is_linear_wrt(e.c,s.x,al,be,CTX) && !is_zero(al) && !dep(al,s.x)){ k=al; f=ratq(-be,al); v=s.x; }
  }
  if (is_zero(k)) return iq_line(e.L,rel,e.R);
  if (rel && spos(-k)){
    if (turned) *turned=true;
    rel+=rel>2?-2:2;
  }
  return iq_line(v,rel,f);
}
// the real zeros of h in x
static NOINL vecteur iq_roots(const gen & h,const gen & x){
  const gen n=nmr(ratn(h));
  vecteur r;
  if (!dep(n,x)) return r;
  gen X1=x,* const old=var_;
  var_=&X1;
  r=meet(n,zero);
  if (has_op(n,*at_abs) || has_op(n,*at_sqrt) || has_op(n,*at_pow) && !polyf(n)){ // (squared on the way: only those that fit)
    vecteur w;
    EACH(it,r) if (std::fabs(num(ev(sub(n,x,*it))))<1e-3) w.push_back(*it);
    var_=old;
    return w;
  }
  const gen d=degx(n);
  if (d.type==_INT_ && d.val>2){ // (those giac has no formula for: decimals)
    const gen p=_proot(makesequence(n,x),CTX);
    if (p.type==_VECT) EACH(it,*p._VECTptr){
      const gen t=evf(*it);
      if (t.type!=_DOUBLE_) continue;
      bool have=false;
      EACH(k,r) have=have || std::fabs(num(*k)-num(t))<1e-3*(1+std::fabs(num(t)));
      if (!have) r.push_back(t);
    }
  }
  var_=old;
  return r;
}
static NOINL void iq_add(vecteur & p,const gen & x,const gen & y){
  if (evf(x).type!=_DOUBLE_ || evf(y).type!=_DOUBLE_ || !finv(y)) return;
  const gen g=gen(makevecteur(x,y),_SEQ__VECT);
  if (!equalposcomp(p,g)) p.push_back(g);
}
static NOINL gen iq_at(const iqe & e,const gen & y){ return (e.a*y+e.b)*y+e.c; }
static NOINL void iq_over(vecteur & p,const iqs & s,const iqe & o,const gen & x){ // o's points at that x
  const vecteur t=iq_roots(ev(sub(iq_at(o,s.y),s.x,x)),s.y);
  EACH(j,t) iq_add(p,x,*j);
}
// b y+c=0 where b and c are both 0: every y (x*y=0 is the line x=0 too), so o's points there
static NOINL void iq_upright(vecteur & p,const iqs & s,const gen & b,const gen & c,const iqe & o){
  if (!dep(b,s.x)) return;
  const vecteur r=iq_roots(b,s.x);
  EACH(it,r) if (is_zero(rn(ev(sub(c,s.x,*it))))) iq_over(p,s,o,*it);
}
// the points of o's border on y=f(x); that is b y+c=0
static NOINL void iq_on(vecteur & p,const iqs & s,const iqe & o,const gen & f,const gen & b,const gen & c){
  const vecteur r=iq_roots(iq_at(o,f),s.x);
  EACH(it,r) iq_add(p,*it,rn(ev(sub(f,s.x,*it))));
  iq_upright(p,s,b,c,o);
}
// where the borders of e and h cross: points; eq: the equation in x it comes from
static NOINL vecteur iq_cross(const iqs & s,const iqe & e,const iqe & h,gen & eq){
  vecteur p,r;
  eq=0;
  const bool kx=iq_xonly(e),hx=iq_xonly(h),k=iq_lin(e);
  if (kx && hx) return p;
  if (k || iq_lin(h)){
    const iqe & l=k?e:h,& o=k?h:e;
    const gen f=iq_f(l);
    eq=iq_lin(o)?symb_equal(iq_f(e),iq_f(h)):symb_equal(ev(sub(o.L,s.y,f)),ev(sub(o.R,s.y,f)));
    iq_on(p,s,o,f,l.b,l.c);
    return p;
  }
  if (kx || hx) r=iq_roots(kx?e.c:h.c,s.x);
  else { // two of the second degree in y: y^2 taken out
    const gen b=rats(e.b*h.a,h.b*e.a),c=rats(e.c*h.a,h.c*e.a);
    if (!is_zero(b)){ iq_on(p,s,e,ratq(-c,b),b,c); return p; }
    r=iq_roots(c,s.x);
  }
  EACH(it,r) iq_over(p,s,kx?h:e,*it);
  return p;
}
static NOINL double iq_num(const gen & g){ const gen e=evd(g); return e.type==_DOUBLE_?e._DOUBLE_val:1e40; } // (past 1e30: not defined there)
static NOINL void iq_cut(std::vector<double> & c,const iqs & s,const gen & h){ const vecteur r=iq_roots(h,s.x); EACH(it,r) c.push_back(num(*it)); }
static NOINL void iq_sort(std::vector<double> & c){ // in order, each once
  if (c.empty()) return;
  double * const b=&c[0],* const e=b+c.size(),* n=b;
  for (double * i=b;++i<e;) for (double * j=i;j>b && j[-1]>*j;--j){ const double t=*j; *j=j[-1]; j[-1]=t; }
  for (double * i=b;++i<e;) if (*i-*n>1e-4*(1+std::fabs(*i))) *++n=*i;
  c.resize(n-b+1);
}
// the k-th place tried among the n sorted cuts c: before, on, between..., after (2n+1 of them)
static NOINL double iq_place(const std::vector<double> & c,unsigned k){
  if (c.empty()) return 0;
  if (!k) return c[0]-1-std::fabs(c[0]); // (as far as the numbers are large: 1 beyond 15000 was taken as on it)
  if (k==2*c.size()) return c.back()+1+std::fabs(c.back());
  return k%2?c[k/2]:(c[k/2-1]+c[k/2])/2;
}
static NOINL int iq_sign(const double * p,double y){ // of p[0]y^2+p[1]y+p[2]; 2: not defined
  const double a=p[0]*y*y,b=p[1]*y,z=a+b+p[2];
  if (!(std::fabs(p[0])<1e30 && std::fabs(p[1])<1e30 && std::fabs(p[2])<1e30)) return 2;
  return std::fabs(z)<=2e-5*(std::fabs(a)+std::fabs(b)+std::fabs(p[2]))?0:z>0?1:-1;
}
static NOINL bool iq_holds(int rel,int sg){ return sg==2?false:!sg?rel==0 || rel==2 || rel==4:rel>2?sg>0:rel && sg<0; }
// the column at x: each side's a, b, c there, and where the borders cut it
static NOINL void iq_column(const iqs & s,const gen & x,double w[][3],std::vector<double> & ys){
  for (unsigned i=0;i<s.q.size();++i){
    double * p=w[i];
    p[0]=iq_num(sub(s.q[i].a,s.x,x)); p[1]=iq_num(sub(s.q[i].b,s.x,x)); p[2]=iq_num(sub(s.q[i].c,s.x,x));
    if (iq_sign(p,0)==2) continue;
    if (std::fabs(p[0])>1e-5){
      double d=p[1]*p[1]-4*p[0]*p[2];
      if (std::fabs(d)<1e-5*(p[1]*p[1]+std::fabs(4*p[0]*p[2]))) d=0;
      if (d<0) continue;
      d=std::sqrt(d);
      ys.push_back((-p[1]-d)/(2*p[0])); ys.push_back((-p[1]+d)/(2*p[0]));
    }
    else if (std::fabs(p[1])>1e-5) ys.push_back(-p[2]/p[1]);
  }
}
static NOINL unsigned iq_mask(const iqs & s,double w[][3],double y){ // the inequalities that hold there
  unsigned m=0;
  for (unsigned i=0;i<s.q.size();++i) if (iq_holds(s.q[i].rel,iq_sign(w[i],y))) m|=1u<<i;
  return m;
}
// the region reaches p, where the two borders in gh (a bit each) cross: just left or right of it, or there, a place next to one of the two holds
static NOINL bool iq_corner(const iqs & s,const gen & p,unsigned gh){
  const double x=num(p[0]),y=num(p[1]),d=0.03*(1+std::fabs(x));
  double w[IQN][3];
  std::vector<double> ys;
  const unsigned n=s.q.size();
  iq_column(s,x,w,ys);
  for (unsigned i=0;i<n;++i) if (!(gh>>i&1)){ const int g=iq_sign(w[i],y); if (g && !iq_holds(s.q[i].rel,g)) return false; } // (outside a third one)
  for (int k=-1;k<2;++k){
    ys.clear();
    iq_column(s,x+k*d,w,ys);
    iq_sort(ys);
    for (unsigned t=0;t<n;++t) if (gh>>t&1){
      int b=-1; // that border's cut nearest to p
      for (unsigned i=0;i<ys.size();++i) if (!iq_sign(w[t],ys[i]) && (b<0 || std::fabs(ys[i]-y)<std::fabs(ys[b]-y))) b=i;
      if (b<0) continue;
      for (int u=2*b;u<2*b+3;++u) if (iq_mask(s,w,iq_place(ys,u))==(1u<<n)-1) return true;
    }
  }
  return false;
}
static NOINL void iq_solve(iqs & s){
  const unsigned n=s.q.size(),all=(1u<<n)-1;
  std::vector<double> c;
  gen eq;
  vecteur pt; // where two borders cross
  std::vector<unsigned char> at; // which two
  for (unsigned i=0;i<n;++i){
    const iqe & e=s.q[i];
    const bool a=!is_zero(e.a);
    iq_cut(c,s,a?e.a:!is_zero(e.b)?e.b:e.c);
    if (a) iq_cut(c,s,e.b*e.b-4*e.a*e.c);
    iq_cut(c,s,dnm(e.a)*dnm(e.b)*dnm(e.c));
    for (unsigned j=0;j<i;++j){
      const vecteur p=iq_cross(s,s.q[j],e,eq);
      EACH(it,p){ pt.push_back(*it); at.push_back((unsigned char)(1u<<i|1u<<j)); c.push_back(num((*it)[0])); }
    }
  }
  EACH(it,s.tip) for (unsigned i=0;i<s.typed;++i) if (iq_lin(s.q[i])){ // the tip of y=|x|
    const gen f=iq_f(s.q[i]);
    const vecteur ab=lop(f,at_abs),z=iq_roots(*it,s.x);
    bool in=false;
    EACH(k,ab) in=in || is_zero(rn(arg(*k)-*it)) || is_zero(rn(arg(*k)+*it));
    EACH(k,z){ c.push_back(num(*k)); if (in){ vecteur p; iq_add(p,*k,rn(ev(sub(f,s.x,*k)))); if (!p.empty()){ pt.push_back(p[0]); at.push_back((unsigned char)(1u<<i)); } } }
  }
  iq_sort(c);
  s.any=false;
  for (unsigned k=0;k<=2*c.size();++k){
    double w[IQN][3];
    std::vector<double> ys;
    iq_column(s,iq_place(c,k),w,ys);
    iq_sort(ys);
    for (unsigned j=0;j<=2*ys.size();++j){
      const unsigned m=iq_mask(s,w,iq_place(ys,j));
      s.pts.push_back((unsigned char)m);
      if (m==all) s.any=true;
    }
  }
  s.keep=0;
  if (!s.any) return;
  s.keep=all;
  for (unsigned b=all+1;b>>=1;){ // (the last ones go first: y<=x^2 after y<-2)
    const unsigned r=s.keep&~b;
    bool need=false;
    for (unsigned k=0;k<s.pts.size() && !need;++k) need=(s.pts[k]&(r|b))==r;
    if (!need) s.keep=r;
  }
  const unsigned kp=s.keep|(all&~((1u<<s.typed)-1)); // (a root's end counts for a corner)
  s.keep&=(1u<<s.typed)-1;
  for (unsigned k=0;k<at.size();++k) if ((kp&at[k])==at[k] && iq_corner(s,pt[k],at[k]) && !equalposcomp(s.corners,pt[k])) s.corners.push_back(pt[k]);
}
// the inequalities in keep, one after the other: as typed, or for y
static NOINL gen iq_list(const iqs & s,unsigned keep,bool typed){
  gen t;
  bool any=false;
  for (unsigned i=0;i<s.typed;++i) if (keep>>i&1){
    const iqe & e=s.q[i];
    const gen l=typed?iq_line(e.L,e.rel,e.R):iq_text(s,e,e.rel);
    t=any?line3("%0,%1",t,l):l;
    any=true;
  }
  return t;
}
static NOINL gen iq_problem(const gen & g){ // the system as typed; 0: none
  iqs s;
  return iq_read(g,s)<1?gen(0):line3("[%0]",iq_list(s,-1,true));
}
static NOINL gen iq_dec(const gen & g){ // three decimals, no zeros at the end
  char b[56]; // (a float: 39 digits)
  sprintf(b,"%.3f",num(g));
  int n=strlen(b);
  while (n && b[n-1]=='0') --n;
  if (n && b[n-1]=='.') --n;
  b[n]=0;
  return txt(strcmp(b,"-0")?b:"0");
}
static NOINL gen iq_point(const gen & x,const gen & y){ return line3("(%0,%1)",x,y); }
// answer.cc: the points where two curves cross (x^2+y^2=5, x^2-y^2=3), which giac does not work out; 0: not of this kind
gen steps_iq_points(const gen & g,GIAC_CONTEXT){
  ctx_=contextptr;
  iqs s;
  if (iq_read(g,s,true)!=1 || s.q.size()!=2 || !s.tip.empty() || s.q[0].rel || s.q[1].rel) return 0;
  gen * const old=var_,eq;
  var_=&s.x;
  const vecteur p=iq_cross(s,s.q[0],s.q[1],eq);
  var_=old;
  vecteur r;
  EACH(it,p) r.push_back(gen(*it->_VECTptr));
  return r;
}
// steps_app: the answer, its corners in why; 0: no such system
static NOINL gen iq_app(const gen & g,const char ** msg){
  static char why[72];
  iqs s;
  const int k=iq_read(g,s);
  if (!k) return 0;
  if (k<0){ *msg="could not be solved"; return 1; }
  var_=&s.x; // (steps_app puts it back)
  iq_solve(s);
  if (!s.keep){ *msg=s.any?"all points":"no solution"; return 1; }
  std::string t;
  bool wide=false; // (roots: in decimals, all of them)
  EACH(it,s.corners) wide=wide || pr(iq_point((*it)[0],(*it)[1])).size()>14;
  EACH(it,s.corners){
    const gen x=(*it)[0],y=(*it)[1];
    const std::string p=str3("(%0, %1)",wide?iq_dec(x):x,wide?iq_dec(y):y);
    if (t.size()+p.size()>46){ t+=", ..."; break; }
    if (!t.empty()) t+=", ";
    else { t=s.corners.size()>1?"corners ":"corner "; if (wide) t+="\xe2\x89\x88 "; }
    t+=p;
  }
  if (!t.empty()){ strcpy(why,t.c_str()); steps_why=why; }
  return iq_list(s,s.keep,false);
}
static NOINL void iq_test(const iqs & s,const iqe & e){ // a point off the border
  static const signed char T[][2]={{0,0},{0,1},{1,0},{0,-1},{-1,0},{1,1},{2,0},{0,2},{3,1}};
  for (unsigned k=0;k<sizeof(T)/sizeof(*T);++k){
    const gen x=int(T[k][0]),y=int(T[k][1]);
    const double w[3]={iq_num(sub(e.a,s.x,x)),iq_num(sub(e.b,s.x,x)),iq_num(sub(e.c,s.x,x))};
    const int sg=iq_sign(w,T[k][1]);
    if (!sg || sg==2) continue;
    S(R_IQPT,iq_point(s.x,s.y),iq_point(x,y));
    const vecteur a=makevecteur(s.x,s.y),b=makevecteur(line3("(%0)",x),line3("(%0)",y));
    S(iq_holds(e.rel,sg)?R_IQT:R_IQF,iq_line(subst(e.L,a,b,true,CTX),e.rel,subst(e.R,a,b,true,CTX)));
    return;
  }
}
int steps_iq_able(const char * s,GIAC_CONTEXT){ // offered
  ctx_=contextptr;
  iqs q;
  return iq_read(gen(s,contextptr),q)>0;
}
static NOINL bool iq_steps(const gen & input){
  iqs s;
  if (iq_read(input,s)<1) return false;
  gen * const old=var_;
  var_=&s.x;
  iq_solve(s);
  vecteur shown;
  const unsigned n=s.q.size();
  for (unsigned i=0;i<n;++i){
    const iqe & e=s.q[i];
    bool tn=false;
    const gen o=iq_line(e.L,e.rel,e.R),t=iq_text(s,e,e.rel,&tn);
    S(R_IQONE,o);
    if (!(o==t)) S(tn?R_IQTURN:R_IQFOR,t);
    S(e.rel&1?R_IQDASH:R_IQSOLID,iq_text(s,e,0));
    if (e.rel) iq_test(s,e);
  }
  for (unsigned i=0;i<n;++i) for (unsigned j=0;j<i;++j){
    gen eq;
    const vecteur p=iq_cross(s,s.q[j],s.q[i],eq);
    const gen two=line3("%0,%1",iq_text(s,s.q[j],0),iq_text(s,s.q[i],0));
    if (p.empty()){ S(R_IQNEVER,two); if (!is_zero(eq)) S(R_IQNEQ,eq); continue; }
    S(R_IQX,two);
    if (is(eq,at_equal) && dep(eq,s.x)){
      const size_t m=mark();
      ++depth_;
      if (!eq_steps(SYM2(at_solve,eq,s.x))) cut(m);
      --depth_; var_=&s.x; rel_=0;
    }
    EACH(it,p) shown.push_back(*it);
    EACH(it,p) S(iq_corner(s,*it,1u<<i|1u<<j)?R_IQC:R_IQNC,iq_point((*it)[0],(*it)[1]));
  }
  var_=old;
  EACH(it,s.corners) if (!equalposcomp(shown,*it)) S(R_IQC,iq_point((*it)[0],(*it)[1])); // (the tip of y=|x|)
  if (!s.keep){ S(R_IQNONE,txt("none")); return true; }
  for (unsigned i=0;i<s.typed;++i) if (!(s.keep>>i&1)) S(R_IQRED,iq_text(s,s.q[i],s.q[i].rel));
  S(R_IQRES,iq_list(s,s.keep,false));
  return true;
}
