"""anacmp.py <older PC binary>: analyze on 1,000 functions with ln, exp, roots: reports that changed, and x-intercepts checked by a scan of its own.
MISSED is a bug; "FALSE zero" and "undefined at" right beside an edge are the 6 digits shown"""
import subprocess,random,math,re,sys
from concurrent.futures import ThreadPoolExecutor
random.seed(3)
A=['ln(x)','ln(%d-x)','ln(%dx+%d)','ln(-2x-%d)','exp(x)','exp(-x)','exp(%dx)','ln(x)^2','sqrt(x)*ln(x)','x*exp(x)','x*exp(-x)','x*ln(x)','exp(-x^2)','atan(x)','ln(x^2+1)','1/ln(x)','ln(x)/x','ln(x^2-%d)','asin(x)','x^2*ln(x)','exp(1/x)']
B=['x','%dx','x^2','%dx^2','1/x','1/(x-%d)','sqrt(x)','x^3','x/10','100x','1/x^2','0']
f=lambda t: re.sub('%d',lambda m:str(random.randint(1,9)),t)
P=set(l.strip() for l in open('problems/ana.txt') if l.strip())
while len(P)<1000:
    P.add(f(random.choice(A))+random.choice('+-')+f(random.choice(B))+random.choice('+-')+str(random.choice([0,1,2,3,5,10,20,50])))
def run(b,x):
    try: return subprocess.run([b,'-A','-e',x],capture_output=True,text=True,timeout=30).stdout.split('\n',1)[-1]
    except Exception as e: return 'TIMEOUT'
P=sorted(P)
with ThreadPoolExecutor(5) as e: O=list(e.map(lambda x:run(sys.argv[1],x),P)); N=list(e.map(lambda x:run('host/bin/hostgiac-worktree',x),P))
env={k:getattr(math,k) for k in('sqrt','exp','atan','asin','pi')}; env['ln']=math.log
def fn(x):
    s=re.sub(r'(\d)([a-zA-Z(])',r'\1*\2',x).replace('^','**')
    c=compile(s,'f','eval'); e=dict(env)
    def h(t): e['x']=t; return eval(c,e)
    return h
def zer(o,row):
    m=re.search(row+r':  (.*)',o)
    if not m or 'none' in m[1]: return []
    r=[]
    for q in m[1].split('|'):
        q=q.strip('()').rsplit(',',1)[0] if row!='Critical numbers' else q.split('=')[1]
        try: r.append(eval(q.replace('^','**'),env))
        except Exception: r.append(None)
    return r
def bis(g,a,b):
    ya=g(a)
    try:
        for _ in range(50):
            m=(a+b)/2
            if (g(m)<0)==(ya<0): a=m
            else: b=m
        return (a+b)/2 if abs(g(a))<1e-2*(1+abs(ya)) else None
    except Exception: return None
def one(a):
    x,o,n=a; d=0; gain=0; bad=[]
    for _ in 0,:
        if 'TIMEOUT' in (o,n): bad.append((x,'timeout',o=='TIMEOUT',n=='TIMEOUT'))
        if o!=n:
            d+=1
            for row in('x-intercepts','Critical numbers','Inflection points'):
                a,b=zer(o,row),zer(n,row)
                if len(b)<len(a): bad.append((x,row,a,b))
                gain+=len(b)>len(a)
        # ground truth: sign changes of f on a fine two-sided log grid around 0 and integers
        try: g=fn(x)
        except Exception: continue
        if re.search('sin|cos|tan\\(',x.replace('atan','').replace('asin','')): continue
        z=zer(n,'x-intercepts')
        T=sorted({c+s*10**(k/15) for c in [0]+[i/q for q in(1,2) for i in range(-9,10)] for s in(-1,1) for k in range(-60,31)})
        pv=None;cnt=[]
        for t in T:
            try: y=g(t)
            except Exception: pv=None; continue
            if isinstance(y,complex): pv=None; continue
            if pv and pv[1]*y<0 and abs(y)<1e4 and abs(pv[1])<1e4 and True: cnt.append(bis(g,pv[0],t))
            pv=(t,y) if y else pv
        miss=[c for c in cnt if c is not None and not any(q is not None and abs(q-c)<=1e-3*(1+abs(c)) for q in z)] 
        if miss and None not in z: bad.append((x,'MISSED',miss[:4],z))
        for q in z:
            try:
                if q is not None and not any(abs(g(q+e))<1e-2 or g(q-abs(q)*1e-3)*g(q+abs(q)*1e-3)<=0 for e in(0,)): bad.append((x,'FALSE zero',q,g(q)))
            except Exception: bad.append((x,'undefined at',q))
    return d,gain,bad
from multiprocessing import get_context
Pool=get_context("fork").Pool
with Pool(6) as p: R=p.map(one,zip(P,O,N),20)
d=sum(r[0] for r in R); gain=sum(r[1] for r in R); bad=sum((r[2] for r in R),[])
print(len(P),'functions,',d,'differ; rows with more points',gain,'; problems',len(bad))
for b in bad[:45]: print(b)
