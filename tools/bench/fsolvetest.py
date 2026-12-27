"""fsolvetest.py [seed]: fsolve(p=0,x) for 400 random polynomials with known real roots (repeated ones, fractions, decimals, a factor without
real roots), and in e^x or ln(x): each root once, in order, to 5 digits; and 200 equations between bounds, some curves only touching the axis; and 200 with roots at the
edge of the domain or on a bound, and edges that are none (PC, seconds)"""
import os,random,re,subprocess,sys
from fractions import Fraction as F
R=random.Random(int(sys.argv[1]) if len(sys.argv)>1 else 1); H=os.path.expanduser('~/Projects/flowce-bench')
import math
def mul(a,b):
    r=[F(0)]*(len(a)+len(b)-1)
    for i,x in enumerate(a):
        for j,y in enumerate(b): r[i+j]+=x*y
    return r
def text(p,v):
    dec=R.random()<.2 and all((c*1000).denominator==1 for c in p); s=''
    for i,c in enumerate(p):
        n=len(p)-1-i
        if not c: continue
        a=abs(c); k=('%.10g'%float(a)) if dec else str(a) if a.denominator==1 else f'({a})'
        s+=('-' if c<0 else '+')+(k if not n else ('' if a==1 else k+'*')+(v if n==1 else f'{v}^{n}'))
    return s.lstrip('+')
