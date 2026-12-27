# laptest.py [seed] [n]: Laplace transforms of random piecewise functions, delayed ones, powers t^(k/2) and |sin(bt)|, against the
# integral of f(t)*e^(-st) worked out numerically at two s (PC, seconds).
import math,random,subprocess,sys
R=random.Random(int(sys.argv[1]) if len(sys.argv)>1 else 1); N=int(sys.argv[2]) if len(sys.argv)>2 else 120
def lin(): return R.choice(['%d'%R.randint(1,4),'t','%d*t'%R.randint(2,3),'(t-%d)'%R.randint(1,3),'t^2','e^(-t)','sin(t)','0'])
def one():
    k=R.randrange(5)
    if k==0: a=R.randint(1,3); return 'cases(%s,t<%d,%s,t>=%d)'%(lin(),a,lin(),a),[a]
    if k==1: a=R.randint(1,2); b=a+R.randint(1,2); return 'cases(%s,t<%d,%s,t<%d,%s)'%(lin(),a,lin(),b,lin()),[a,b]
    if k==2: a=R.randint(1,3); return 'Heaviside(t-%d)*%s'%(a,lin()),[a]
    if k==3: return 't^(%d/2)'%R.choice([-1,1,3,5])+R.choice(['','*e^(-t)','*e^(t)']),[]
    b=R.randint(1,3); return 'abs(sin(%s))'%('t' if b==1 else '%d*t'%b),[math.pi*k/b for k in range(1,40)]
P=[one() for _ in range(N)]
def py(s): return s.replace('^','**').replace('e**','E**')
def H(u): return 1. if u>=0 else 0.
def cases(*a):
    for i in range(0,len(a)-1,2):
        if a[i+1]: return a[i]
    return a[-1] if len(a)&1 else 0
def split(s): # cases' pieces are worked out before the condition: fine, all are finite
    return eval('lambda t:'+py(s),dict(E=math.e,sin=math.sin,cos=math.cos,abs=abs,Heaviside=H,cases=cases))
def integral(f,s,cut):
    T=22.; ps=[0.]+[c for c in cut if c<T]+[T]; r=0.
    for a,b in zip(ps,ps[1:]):
        m=max(4,int(400*(b-a)/T)); w0=math.sqrt(b-a) # u=sqrt(t-a): t^(-1/2) is finite then
        g=lambda u:f(a+u*u)*math.exp(-s*(a+u*u))*2*u
        h=w0/m; x=(0.5-math.sqrt(3)/6,0.5+math.sqrt(3)/6)
        r+=sum(g((i+q)*h) for i in range(m) for q in x)*h/2
    return r
B='host/bin/hostgiac-worktree'
o=subprocess.run([B,'-p','-k','-f','/dev/stdin'],input='\n'.join('laplace(%s,t,s)'%p[0] for p in P)+'\n',capture_output=True,text=True).stdout
A=dict(l.split(' -> ',1) for l in o.split('\n') if ' -> ' in l); bad=no=0
for f,cut in P:
    a=A.get('laplace(%s,t,s)'%f,'none').split('  ~')[0]
    try: F=eval('lambda s:'+a.replace('^','**'),dict(exp=math.exp,pi=math.pi,sqrt=math.sqrt,sin=math.sin,cos=math.cos,e=math.e)); F(3.1)
    except Exception: no+=1; print('no answer',f,'|',a[:80]); continue
    g=split(f)
    for s in (2.3,3.7):
        x,y=F(s),integral(g,s,cut)
        if abs(x-y)>2e-4*(abs(y)+.05): bad+=1; print('WRONG',f,'|',a[:90],'|',x,y); break
print(N,'transforms,',bad,'wrong,',no,'without an answer')
