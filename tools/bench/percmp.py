"""percmp.py: analyze on 220 shifted sin, cos, tan functions: period, intercepts, critical and inflection points against a scan of its own"""
import subprocess,re,math,random
from concurrent.futures import ThreadPoolExecutor
random.seed(5)
C=['pi/6','pi/4','pi/3','pi/2','1','2','2*pi/3','pi/5','pi']
P=set()
while len(P)<220:
    k=random.choice(['','2','3','1/2*']);k2=random.choice(['','2']);c=random.choice(C);s=random.choice('+-');g=random.choice(['sin','cos','tan'])
    a=f'{g}({k}x{s}{c})'
    P.add(random.choice([a,f'2{a}+1',f'{a}^2',f'1/(3+{a})' if g!='tan' else a,f'{a}+cos({k2}x)' if g!='tan' else a,f'exp({a})' if g!='tan' else a,f'ln(2+{a})' if g!='tan' else a,f'3-{a}']))
P=sorted(P)
def run(x): return subprocess.run(['host/bin/hostgiac-worktree','-A','-e',x],capture_output=True,text=True,timeout=40).stdout
env={k:getattr(math,k) for k in('sin','cos','tan','exp','sqrt','pi','atan','asin','acos')};env['ln']=math.log
def py(s): return re.sub(r'(\d)([a-zA-Z(])',r'\1*\2',s).replace('^','**')
def rd(o,row):
    m=re.search(row+r':  (.*)',o)
    if not m or 'none' in m[1]: return []
    r=[]
    for q in m[1].split('|'):
        if q.startswith('x='): q=q[2:]
        else:
            q=q[1:-1];d=0
            for i,ch in enumerate(q):
                d+=(ch=='(')-(ch==')')
                if ch==',' and d==0: q=q[:i];break
        r.append(eval(py(q),env))
    return r
def one(x):
    try: o=run(x)
    except Exception: return (x,'TIMEOUT')
    m=re.search(r'Periodic, period:  (.*)',o)
    if not m: return (x,'no period')
    T=eval(py(m[1]),env);c=compile(py(x),'f','eval');f=lambda t:eval(c,dict(env,x=t))
    h=1e-3
    F={'x-intercepts':f,'Critical numbers':lambda t:(f(t+h)-f(t-h))/2/h,'Inflection points':lambda t:(f(t+h)-2*f(t)+f(t-h))/h/h}
    for row,g in F.items():
        z=rd(o,row);N=700;off=T*0.00037
        for i in range(N):
            a=off+T*i/N;b=off+T*(i+1)/N
            if b>T-2*h or a<2*h: continue
            ya,yb=g(a),g(b)
            if ya*yb<0 and abs(ya)<50 and abs(yb)<50 and not any(a-.01<=q<=b+.01 for q in z): return (x,row,'missing near',a,z)
        for q in z:
            if q<-1e-6 or q>T+1e-6: return (x,row,'outside',q)
            v=min(abs(g(q+e)) for e in(-1e-4,0,1e-4))
            if v>0.02: return (x,row,'not zero',q,v)
    return None
with ThreadPoolExecutor(5) as e: R=[r for r in e.map(one,P) if r]
print(len(P),'functions; problems',len(R)); [print(r) for r in R[:25]]