J=[]
while len(J)<400:
    roots=set(); p=[F(R.choice([1,1,2,-1]))]
    for _ in range(R.randint(0,3)):
        r=F(R.randint(-8,8),R.choice([1,1,1,2,4,5])); m=R.choice([1,1,1,2,3])
        if r in roots or len(p)+m>7 or any(abs(r-q)<F(1,4) for q in roots): continue
        roots.add(r)
        for _ in range(m): p=mul(p,[F(1),-r])
    if len(p)<5 and R.random()<.4 or len(p)<2:
        b=R.randint(-3,3); p=mul(p,[F(1),F(b),F(b*b//4+R.randint(1,4))])
    k=R.choice('ppppl'); v={'p':'x','l':'ln(x)'}[k]
    J.append((f'fsolve({text(p,v)}=0,x)',sorted(float(r) if k=='p' else math.exp(r) for r in roots)))
f=f'{H}/tmp/fsolvetest-{os.getpid()}.txt'; open(f,'w').write('\n'.join(q for q,_ in J)+'\n')
O=[l for l in subprocess.run([f'{H}/host/bin/hostgiac-worktree','-p','-k','-f',f],capture_output=True,text=True).stdout.split('\n') if ' -> ' in l]; os.remove(f)
assert len(O)==len(J); bad=0
for (q,w),l in zip(J,O):
    a=l.split(' -> ',1)[1]; g=[] if a=='no real solution' else [float(z) for z in re.findall(r'x=(-?[\d.]+(?:e-?\d+)?)',a)] or None
    if g is None or len(g)!=len(w) or any(abs(x-y)>2e-5*max(1,abs(y)) for x,y in zip(g,w)): bad+=1; print('BAD',l,'| right:',['%.6g'%x for x in w])
print(len(J),'equations, wrong:',bad)
# roots between bounds, from a function with known zeros, some only touched: x=a..b and x,a,b
J=[]
while len(J)<200:
    a=R.randint(-6,3); b=a+R.randint(2,12); k=R.choice([1,1,2]); c=R.choice([-3,-2,-1,1,2,3]); m=R.random()<.5
    f,z=R.choice([(f'cos({k}*x)-1',[2*math.pi*i/k for i in range(-9,10)]),(f'sin({k}*x)',[math.pi*i/k for i in range(-20,21)]),(f'(e^x-{abs(c)})^2',[math.log(abs(c))]),
      (f'sin({k}*x)+1',[(2*i-.5)*math.pi/k for i in range(-9,10)]),(f'(x-({c}))^2*e^x',[c]),(f'abs(x-({c}))*(x^2+1)*e^x',[c]),(f'cos(x)-1.001',[]),(f'(x-({c}))*cos(x)',[c]+[(i+.5)*math.pi for i in range(-9,10)]),(f'(x-({c}))^2*(x+5)',[c,-5])])
    if any(abs(x-a)<.01 or abs(x-b)<.01 for x in z): continue
    J.append((f'fsolve({f}=0,x'+(f',{a},{b})' if m else f'=({a})..({b}))'),sorted(x for x in z if a<x<b)))
open(f:=f'{H}/tmp/fsolvetest-{os.getpid()}.txt','w').write('\n'.join(q for q,_ in J)+'\n')
O=[l for l in subprocess.run([f'{H}/host/bin/hostgiac-worktree','-p','-k','-f',f],capture_output=True,text=True).stdout.split('\n') if ' -> ' in l]; os.remove(f)
assert len(O)==len(J); bad=0
for (q,w),l in zip(J,O):
    a=l.split(' -> ',1)[1]; g=[] if a=='no solution found there' else [float(z) for z in re.findall(r'x=(-?[\d.]+(?:e-?\d+)?)',a)] or None
    if g is None or len(g)!=len(w) or any(abs(x-y)>2e-5*max(1,abs(y)) for x,y in zip(g,w)): bad+=1; print('BAD',l,'| right:',['%.6g'%x for x in w])
print(len(J),'between bounds, wrong:',bad)
# at the edge of the domain (sqrt, ln, asin), beside it, and on a bound: every root, no other
J=[]; V=lambda r:f'({r})'
while len(J)<200:
    c=F(R.randint(-12,12),R.choice([1,1,2,3,7])); d=c+F(R.randint(1,20),R.choice([1,2,3,10])); n=R.randint(2,30); lo=min(c,-n)-R.randint(1,3); hi=max(d,n)+R.randint(1,3); q=math.sqrt(n); s=R.choice([1,-1]); y=f'(x-{V(c)})' if s>0 else f'({V(c)}-x)'
    f,z,k=R.choice([(f'sqrt{y}',[c],0),(f'sqrt{y}*(x-{V(d)})',[c]+[d]*(s>0),0),(f'{y}^(3/2)*(x^2+1)',[c],0),(f'{y}*ln{y}',[c+s],0),(f'ln{y}',[c+s],0),(f'sqrt{y}+1/{R.choice([10,100])}',[],0),
      (f'sqrt(x^2-{n})',[-q,q],0),(f'sqrt({n}-x^2)*(e^x+1)',[-q,q],0),(f'(x^2-{n})/sqrt(x^2-{n})',[],0),(f'acos(x/{n})',[n],0),(f'asin(x/{n})-pi/2',[n],0),(f'sqrt{y}-1/{n}',[c+s*F(1,n*n)],0),(f'x/sqrt{y}',[0] if s*(0-c)>0 else [],0),
      (f'(x-{V(c)})*e^(x/9)',[c],1),(f'sqrt(x-{V(c)})*(x-{V(d)})',[c,d],1),(f'(x-{V(c)})^2*(x-{V(d)})*e^(x/9)',[c,d],1)])
    a,b=(c,d) if k else (lo,hi)
    if b-a>40: continue
    J.append((f'fsolve({f}=0,x=({a})..({b}))',sorted(z)))
open(f:=f'{H}/tmp/fsolvetest-{os.getpid()}.txt','w').write('\n'.join(q for q,_ in J)+'\n')
O=[l for l in subprocess.run([f'{H}/host/bin/hostgiac-worktree','-p','-k','-f',f],capture_output=True,text=True).stdout.split('\n') if ' -> ' in l]; os.remove(f)
assert len(O)==len(J); bad=0
for (q,w),l in zip(J,O):
    a=l.split(' -> ',1)[1]; g=[] if a=='no solution found there' else [float(z) for z in re.findall(r'x=(-?[\d.]+(?:e-?\d+)?)',a)] or None
    if g is None or len(g)!=len(w) or any(abs(x-y)>2e-5*max(1,abs(y)) for x,y in zip(g,w)): bad+=1; print('BAD',l,'| right:',['%.6g'%x for x in w])
print(len(J),'at an edge or a bound, wrong:',bad)
