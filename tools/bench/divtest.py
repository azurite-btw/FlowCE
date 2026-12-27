#!/usr/bin/env python3
# divtest.py [seed]: the remainder F4 shows for 300 random divisions of polynomials against
# exact long division, and "Divide" (iquorem) of 500 pairs of whole numbers and "Bezout" (egcd) of 300 (PC build, seconds)
import random,subprocess,re,sys,tempfile
from fractions import Fraction as Q
random.seed(int(sys.argv[1]) if len(sys.argv)>1 else 5)
H='host/bin/hostgiac-worktree'
def poly(d): c=[random.randint(-9,9) for _ in range(d+1)]; c[-1]=c[-1] or 3; return c
T=lambda c:'+'.join(f'({a})*x^{i}' if i else f'({a})' for i,a in enumerate(c))
P=[(poly(random.randint(1,6)),poly(random.randint(1,3))) for _ in range(300)]
def rem(a,b):
    a=[Q(v) for v in a]
    while len(a)>=len(b):
        t=a[-1]/b[-1]
        for i,v in enumerate(b): a[len(a)-len(b)+i]-=t*v
        a.pop()
    return a
def run(lines,*o):
    with tempfile.NamedTemporaryFile('w',dir='tmp') as f:
        f.write('\n'.join(lines)+'\n'); f.flush()
        out=subprocess.run([H,'-p','-k',*o,'-f',f.name],capture_output=True,text=True).stdout
    return [x.split(' -> ',1)[1] for x in out.splitlines() if ' -> ' in x]
def same(s,e):
    s=re.sub(r'(?<!\*\*)\b(\d+)\b',r'Q(\1)',s.replace('^','**'))
    return all(eval(s,{'Q':Q,'x':Q(x)})==sum(c*Q(x)**i for i,c in enumerate(e)) for x in (2,3,5,7))
F=run([f'({T(a)})/({T(b)})' for a,b in P],'-F')
assert len(F)==len(P)
n=bad=0
for (a,b),f in zip(P,F):
    m=re.search(r'\| remainder: (.*?) @',f)
    n+=bool(m)
    if m and not same(m[1],rem(a,b)): bad+=1; print('WRONG',T(a),'/',T(b),m[1])
print(f'{n} with a remainder shown, {bad} wrong')
first=bad>0 or n<200
# "Divide" (iquorem) of whole numbers, any signs and sizes: a=bq+r with 0<=r<|b|
Z=[(random.choice([-1,1])*random.randint(0,10**random.randint(1,30)),random.choice([-1,1])*random.randint(1,10**random.randint(1,12))) for _ in range(500)]
bad=0
for (a,b),t in zip(Z,run([f'iquorem({a},{b})' for a,b in Z],)):
    r=a%abs(b); q=(a-r)//b; w=f'{a}={b if b>0 else f"({b})"}*{q if q>=0 else f"({q})"}'+(f'+{r}' if r else '')
    if t!=w: bad+=1; print('BAD',a,b,t,'| right:',w)
print('Divide:',len(Z),'pairs, wrong:',bad)
first=first or bad>0
# "Bezout" (egcd): au+bv=c, whole numbers and polynomials in x or t, solved where the gcd divides c, the gcd without a c
from math import gcd
def pg(a,b): # the gcd of two polynomials, coefficients highest first
    while b:
        a=list(a)
        while len(a)>=len(b):
            q=F_(a[0])/b[0]
            for i in range(len(b)): a[i]-=q*b[i]
            a.pop(0)
        while a and not a[0]: a.pop(0)
        a,b=b,a
    return a
from fractions import Fraction as F_
def pt(p,v): return '+'.join(f'({c})*{v}^{len(p)-1-i}' for i,c in enumerate(p))
def pm(a,b):
    r=[0]*(len(a)+len(b)-1)
    for i,x in enumerate(a):
        for j,y in enumerate(b): r[i+j]+=x*y
    return r
B=[]
for _ in range(300):
    if random.random()<.5:
        a,b=[random.choice([-1,1])*random.randint(1,10**random.randint(1,9)) for _ in 'ab']; c=random.choice([None,random.randint(-999,999)]); g=gcd(a,b)
        B.append((f'egcd({a},{b}'+(f',{c})' if c is not None else ')'),c is None or c%g==0,None if c is not None else g,'x'))
    else:
        rp=lambda n:[random.choice([-2,-1,1,2,3])]+[random.randint(-4,4) for _ in range(n)]
        v=random.choice('xt'); h=rp(random.randint(0,1)); a,b=pm(rp(random.randint(1,2)),h),pm(rp(random.randint(1,2)),h); c=random.choice([None,h,rp(1)]); d=pg(a,b)
        B.append((f'egcd({pt(a,v)},{pt(b,v)}'+(f',{pt(c,v)})' if c else ')'),c is None or len(pg(d,c))==len(d),len(d) if c is None else None,v))
bad=0
def ev(t,v,x): return eval(re.sub(r'(?<![\w)])(\d+)',r'F_(\1)',t.replace('^','**')).replace('**F_(','**('),{'F_':F_,v:F_(x)})
for (q,ok,g,v),t in zip(B,run([b[0] for b in B])):
    try:
        if not ok: r=t.startswith('no solution')
        else:
            l,m=t.split('='); r=all(ev(l,v,x)==ev(m,v,x) for x in (2,-3,F_(1,2)))
            A=q[5:-1].split(','); r=r and all(ev(l,v,x)==ev(A[2],v,x) for x in (2,5)) if len(A)>2 else r and (ev(m,v,1)==g if not re.search('[xt]',q) else max([int(e) for e in re.findall(r'\^(\d+)',m)]+[int(v in m)])+1==g)
    except Exception as e: r=False; t+=f'  {e!r}'
    if not r: bad+=1; print('BAD',q,'->',t)
print('Bezout:',len(B),'problems, wrong:',bad)
sys.exit(first or bad>0)
