"""nltest.py [seed]: systems that are not linear: the steps' solutions against giac's answer, and each of them put into the equations (PC, seconds)"""
import subprocess,re,os,random,sys,math
from concurrent.futures import ThreadPoolExecutor
H=os.path.expanduser('~/Projects/flowce-bench/host/bin/hostgiac-worktree'); random.seed(int(sys.argv[1]) if len(sys.argv)>1 else 1); R=lambda a=5:random.randint(-a,a)
Q=[]
for _ in range(120):
    a,b,c,d,e,f=[R() for _ in range(6)]; r=random.randint(1,25)
    Q.append(random.choice([f'solve([x^2+y^2={r},y={a}*x+{b}],[x,y])',f'solve([x*y={a},x+y={b}],[x,y])',f'solve([y=x^2+{a}*x+{b},y={c}*x+{d}],[x,y])',f'solve([x^2+y^2={r},x^2-y^2={a}],[x,y])',f'solve([y=x^2+{a},y={b}-x^2],[x,y])',
      f'solve([2*x+{a}=2*k*x,2*y+{b}=2*k*y,x^2+y^2={r}],[x,y,k])',f'solve([y=2*k*x,x=2*k*y,x^2+y^2={r}],[x,y,k])',f'solve([{a}=2*k*x,{b}=2*k*y,x^2+y^2={r}],[x,y,k])',f'solve([y=k,x=k,x+y={a}],[x,y,k])',f'solve([y={a}*k,x={b}*k,{a}*x+{b}*y={c}],[x,y,k])',
      f'solve([3*x^2+{a}*y=0,3*y^2+{a}*x=0],[x,y])',f'solve([2*x*y+{a}*x=0,x^2+2*y+{b}=0],[x,y])',f'solve([x^2+{a}*y^2={b},x*y={c}],[x,y])',f'solve([2*x*y=2*k*x,x^2=2*k*y,x^2+y^2={r}],[x,y,k])',f'solve([x^2+x*y={a},y^2+x*y={b}],[x,y])']))
Q+=['solve([y*z=l,x*z=l,x*y=l,x+y+z=3],[x,y,z,l])','solve([y*z=2l*x,x*z=2l*y,x*y=2l*z,x^2+y^2+z^2=3],[x,y,z,l])','solve([2x=l,2y=2l,2z=3l,x+2y+3z=14],[x,y,z,l])','solve([1=2l*x,2=2l*y,3=2l*z,x^2+y^2+z^2=14],[x,y,z,l])']
def num(s):
    s=re.sub(r'(\d)(?=[a-z(])',r'\1*',s).replace('^','**'); return eval(s,{'sqrt':math.sqrt,'abs':abs,'cos':math.cos,'pi':math.pi,'acos':math.acos})
def pts(t): 
    r=[]
    for l in t: r.append(tuple(num(v.split('=')[1]) for v in re.split(r', (?=[a-z]=)',l)))
    return sorted(r)
def go(q):
    s=subprocess.run([H,'-S','-e',q],capture_output=True,text=True,timeout=30).stdout
    m=re.search(r'  (?:All solutions|The solution):  (.*(?:\n  = .*)*)',s)
    st=pts([l.replace('  = ','') for l in m[1].split('\n')]) if m else None
    A=s.split('FlowCE answer: ')[1].split('  ~')[0].strip()
    try: an=pts(re.findall(r'\[([a-z]=.*?)\](?=,|$|\n)',A) or ([A] if A.startswith('x=') else []))
    except Exception: an='?'
    eq=q[7:q.index(']')].split(',') ; vs=re.findall(r'[a-z]',q[q.rindex('['):]); bad=0
    for p in st or []:
        for e in eq:
            u,v=[eval(re.sub(r'(\d)(?=[a-z(])',r'\1*',z).replace('^','**'),dict(zip(vs,p))) for z in e.split('=')]
            bad+=abs(u-v)>1e-6*(1+abs(u))
    return q,s.split('\n')[0].split('[')[-1],st,an,A,bad
c=dict(same=0,none=0,diff=0)
with ThreadPoolExecutor(6) as p:
    for q,h,st,an,A,bad in p.map(go,dict.fromkeys(Q)):
        if bad: print('WRONG',q,st)
        if st is None and 'NO STEPS' in h: c['none']+=1; print('none ',q,A[:90].replace('\n',''))
        elif an!='?' and len(st or [])==len(an) and all(max(abs(a-b) for a,b in zip(x,y))<1e-5*(1+max(map(abs,x))) for x,y in zip(st or [],an)): c['same']+=1
        else: c['diff']+=1; print('DIFF ',q,st,A[:160].replace('\n',''))
print(c)
