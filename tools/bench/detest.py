#!/usr/bin/env python3
"""detest.py [seed]: differential equations against their solutions, on the PC (seconds): 240 random ones of six kinds
(second order with a right side, with and without values; Bernoulli; exact; y'=f(y/x); a factor), each answer put into its
equation with numbers for C1 and C2. Prints the wrong ones, those without an answer and those without steps."""
import random,re,subprocess,sys,os
from math import *
seed=int(sys.argv[1]) if len(sys.argv)>1 else 1
R=random.Random(seed); HG='host/bin/hostgiac-worktree'
nz=lambda a,b:R.choice([k for k in range(a,b+1) if k])
def second():
    r,s=nz(-3,3),nz(-3,3)
    b,c=R.choice([(-(r+s),r*s),(-2*r,r*r),(0,s*s),(-2*r,r*r+s*s),(r,0)])
    g=R.choice([f"{nz(-3,3)}*x+{nz(-3,3)}",f"x/{abs(nz(-3,3))}+1/{abs(s)+1}","1/2",f"{nz(-3,3)}*x^2",f"{nz(-3,3)}*e^({R.choice([r,s,nz(-3,3)])}*x)",f"{nz(-3,3)}*cos({abs(s)}*x)",f"sin({abs(r)}*x)",
      f"x*e^({r}*x)",f"x*sin({abs(s)}*x)",f"e^({r}*x)*cos({abs(s)}*x)",f"x+e^({s}*x)",f"{nz(2,5)}",f"1/cos({abs(s)}*x)",f"tan({abs(s)}*x)",f"1/sin({abs(s)}*x)",f"cos({abs(s)}*x)^2",f"e^({r}*x)/x",f"e^({r}*x)/(x^2+1)",f"e^({r}*x)*ln(x)"])
    q=f"y''+({b})*y'+({c})*y={g}"
    if R.random()<.4:
        A,B=R.randint(-3,3),R.randint(-3,3)
        return f"desolve([{q},y(0)={A},y'(0)={B}],x,y)",2,lambda x,y,p,s2:s2+b*p+c*y-ev(g,x),(A,B)
    return f"desolve({q},x,y)",2,lambda x,y,p,s2:s2+b*p+c*y-ev(g,x),None
def first(q,F): return f"desolve({q},x,y)",1,F,None
def bern():
    P=R.choice([f"{nz(-3,3)}",f"({nz(-3,3)})/x"]); Q=R.choice([f"{nz(-3,3)}","x","x^2","e^x" if '/' not in P else "x"]); n=R.choice([2,3,2,-1])
    return first(f"y'+({P})*y=({Q})*y^({n})",lambda x,y,p:p+ev(P,x)*y-ev(Q,x)*y**n)
def exact():
    a,b,c,d,e=[nz(-3,3) for _ in range(5)]
    M=f"{2*a}*x*y+({b})*y^2+({c})*x^2+({d})"; N=f"({a})*x^2+({2*b})*x*y+({e})*y"
    if R.random()<.3: M=f"({a})*e^x*y+({c})*x"; N=f"({a})*e^x+({e})*y^2"
    return first(f"({M})+({N})*y'=0",lambda x,y,p:ev(M,x,y)+ev(N,x,y)*p)
def homog():
    a,b,c=nz(-3,3),nz(1,3),nz(1,3)
    f=R.choice([f"(({a})*x+{b}*y)/x",f"({b}*x^2+{c}*y^2)/(x*y)",f"(y^2+({a})*x*y)/x^2",f"({b}*x-y)/(x+{c}*y)"])
    return first(f"y'={f}",lambda x,y,p:p-ev(f,x,y))
def factor():
    a,c=nz(1,3),nz(1,3)
    M,N=R.choice([(f"{a}*x*y+{c}*y^2",f"{a}*x^2/2+{c}*2*x*y/2"),("3*x*y+y^2","x^2+x*y"),("y","2*x-y*e^y"),(f"{c}*y^2+{a}","x*y")])
    return first(f"({M})+({N})*y'=0",lambda x,y,p:ev(M,x,y)+ev(N,x,y)*p)
