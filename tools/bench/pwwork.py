#!/usr/bin/env python3
"""pwwork.py [seed] [n]: the work behind Analyze's parts for n random piecewise functions, sums and products of them, and their steps' values,
against the functions themselves (PC, under a minute)"""
import random,re,subprocess,sys,math,os
from concurrent.futures import ThreadPoolExecutor
H=os.path.expanduser('~/Projects/flowce-bench/host/bin/hostgiac-worktree')
random.seed(int(sys.argv[1]) if len(sys.argv)>1 else 1); N=int(sys.argv[2]) if len(sys.argv)>2 else 60
P=['x^2','2*x','4','-x-2','x^2-2*x','1/x','exp(-x)','x^3-3*x','3-x','sqrt(x+5)','-x^2+4','x+1','2*x-1','1/(x^2+1)','ln(x+6)','0','-3','(x-1)^2','1/(x-2)']
E={**{k:getattr(math,k) for k in 'exp sqrt cos sin pi atan'.split()},'ln':math.log,'abs':abs,'oo':math.inf,'e':math.e}
def val(t,x=0):
    try: r=eval(re.sub(r'(\d)(?=[a-z(])',r'\1*',t).replace('^','**'),E,{'x':x}); return None if isinstance(r,complex) else float(r)
    except Exception: return None
def one():
    k=random.choice([1,1,2]); c=sorted(random.sample([-2,-1,0,1,2,3],k)); p=random.sample(P,k+1); le=[random.random()<.5 for _ in c]
    s=','.join(f"x{'<=' if l else '<'}{a},{b}" for a,l,b in zip(c,le,p))+','+p[-1]
    def f(x):
        for a,l,b in zip(c,le,p):
            if x<a or l and x==a: return val(b,x)
        return val(p[-1],x)
    return f'piecewise({s})',f,c
def two(op,f,g): return lambda x:None if f(x) is None or g(x) is None else op(f(x),g(x))
Q=[]
for i in range(N):
    s,f,c=one(); k=i%4
    if k==1: m=random.choice([2,3,-2]); s,f=f'{m}*{s}',two(lambda a,b:a*b,lambda x,m=m:m,f)
    if k==2: s2,f2,c2=one(); s,f,c=f'{s}+{s2}',two(lambda a,b:a+b,f,f2),sorted(set(c+c2))
    if k==3: op=random.choice('+*'); s,f=(f'x+{s}' if op=='+' else f'x*{s}'),two((lambda a,b:a+b) if op=='+' else (lambda a,b:a*b),lambda x:x,f)
    Q.append((s,f,c))
W=['Domain','Intercepts','Joins','Slope','Extrema','Concavity','Asymptotes']
def run(a):
    q,w=a; r=subprocess.run([H,'-S' if w=='steps' else '-A','-e',q[0]],env=dict(os.environ,**({} if w in('','steps') else {'WORK':w})),capture_output=True,text=True,timeout=100); return r.returncode,r.stdout
bad=n=0
def rep(*a):
    global bad; bad+=1; print(*a)
close=lambda a,b,t=2e-2:a is not None and b is not None and abs(a-b)<=t*(1+abs(b))
def cases(t,x):
    a=re.match(r'cases\((.*)\)$',t)
    if not a: return val(t,x)
    d=0; o=['']
    for ch in a[1]:
        d+=(ch=='(')-(ch==')')
        if ch==',' and not d: o.append('')
        else: o[-1]+=ch
    for i in range(0,len(o)-1,2):
        c=re.sub(r'(?<![<>=])=(?!=)','==',o[i+1]).replace('===','==')
        if eval(c,E,{'x':x}): return val(o[i],x)
    return val(o[-1],x) if len(o)&1 else None
