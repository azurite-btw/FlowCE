"""formtest.py [seed]: F4's forms of 120 random expressions with sines and cosines, and with logarithms, against the
expression at three points; "as one cosine" and "logs split" must be there when they should (PC, seconds)"""
import os,random,re,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
from math import *
R=random.Random(int(sys.argv[1]) if len(sys.argv)>1 else 1); H=os.path.expanduser('~/Projects/flowce-bench')
nz=lambda: R.choice([-5,-4,-3,-2,-1,1,2,3,4,5])
def trig():
    k=R.choice(['x','2x','3x','x/2']); a,b=R.choice([f'{nz()}',f'{nz()}','sqrt(3)','1/2']),nz()
    return f'{a}*sin({k})+({b})*cos({k})'+R.choice(['','','+1','+x','-sin(5x)']),'as one cosine'
def other(): return R.choice([f'sin({R.randint(2,4)}x)*cos({nz()}x)',f'sin(x)^{R.randint(2,4)}+{nz()}*cos(x)^2',f'tan(x)^2+{abs(nz())}',f'{nz()}*sin(x)*cos(x)+cos(x)^3']),None
def logs():
    a,b,c=R.randint(2,5),R.randint(1,4),R.randint(1,9)
    return R.choice([f'ln(x^{a}*(x+{c})^{b})',f'ln((x+{c})/x^{a})',f'ln(sqrt(x+{c})/(x+{c+1})^{a})',f'x*ln(x^{b}*(x+{c}))']),'logs split'
J=[R.choice([trig,trig,other,logs])() for _ in range(120)]
def val(t,x):
    t=re.sub(r'(\d)([a-z(])',r'\1*\2',t.replace('atan','ATAN')).replace('ATAN','atan').replace('^','**').replace('ln(','log(')
    return eval(t,{**globals(),'abs':abs},{'x':x})
def go(j):
    q,want=j; l=subprocess.run([f'{H}/host/bin/hostgiac-worktree','-p','-k','-F','-e',q],capture_output=True,text=True).stdout
    out=[]; F=re.findall(r'\| ([^|:]+): (.*?) @',l)
    if want and want not in [n for n,_ in F]: out.append(f'NO {want}: {l.strip()}')
    for n,t in F:
        try: bad=any(abs(val(t,x)-val(q,x))>1e-4*(1+abs(val(q,x))) for x in (.37,1.13,2.71))
        except Exception as e: bad=e
        if bad: out.append(f'WRONG {q} | {n}: {t} {bad}')
    return len(F),out
with ThreadPoolExecutor(8) as p: O=list(p.map(go,J))
for _,o in O:
    for t in o: print(t[:260])
print(len(J),'expressions,',sum(n for n,_ in O),'forms, wrong or missing:',sum(len(o) for _,o in O))
# a matrix, a vector, a list of answers: decimals only (each as "long division" was poly1[...])
for q in '[[x^2-1,2],[3,4]]','[(x^2+1)/(x-1),2]','x^2-1,x+1','[[1,sqrt(2)],[a,b]]','solve(x^2=8,x)':
    o=subprocess.run([os.path.expanduser('~/Projects/flowce-bench/host/bin/hostgiac-worktree'),'-p','-k','-F','-e',q],capture_output=True,text=True).stdout.replace('\n',' ')
    f=[p.split(':')[0].strip() for p in o.split(' | ')[1:-1]]
    if set(f)-{'decimal'}: print('BAD forms of',q,f)
