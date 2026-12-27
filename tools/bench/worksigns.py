"""worksigns.py: analyze's work for the slope and concavity on 120 functions: each test point in its interval, its sign, f' there against
differences of f (PC build, ~20 s). x^(1/3) is reported wrongly: Python's root of -1 is complex"""
import subprocess,re,sys,random
from concurrent.futures import ThreadPoolExecutor
import os; H=os.path.expanduser('~/Projects/flowce-bench/host/bin/hostgiac-worktree')
random.seed(5)
B=['x^3-3x','x^4-8x^2+3','1/(x^2-1)','x/(x^2+1)','ln(x)','x*ln(x)','sqrt(x)','sqrt(x^2-1)','exp(-x^2)','atan(x)','sin(x)','cos(2x)','tan(x)','x+1/x','x^2*exp(-x)','abs(x^2-4)','x^(1/3)','sin(x)+cos(x)','x-sin(x)','x*cos(x)','ln(x^2+1)','(x^2+3)/(x-1)','x^5-5x','exp(x)/x','2^x-x','1/x','sqrt(9-x^2)','sin(x)^2','t^3-t','x^6-3x^2']
for _ in range(90):
    a,b,c,d=[random.randint(-6,6) for _ in range(4)]
    B.append(random.choice(['%d*x^3+%d*x^2+%d*x+%d','(%d*x+%d)/(x^2+%d*x+%d)','(x^2+%d*x+%d)*exp(%d*x)+%d','%d*x^4+%d*x^2+%d*x+%d'])%(a,b,c,d))
def go(j):
    f,w=j
    r=subprocess.run([H,'-A','-e',f],env=dict(os.environ,WORK=w),capture_output=True,text=True,timeout=60)
    return f,w,r.returncode,r.stdout
import collections
bad=0; rows=0
def val(s): 
    try: return float(s.replace('E','e'))
    except: return None
with ThreadPoolExecutor(6) as p:
    for f,w,rc,o in p.map(go,[(f,w) for f in B for w in('Slope','Concavity','Extrema')]):
        if rc: print('CRASH',f,w); bad+=1
        T=re.findall(r'^    (.*)\t(.*)\t(.*)\t~(.*)$',o,re.M) if w!='Extrema' else []
        for iv,t,y,v in T:
            rows+=1; y=val(y)
            up=v in('increasing','concave up')
            if y is None or (y>0)!=up or (y<0)!=(v in('decreasing','concave down')): print('SIGN',f,w,iv,t,y,v); bad+=1
            # t inside iv, f'(t) by differences
            e=lambda s:eval(re.sub(r'(\d+(?:\.\d+)?)(?=[a-z(])',r'\1*',s).replace('^','**'),{'pi':3.141592653589793,'exp':__import__('math').exp,'sqrt':__import__('math').sqrt,'ln':__import__('math').log,'atan':__import__('math').atan,'acos':__import__('math').acos,'LambertW':None,'oo':1e99})
            try:
                a,b=[e(q) for q in iv[1:-1].split(',')]
                if not a<float(t)<b: print('OUT',f,w,iv,t); bad+=1
            except Exception as x: pass
            if w=='Slope':
                import math
                try:
                    F=lambda X:eval(re.sub(r'(\d)(?=[a-z(])',r'\1*',f).replace('^','**'),{'x':X,'t':X,**{k:getattr(math,k) for k in('exp','sqrt','sin','cos','tan','atan')},'ln':math.log,'abs':abs})
                    h=1e-5; q=(F(float(t)+h)-F(float(t)-h))/(2*h)
                    if abs(q-y)>0.02*max(abs(q),1e-3)+1e-4: print('VALUE',f,iv,t,y,q); bad+=1
                except Exception as x: pass
print(len(B),'functions',rows,'rows',bad,'bad')