jobs=[(q,w) for q in Q for w in ['','steps']+W]
with ThreadPoolExecutor(6) as ex: R=dict(zip([(q[0],w) for q,w in jobs],ex.map(run,jobs)))
for s,f,c in Q:
    rc,base=R[s,'']
    if rc or 'ok' not in base.split('\n')[0]: rep('REPORT',s,rc,base.split('\n')[0][-60:]); continue
    if s[0]!='p' or '+' in s and ')+p' in s:
        rc,o=R[s,'steps']; m=re.search(r'FlowCE answer: (.*?)(?:  ~.*)?$',o,re.M); t=m and m[1]
        for x in [k/4 for k in range(-20,21)]+[7.3]:
            n+=1; a,b=t and cases(t,x),f(x)
            if (a is None)!=(b is None) or b is not None and not close(a,b,1e-6): rep('ONE',s,t,x,a,b); break
        if 'NO STEPS' in o and t and t.startswith('cases'): rep('NOSTEPS',s)
    T={}
    for w in W:
        rc,o=R[s,w]; T[w]=o[len(base):] if o.startswith(base) else '\n'.join(o.split('\n')[len(base.split('\n'))-1:])
        if rc or len(T[w].split('\n'))<3: rep('EMPTY',s,w,rc)
    for t in re.findall(r'So:  f\(0\)=(.*)',T['Intercepts']):
        n+=1
        if not close(val(t),f(0)): rep('F0',s,t,f(0))
    if (f(0) is not None)!=('So:  f(0)' in T['Intercepts']): rep('F0?',s)
    on={round(val(q[2:]),4) for l in re.findall(r'On this piece:  (x=.*)',T['Intercepts']) for q in l.split('|')}
    so={round(val(q[2:]),4) for l in re.findall(r'So:  (.*x.*)',T['Intercepts'].split('The x-intercepts')[-1]) for q in l.split('|') if q[:2]=='x='}
    if on!=so: rep('ZEROS',s,on,so)
    for z in on|so:
        n+=1
        if not any(f(z+e) is not None and abs(f(z+e))<1e-2 for e in(0,1e-4,-1e-4)): rep('ZERO',s,z)
    cur=None
    for l in T['Joins'].split('\n'):
        if m:=re.match(r'  At x = (.*)',l): cur=val(m[1])
        if (m:=re.match(r'    limit\(f\(x\),x,(.*),(-?1)\)=(.*)',l)):
            y=m[3].split('=')[-1]; y=y.replace('~','').strip(); d=int(m[2]); a=f(cur+d*1e-6); n+=1
            if y in('oo','-oo'):
                if a is None or abs(a)<1e3 or (a>0)!=(y=='oo'): rep('JOIN',s,l,a)
            elif 'no values' not in y and not close(val(y),a,1e-3): rep('JOIN',s,l,a)
        if (m:=re.search(r'There:  f\(.*?\)=(.*)',l)):
            n+=1
            if not close(val(m[1]),f(cur)): rep('THERE',s,l,f(cur))
    for w in('Slope','Concavity'):
        for iv,t,y,v in re.findall(r'^    (.*)\t(.*)\t(.*)\t~(.*)$',T[w],re.M):
            t=val(t); h=1e-4; n+=1
            if t is None or any(f(t+e) is None for e in(-h,0,h)): rep('AT',s,w,iv,t); continue
            q=(f(t+h)-f(t-h))/(2*h) if w=='Slope' else (f(t+h)-2*f(t)+f(t-h))/h**2
            if val(y) is None or not close(val(y),q) and abs(val(y)-q)>1e-3: rep('VALUE',s,w,iv,t,y,q)
            if v!=('constant' if abs(q)<1e-6 else ('increasing' if q>0 else 'decreasing') if w=='Slope' else 'concave up' if q>0 else 'concave down'): rep('SIGN',s,w,iv,v,q)
        for a,m1,b in re.findall(r"^    f'+\((.*?)\)=(.*)(?:=|≈)(.*)$",T[w],re.M):
            if 'cases' in m1 or val(a) is None: continue
            n+=1
            if not close(val(m1),val(b),1e-2): rep('PUTIN',s,w,a,m1,b)
    pts=lambda k:sorted(set(round(val(q.split(',')[0][1:]),3) for l in re.findall(k+r':  (.*)',base) for q in l.split('|')))
    for k,name in(('Local max','local max'),('Local min','local min')):
        g=sorted(set(round(val(x),3) for x in re.findall(r'^    x=(\S+)\t.*\t~'+name+'$',T['Extrema'],re.M))); n+=1
        if g!=pts(k): rep('EXTREMA',s,name,g,pts(k))
    for a,m1,b in re.findall(r"^    f\((.*?)\)=(.*)=(.*)$",T['Extrema'],re.M):
        n+=1
        if not close(val(m1),val(b),1e-4) or not close(val(b),f(val(a))): rep('HIGH',s,a,m1,b)
print(N,'functions',n,'checks',bad,'bad')
