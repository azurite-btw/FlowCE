"""workput.py: the numbers put in in analyze's work (f'(2)=3*(2-1)*(2+1)=9): each side worked out in floats (PC build, ~20 s)"""
import subprocess,re,os,math
from concurrent.futures import ThreadPoolExecutor
H=os.path.expanduser('~/Projects/flowce-bench/host/bin/hostgiac-worktree')
src=open(os.path.expanduser('~/Projects/flowce-bench/worksigns.py')).read(); import random; ns={'random':random}
exec(src[src.index('random.seed(5)'):src.index('def go(j)')],ns)
E=dict(exp=math.exp,sqrt=math.sqrt,ln=math.log,atan=math.atan,sin=math.sin,cos=math.cos,tan=math.tan,pi=math.pi,abs=abs,sign=lambda a:(a>0)-(a<0),surd=lambda a,b:math.copysign(abs(a)**(1/b),a))
def go(j):
    f,w=j; r=subprocess.run([H,'-A','-e',f],env=dict(os.environ,WORK=w),capture_output=True,text=True,timeout=60); return f,w,r.returncode,r.stdout
n=bad=0
with ThreadPoolExecutor(6) as p:
    for f,w,rc,o in p.map(go,[(f,w) for f in ns['B'] for w in('Slope','Concavity','Extrema')]):
        if rc: print('CRASH',f,w); bad+=1
        for l in re.findall(r"^    (f'*\([^=]*\)=.*(?:=|≈).*)$",o,re.M):
            q=re.split('=|≈',l)
            if len(q)<3: continue
            n+=1
            try:
                a,b=[eval(s.replace('^','**'),E) for s in q[1:3]]
                if isinstance(a,complex) or abs(a-b)>6e-3*max(abs(b),1e-9)+1e-9: print('BAD',f,l,a); bad+=1
            except Exception as e: print('?',f,l,e); bad+=1
print(n,'lines',bad,'bad')