sgn=lambda v:(v>0)-(v<0)
def ev(t,x,y=0.,**k):
    t=re.sub(r'(?<![a-z])e\^\(',r'exp(',t.replace(' ','')); t=re.sub(r'(?<![a-z])e\^([xy])',r'exp(\1)',t).replace('^','**')
    t=re.sub(r'\bC1\b','c1',re.sub(r'\bC2\b','c2',t))
    return eval(t,dict(globals(),x=x,y=y,ln=log,abs=abs,sign=sgn,i=1j,**k))
def split(s):
    o,d,l=[],0,0
    for i,c in enumerate(s):
        d+=c in '([' ; d-=c in ')]'
        if c==',' and not d: o.append(s[l:i]); l=i+1
    return o+[s[l:]]
def check(ans,kind,F,ic):
    n=0
    for part in split(ans):
        part=part.strip(); imp='=' in part and not part.startswith('y=')
        if part.startswith('y='): part=part[2:]
        for c1,c2 in ((.7,.4),(-1.3,.9),(5.,-2.),(200.,1.),(-200.,1.)):
            for x in (.37,.81,1.43,2.2):
                h=1e-4
                try:
                    if imp:
                        l,r=part.split('=')
                        G=lambda x,y:ev(l,x,y,c1=0,c2=0)-ev(r,x,y,c1=0,c2=0)
                        y=c1; gx=(G(x+h,y)-G(x-h,y))/2/h; gy=(G(x,y+h)-G(x,y-h))/2/h
                        if abs(gy)<1e-3: continue
                        v=F(x,y,-gx/gy); sc=1+abs(gx/gy)+abs(y)
                    else:
                        f=lambda x:ev(part,x,c1=c1,c2=c2)
                        y,a,b=f(x),f(x+h),f(x-h); p=(a-b)/2/h; s=(a-2*y+b)/h/h
                        if isinstance(y,complex) or abs(y)>1e4 or abs(p)>1e4: continue
                        v=F(x,y,p,s) if kind==2 else F(x,y,p); sc=1+abs(y)+abs(p)+abs(s)
                except (ValueError,ZeroDivisionError,OverflowError): continue
                if abs(v)>2e-4*sc**(3 if kind==1 else 1): return 'WRONG at x=%g: %g'%(x,v)
                n+=1
        if ic:
            f=lambda x:ev(part,x)
            if abs(f(0)-ic[0])>1e-6 or abs((f(1e-4)-f(-1e-4))/2e-4-ic[1])>1e-4: return 'WRONG values'
    return '' if n else 'nothing to check'
P=[k() for k in (second,second,second,bern,exact,homog,homog,factor)*30]
def run(chunk):
    out=[]
    for q,*r in chunk:
        try: t=subprocess.run([HG,'-S','-e',q],capture_output=True,text=True,timeout=20).stdout
        except subprocess.TimeoutExpired: out.append((q,'','TIMEOUT')); continue
        a=re.findall(r'FlowCE answer: (.*)',t); a=a[-1] if a else '?'
        try: w='no answer' if 'could not' in a or 'integrate' in a or a=='?' else check(a,*r)
        except Exception as e: w='unread: %r'%e
        out.append((q,a,w+('' if '[ok' in t.split('\n')[0] else ' NO STEPS')))
    return out
from concurrent.futures import ThreadPoolExecutor
with ThreadPoolExecutor(6) as ex: res=sum(ex.map(run,[P[i::6] for i in range(6)]),[])
odd=re.compile(r'1/cos|1/sin|tan|/x,|/x\b|x\^2\+1|ln')
bad=[r for r in res if r[2] and not (r[2].startswith('no answer') and "y''" in r[0] and odd.search(r[0]))] # (those with no closed form)
for q,a,w in bad: print(f'{w}: {q}\n      {a[:180]}')
print(f"{len(res)} equations, {len(bad)} to look at, {sum(1 for r in res if r[2])-len(bad)} without a closed form")
