"""invtest.py [seed]: the inverse function (invf) of 300 random functions against the functions: f(g(x)) = x where the
note says the inverse holds, and no "not one-to-one" for one that is; then 120 on an interval, invf(x^2,x>=0), with the
domain said for the inverse (PC, seconds)"""
import random,subprocess,sys,re,math
seed=int(sys.argv[1]) if len(sys.argv)>1 else 1; random.seed(seed); T=f'tmp/invt{seed}.txt'; n=lambda a=1,b=5: random.randint(a,b)
def u(d):
    x='x' if d==0 else '('+u(d-1)+')'
    return random.choice([lambda:f'{n()}*{x}+{n()}',lambda:f'{n()}-{n()}*{x}',lambda:f'{x}^3-{n()}',lambda:f'sqrt({x}+{n()})',lambda:f'exp({x})+{n()}',
        lambda:f'ln({x}+{n()})',lambda:f'({n()}*{x}+{n()})/({x}-{n(6,9)})',lambda:f'1/({x}+{n()})',lambda:f'atan({x})',lambda:f'2^({x})'])()
Q=[u(random.choice((0,1,1,2))) for _ in range(300)]
open(T,'w').write('\n'.join(f'invf({q})' for q in Q)+'\n')
o=subprocess.run(['host/bin/hostgiac-worktree','-p','-k','-f',T],capture_output=True,text=True).stdout
import os; os.remove(T)
A=[l.split(' -> ',1)[1].strip() for l in o.split('\n') if ' -> ' in l]
cb=lambda b,e:(-((-b)**e) if isinstance(b,(int,float)) and b<0 and abs(e-1/3)<1e-9 else b**e)
class P(float):
    def __pow__(s,e): return P(cb(float(s),float(e)))
for k in ('add','sub','mul','truediv'): 
    for r in ('','r'): setattr(P,f'__{r}{k}__',(lambda k,r:lambda s,o:P(getattr(float,f'__{r}{k}__')(float(s),float(o))))(k,r))
P.__neg__=lambda s:P(-float(s))
P.__rpow__=lambda s,b:P(float(b)**float(s))
E={k:(lambda f:lambda x:P(f(x)))(getattr(math,v)) for k,v in dict(sqrt='sqrt',exp='exp',ln='log',atan='atan',tan='tan').items()}|{'pi':math.pi}
ev=lambda s,x: float(eval(s.replace('^','**'),E,{'x':P(x)}))
c=dict(ok=0,none=0,bad=0)
for q,a in zip(Q,A):
    g=a.split('  ~')[0].strip()
    if g.startswith('No'):
        c['bad' if g.startswith('Not') else 'none']+=1; # (every one of them is one-to-one)
        print(q,'|',a); continue
    m=0; bad=0
    for x in (-7.7,-3.3,-1.3,-.4,.15,.7,1.3,2.9,5.5,11):
        try: y=ev(q,x); y2=ev(q,x+1e-4)
        except (ValueError,ZeroDivisionError,OverflowError,TypeError): continue
        if abs(y)>1e6 or (y and abs(y)<1e-6): continue
        if abs(y2-y)<1e-9*(1+abs(y)): continue # (too flat for the numbers)
        try: r=ev(g,y)
        except (ValueError,ZeroDivisionError,OverflowError,TypeError): r=math.nan
        m+=1; bad+=not abs(r-x)<1e-3*(1+abs(x))
    c['bad' if bad else 'ok']+=1
    if bad: print('BAD',q,'|',a,bad,m)
print(len(A),c)
def part(): # f, its interval as text, where it starts, = if that belongs to it, which way it goes, where it ends
    h,k,a=n(-4,4),n(-5,5),random.choice((-3,-2,-1,1,2,3)); lo,cl=h+random.choice((0,0,1,2)),random.choice(('=',''))
    f=random.choice((f'{a}*(x-({h}))^2+({k})',f'({a})*x^2-({2*a*h})*x+({k})',f'1/(x-({h}))^2+({k})',f'(x-({h}))^4+({k})',f'({a})*abs(x-({h}))+({k})',f'exp((x-({h}))^2)+({k})',f'ln((x-({h}))^2+1)'))
    if random.random()<.5: return f,f'x>{cl}{lo}',lo,cl,1,None
    if random.random()<.5: return f,f'x<{cl}{2*h-lo}',2*h-lo,cl,-1,None
    w=n(1,4); return f,f'{lo}<{cl}x<={lo+w}',lo,cl,1,lo+w
W=[part() for _ in range(120)]
open(T,'w').write('\n'.join(f'invf({w[0]},{w[1]})' for w in W)+'\n')
o=subprocess.run(['host/bin/hostgiac-worktree','-p','-k','-f',T],capture_output=True,text=True).stdout; os.remove(T)
A=[l.split(' -> ',1)[1].strip() for l in o.split('\n') if ' -> ' in l]; E['abs']=lambda x:P(abs(x)); c=dict(ok=0,none=0,bad=0)
dom=lambda t,x: eval(t.replace('^','**'),E,{'x':x}) if t else True
for (f,i,e,cl,s,end),a in zip(W,A):
    g,_,d=a.partition('  ~'); d=d.replace('domain:','').strip(); why=''
    if g.startswith(('No','f has')): c['bad' if g[:3]=='Not' else 'none']+=1; print(f,i,'|',a); continue
    top=(end-e) if end is not None else 2.5
    for t in (.04,.2,.45,.7,.95):
        x=e+s*t*top; y=ev(f,x)
        try: r=ev(g,y)
        except Exception: r=math.nan
        if not abs(r-x)<1e-4*(1+abs(x)): why=f'g(f({x}))={r}'
        if not dom(d,y): why=f'{y} not in the domain'
    try: y0=ev(f,e); y1=ev(f,e+s*top*.01)
    except ZeroDivisionError: y0=None
    if y0 is not None and not why and not cl and dom(d,y0): why='the open end is in'
    if y0 is not None and not why and cl and not dom(d,y0+(1e-9 if y1>y0 else -1e-9)): why='the closed end is out'
    if y0 is not None and not why and dom(d,2*y0-y1): why='past the end is in'
    c['bad' if why else 'ok']+=1
    if why: print('BAD',f,i,'|',a,'|',why)
print(len(A),'on an interval',c)
