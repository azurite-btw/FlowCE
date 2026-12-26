// steps_iq.inc - included by steps.cc: systems of inequalities in two letters, solve([y<-2,x^2-y>=0],[x,y]). Each side is
// a*y^2+b*y+c, a b c rational in x. The plane is cut at every x where the borders' order can change; between two cuts one
// column tells all: a point between and on every two borders, and which inequalities hold there. From that: no solution,
// the inequalities not needed, the corners.
struct iqe { gen L,R,a,b,c; int rel; }; // L rel R (relop; 0: =), L-R=a*y^2+b*y+c
enum { IQN=6 };
struct iqs { gen x,y; std::vector<iqe> q; std::vector<unsigned char> pts; unsigned keep; vecteur corners; }; // pts: the inequalities that hold at each point tried
static NOINL bool iq_lin(const iqe & e){ return is_zero(e.a) && !is_zero(e.b); }
static NOINL bool iq_xonly(const iqe & e){ return is_zero(e.a) && is_zero(e.b); }
// 0: no system of inequalities, 1: read, -1: not of a kind solved here
static NOINL int iq_read(const gen & input,iqs & s,bool eqs=false){ // (eqs: equations alone too)
  if (!is(input,at_solve) || arg(input).type!=_VECT || arg(input)._VECTptr->size()!=2) return 0;
  const gen & l=arg(input,0),& u=arg(input,1);
  if (u.type!=_VECT || u._VECTptr->size()<2 || u[0].type!=_IDNT || u[1].type!=_IDNT) return 0;
  const vecteur t=l.type==_VECT || is(l,at_and)?*(l.type==_VECT?l:arg(l))._VECTptr:vecteur(1,l);
  vecteur v;
  EACH(it,t){ if (is(*it,at_and) && arg(*it).type==_VECT) EACH(j,*arg(*it)._VECTptr) v.push_back(*j); else v.push_back(*it); } // (0<x<3: two)
  bool any=eqs;
  EACH(it,v){ if (!rel_of(*it) && !is(*it,at_equal)) return any?-1:0; any=any || rel_of(*it); }
  if (!any) return 0;
  if (v.size()>IQN || u._VECTptr->size()>2) return -1;
  s.x=u[0]; s.y=u[1];
  EACH(it,v){
    iqe e;
    e.rel=rel_of(*it); e.L=ev(arg(*it,0)); e.R=ev(arg(*it,1));
    const gen g=ratnormal(e.L-e.R,CTX);
    const vecteur w=lvar(g);
    EACH(k,w) if (!(*k==s.x) && !(*k==s.y)) return -1; // (rational in x and y alone)
    const gen d=ratnormal(ev(symbolic(at_derive,makesequence(g,s.y))),CTX);
    e.a=ratnormal(ev(symbolic(at_derive,makesequence(d,s.y)))/2,CTX);
    if (dep(e.a,s.y)) return -1;
    e.b=ratnormal(d-2*e.a*s.y,CTX); e.c=ratnormal(g-e.a*s.y*s.y-e.b*s.y,CTX);
    if (dep(e.b,s.y) || dep(e.c,s.y)) return -1;
    s.q.push_back(e);
  }
  return 1;
}
static NOINL gen iq_f(const iqe & e){ const gen f=ratnormal(-e.c/e.b,CTX); return positive_first(dep(_denom(f,CTX),X)?f:expand(f,CTX)); } // the border y=f(x)
static NOINL std::string iq_rel(int r){ return r==1?"<":r==2?"<=":r==3?">":r==4?">=":"="; }
// the inequality for y, or for x: y<=x^2; as typed when that takes cases. turned: divided by a negative number
static NOINL std::string iq_text(const iqs & s,const iqe & e,bool * turned=0){
  gen k=0,f,v;
  if (iq_lin(e) && !dep(e.b,s.x)){ k=e.b; f=iq_f(e); v=s.y; }
  else if (iq_xonly(e)){
    gen al,be;
    if (is_linear_wrt(e.c,s.x,al,be,CTX) && !is_zero(al) && !dep(al,s.x)){ k=al; f=ratnormal(-be/al,CTX); v=s.x; }
  }
  if (is_zero(k)) return pr(e.L)+iq_rel(e.rel)+pr(e.R);
  const bool n=is_strictly_positive(-k,CTX);
  if (turned) *turned=n && e.rel;
  return pr(v)+iq_rel(n && e.rel?(e.rel>2?e.rel-2:e.rel+2):e.rel)+pr(f);
}
// the real zeros of h in x
static NOINL vecteur iq_roots(const gen & h,const gen & x){
  const gen n=_numer(ratnormal(h,CTX),CTX);
  vecteur r;
  if (!dep(n,x)) return r;
  gen X1=x,* const old=var_;
  var_=&X1;
  r=meet(n,zero);
  const gen d=_degree(makesequence(n,x),CTX);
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
// where the borders of e and h cross: points; eq: the equation in x it comes from
static NOINL vecteur iq_cross(const iqs & s,const iqe & e,const iqe & h,gen & eq){
  vecteur p;
  eq=0;
  if (iq_xonly(e) && iq_xonly(h)) return p;
  if (iq_lin(e) || iq_lin(h)){
    const bool k=iq_lin(e);
    const iqe & l=k?e:h,& o=k?h:e;
    const gen f=iq_f(l);
    eq=iq_lin(o)?symb_equal(iq_f(e),iq_f(h)):symb_equal(ev(subst(o.L,s.y,f,false,CTX)),ev(subst(o.R,s.y,f,false,CTX)));
    const vecteur r=iq_roots(iq_at(o,f),s.x);
    EACH(it,r) iq_add(p,*it,rn(ev(sub(f,s.x,*it))));
    iq_upright(p,s,l.b,l.c,o);
    return p;
  }
  const bool k=iq_xonly(e);
  vecteur r;
  if (k || iq_xonly(h)) r=iq_roots(k?e.c:h.c,s.x);
  else { // two of the second degree in y: y^2 taken out
    const gen b=ratnormal(e.b*h.a-h.b*e.a,CTX),c=ratnormal(e.c*h.a-h.c*e.a,CTX);
    if (!is_zero(b)){
      const gen f=ratnormal(-c/b,CTX);
      r=iq_roots(iq_at(e,f),s.x);
      EACH(it,r) iq_add(p,*it,rn(ev(sub(f,s.x,*it))));
      iq_upright(p,s,b,c,e);
      return p;
    }
    r=iq_roots(c,s.x);
  }
  const iqe & o=k?h:e;
  EACH(it,r) iq_over(p,s,o,*it);
  return p;
}
static NOINL double iq_num(const gen & g){ const gen e=evalf_double(g,1,CTX); return e.type==_DOUBLE_?e._DOUBLE_val:1e40; } // (past 1e30: not defined there)
static NOINL void iq_cut(std::vector<double> & c,const vecteur & r){ EACH(it,r) c.push_back(num(*it)); }
static NOINL void iq_sort(std::vector<double> & c){ // in order, each once
  for (unsigned i=1;i<c.size();++i) for (unsigned j=i;j && c[j-1]>c[j];--j){ const double t=c[j]; c[j]=c[j-1]; c[j-1]=t; }
  unsigned n=0;
  for (unsigned i=0;i<c.size();++i) if (!n || c[i]-c[n-1]>1e-4*(1+std::fabs(c[i]))) c[n++]=c[i];
  while (c.size()>n) c.pop_back();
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
// the region reaches p, where the borders g and h cross: just left or right of it, or there, a place next to one of the two holds
static NOINL bool iq_corner(const iqs & s,const gen & p,int g,int h){
  const double x=num(p[0]),y=num(p[1]),d=0.03*(1+std::fabs(x));
  double w[IQN][3];
  std::vector<double> ys;
  iq_column(s,x,w,ys);
  for (unsigned i=0;i<s.q.size();++i) if (int(i)!=g && int(i)!=h){ const int r=s.q[i].rel; if (!iq_holds(r==1?2:r==3?4:r,iq_sign(w[i],y))) return false; } // (outside a third one)
  for (int k=-1;k<2;++k){
    ys.clear();
    iq_column(s,x+k*d,w,ys);
    iq_sort(ys);
    for (int t=0;t<2;++t){
      const double * const a=w[t?h:g];
      int b=-1; // that border's cut nearest to p
      for (unsigned i=0;i<ys.size();++i) if (!iq_sign(a,ys[i]) && (b<0 || std::fabs(ys[i]-y)<std::fabs(ys[b]-y))) b=i;
      if (b<0) continue;
      for (int u=2*b;u<2*b+3;++u) if (iq_mask(s,w,iq_place(ys,u))==(1u<<s.q.size())-1) return true;
    }
  }
  return false;
}
static NOINL void iq_solve(iqs & s){
  const unsigned n=s.q.size();
  std::vector<double> c;
  gen eq;
  vecteur pt[IQN*IQN];
  for (unsigned i=0;i<n;++i){
    const iqe & e=s.q[i];
    iq_cut(c,iq_roots(!is_zero(e.a)?e.a:!is_zero(e.b)?e.b:e.c,s.x));
    if (!is_zero(e.a)) iq_cut(c,iq_roots(e.b*e.b-4*e.a*e.c,s.x));
    iq_cut(c,iq_roots(_denom(e.a,CTX)*_denom(e.b,CTX)*_denom(e.c,CTX),s.x));
    for (unsigned j=0;j<i;++j){ pt[i*IQN+j]=iq_cross(s,s.q[j],e,eq); EACH(it,pt[i*IQN+j]) c.push_back(num((*it)[0])); }
  }
  iq_sort(c);
  for (unsigned k=0;k<=2*c.size();++k){
    const gen x=iq_place(c,k);
    double w[IQN][3];
    std::vector<double> ys;
    iq_column(s,x,w,ys);
    iq_sort(ys);
    for (unsigned j=0;j<=2*ys.size();++j){
      const double y=iq_place(ys,j);
      s.pts.push_back((unsigned char)iq_mask(s,w,y));
    }
  }
  const unsigned all=(1u<<n)-1;
  bool any=false;
  for (unsigned k=0;k<s.pts.size();++k) any=any || s.pts[k]==all;
  s.keep=0;
  if (!any) return;
  s.keep=all;
  for (unsigned i=n;i--;){ // (the last ones go first: y<=x^2 after y<-2)
    const unsigned r=s.keep&~(1u<<i);
    bool need=false;
    for (unsigned k=0;k<s.pts.size() && !need;++k) need=(s.pts[k]&r)==r && !(s.pts[k]>>i&1);
    if (!need) s.keep=r;
  }
  for (unsigned i=0;i<n;++i) for (unsigned j=0;j<i;++j) if ((s.keep>>i&1) && (s.keep>>j&1))
    EACH(it,pt[i*IQN+j]) if (iq_corner(s,*it,i,j) && !equalposcomp(s.corners,*it)) s.corners.push_back(*it);
}
static NOINL gen iq_problem(const gen & g){ // the system as typed; 0: none
  iqs s;
  if (iq_read(g,s)<1) return 0;
  std::string t="[";
  for (unsigned i=0;i<s.q.size();++i) t+=(i?",":"")+pr(s.q[i].L)+iq_rel(s.q[i].rel)+pr(s.q[i].R);
  return txt(t+"]");
}
static NOINL std::string iq_dec(const gen & g){ // three decimals, no zeros at the end
  char b[56]; // (a float: 39 digits)
  sprintf(b,"%.3f",num(g));
  int n=strlen(b);
  while (n && b[n-1]=='0') --n;
  if (n && b[n-1]=='.') --n;
  b[n]=0;
  return strcmp(b,"-0")?b:"0";
}
static NOINL std::string iq_point(const gen & p){ return "("+pr(p[0])+","+pr(p[1])+")"; }
static NOINL gen iq_answer(const iqs & s){
  std::string t;
  for (unsigned i=0;i<s.q.size();++i) if (s.keep>>i&1){ if (!t.empty()) t+=","; t+=iq_text(s,s.q[i]); }
  return txt(t);
}
// answer.cc: the points where two curves cross (x^2+y^2=5, x^2-y^2=3), which giac does not work out; 0: not of this kind
gen steps_iq_points(const gen & g,GIAC_CONTEXT){
  ctx_=contextptr;
  iqs s;
  if (iq_read(g,s,true)!=1 || s.q.size()!=2 || s.q[0].rel || s.q[1].rel) return 0;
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
  if (!s.keep){ bool any=false; for (unsigned i=0;i<s.pts.size();++i) any=any || s.pts[i]==(1u<<s.q.size())-1; *msg=any?"all points":"no solution"; return 1; }
  std::string t;
  bool wide=false; // (roots: in decimals, all of them)
  EACH(it,s.corners) wide=wide || iq_point(*it).size()>14;
  EACH(it,s.corners){
    std::string p=iq_point(*it);
    p.insert(p.find(',')+1," ");
    if (wide)p="("+iq_dec((*it)[0])+", "+iq_dec((*it)[1])+")";
    if (t.size()+p.size()>46){ t+=", ..."; break; } if (t.empty()){ t=s.corners.size()>1?"corners ":"corner "; if (wide) t+="\xe2\x89\x88 "; } else t+=", "; t+=p; }
  if (!t.empty()){ strcpy(why,t.c_str()); steps_why=why; }
  return iq_answer(s);
}
static NOINL void iq_test(const iqs & s,const iqe & e){ // a point off the border
  static const signed char T[][2]={{0,0},{0,1},{1,0},{0,-1},{-1,0},{1,1},{2,0},{0,2},{3,1}};
  for (unsigned k=0;k<sizeof(T)/sizeof(*T);++k){
    const gen x=int(T[k][0]),y=int(T[k][1]);
    const double w[3]={iq_num(sub(e.a,s.x,x)),iq_num(sub(e.b,s.x,x)),iq_num(sub(e.c,s.x,x))};
    const int sg=iq_sign(w,T[k][1]);
    if (!sg || sg==2) continue;
    S(R_IQPT,line3("(%0,%1)",s.x,s.y),line3("(%0,%1)",x,y));
    const vecteur a=makevecteur(s.x,s.y),b=makevecteur(txt("("+pr(x)+")"),txt("("+pr(y)+")"));
    S(iq_holds(e.rel,sg)?R_IQT:R_IQF,txt(pr(subst(e.L,a,b,true,CTX))+iq_rel(e.rel)+pr(subst(e.R,a,b,true,CTX))));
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
  const unsigned n=s.q.size();
  for (unsigned i=0;i<n;++i){
    const iqe & e=s.q[i];
    bool tn=false;
    const std::string o=pr(e.L)+iq_rel(e.rel)+pr(e.R),t=iq_text(s,e,&tn);
    S(R_IQONE,txt(o));
    if (o!=t) S(tn?R_IQTURN:R_IQFOR,txt(t));
    iqe b=e; b.rel=0;
    S(e.rel==1 || e.rel==3?R_IQDASH:R_IQSOLID,txt(iq_text(s,b)));
    if (e.rel) iq_test(s,e);
  }
  for (unsigned i=0;i<n;++i) for (unsigned j=0;j<i;++j){
    gen eq;
    const vecteur p=iq_cross(s,s.q[j],s.q[i],eq);
    iqe a=s.q[j],b=s.q[i]; a.rel=b.rel=0;
    const gen two=txt(iq_text(s,a)+","+iq_text(s,b));
    if (p.empty()){ S(R_IQNEVER,two); if (!is_zero(eq)) S(R_IQNEQ,eq); continue; }
    S(R_IQX,two);
    if (is(eq,at_equal) && dep(eq,s.x)){
      const size_t m=mark();
      ++depth_;
      if (!eq_steps(symbolic(at_solve,makesequence(eq,s.x)))) cut(m);
      --depth_; var_=&s.x; rel_=0;
    }
    EACH(it,p) S(iq_corner(s,*it,i,j)?R_IQC:R_IQNC,txt(iq_point(*it)));
  }
  var_=old;
  if (!s.keep){ S(R_IQNONE,txt("none")); return true; }
  for (unsigned i=0;i<n;++i) if (!(s.keep>>i&1)) S(R_IQRED,txt(iq_text(s,s.q[i])));
  S(R_IQRES,iq_answer(s));
  return true;
}
