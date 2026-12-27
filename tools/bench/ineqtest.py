#!/usr/bin/env python3
"""ineqtest.py [seed] [n]: random inequalities (roots, logarithms, exponentials, |x|, fractions) and equations with |x| on the PC build: the
solutions shown against the inequality's own values, between and at the bounds (seconds). Prints the wrong ones and those not solved"""
import sys,random,subprocess,math,re,os
from concurrent.futures import ThreadPoolExecutor
seed=int(sys.argv[1]) if len(sys.argv)>1 else 1; n=int(sys.argv[2]) if len(sys.argv)>2 else 400
B=os.path.expanduser('~/Projects/flowce-bench'); random.seed(seed); R=random.randint; C=random.choice
def nz(a,b):
    while True:
        k=R(a,b)
        if k: return k
def lin(): return f'({nz(-3,3)}*x+({R(-7,7)}))'
def quad(): return f'({nz(-2,2)}*x^2+({R(-7,7)})*x+({R(-9,9)}))'
def one():
    o=C(['<','>','<=','>=']); k=R(0,13); b=R(2,5)
    return [lambda:f'sqrt{quad()}{o}{lin()}',lambda:f'sqrt{quad()}{o}{R(0,5)}',lambda:f'ln{lin()}-ln{lin()}{o}{R(-2,2)}',lambda:f'{lin()}*sqrt{lin()}{o}0',
     lambda:f'e^{quad()}{o}e^{lin()}',lambda:f'{b*b}^x+({R(-9,9)})*{b}^x{o}{R(-12,12)}',lambda:f'ln{quad()}{o}{R(-1,3)}',lambda:f'abs{lin()}+abs{lin()}{o}{R(0,12)}',
     lambda:f'abs{lin()}+abs{lin()}={R(0,12)}',lambda:f'{lin()}*ln(x){o}{R(-3,3)}*ln(x)',lambda:f'{b}^{quad()}{o}{C([1,2,b,b*b,7])}',lambda:f'{lin()}/{quad()}{o}{R(-2,2)}',
     lambda:f'sqrt{lin()}+sqrt{lin()}{o}{R(0,6)}',lambda:f'abs{quad()}{o}{lin()}'][k]()
def ln(v): return math.log(v) if v>0 else math.nan
def sq(v): return math.sqrt(v) if v>=0 else math.nan
E={'sqrt':sq,'ln':ln,'abs':abs,'e':math.e,'pi':math.pi,'exp':math.exp}
py=lambda t:re.sub(r'(\d)\(',r'\1*(',t.replace('^','**'))
def val(c,x):
    try: return eval(c,E,{'x':x})
    except OverflowError: return math.inf
    except ZeroDivisionError: return math.nan
def ask(L,k):
    f=f'{B}/tmp/ineq{os.getpid()}_{k}'; open(f,'w').write('\n'.join(L)+'\n')
    o=subprocess.run(['bash','-c',f'ulimit -v 1500000; timeout 100 {B}/host/bin/hostgiac-worktree -p -k -f {f}'],capture_output=True,text=True).stdout; os.remove(f)
    return dict(l.split(' -> ',1) for l in o.splitlines() if ' -> ' in l)
def split(c): return re.match(r'(.*?)(<=|>=|<|>|=)(.*)$',c).groups()
def truth(c,x): # None: too close to tell
    a,o,b=split(c); u,v=val(py(a),x),val(py(b),x)
    if u!=u or v!=v: return False
    if math.isinf(u) and math.isinf(v) or ('^(' in c and abs(u)+abs(v)<1e-200): return None
    if not math.isinf(u) and not math.isinf(v) and abs(u-v)<=1e-9*(abs(u)+abs(v))+(0 if "^" in c else 1e-12): return None if o in '<>' else o in('<=','>=','=')
    return {'<':u<v,'<=':u<v,'>':u>v,'>=':u>v,'=':False}[o]
def parts(a): # [(lo,closed,hi,closed)]
    a=a.split('  ~')[0]
    if a=='no solution' or a.startswith('no real'): return []
    P=[]
    for t in re.split(r', (?![^(]*\))',a):
        if t=='x' or 'all x' in t or 'every' in t or 'all real' in t: P.append((-math.inf,0,math.inf,0)); continue
        m=re.split(r'(<=|>=|<|>|=)',t); v=[None if q=='x' else eval(py(q),E) for q in m[::2]]
        if len(m)==5: P.append((v[0],m[1]=='<=',v[2],m[3]=='<='))
        elif m[1]=='=': P.append((v[1],1,v[1],1))
        else:
            up=m[1][0]=='>'; w=v[1]
            if v[0] is not None: up=not up; w=v[0]
            P.append((w,'=' in m[1],math.inf,0) if up else (-math.inf,0,w,'=' in m[1]))
    return P
def check(c,a):
    if 'could not' in a: return 'unsolved'
    try: P=parts(a)
    except Exception as e: return f'unread {e!r}'
    b=sorted({w for p in P for w in (p[0],p[2]) if not math.isinf(w)})
    X=[-60+0.0937*k for k in range(1281)]+[b0+d for b0 in b for d in (-1e-4,1e-4)]
    for x in X:
        if min([abs(x-w) for w in b],default=1)<5e-5: continue
        t=truth(c,x)
        if t is None: continue
        if t!=any(p[0]<x<p[2] for p in P): return f'WRONG at {x:.5g}: {"in" if t else "out"}'
    for p in P: # closed ends: defined there; open ones: not a solution
        for w,cl,s in ((p[0],p[1],1),(p[2],p[3],-1)):
            if math.isinf(w) or p[0]==p[2]: continue
            t=any(truth(c,w+d) is not False for d in (0,2e-5*(1+abs(w)),-2e-5*(1+abs(w))))
            o=split(c)[1]
            if cl and not t: return f'WRONG closed end {w:.5g}'
            if not cl and o in('<=','>=') and all(truth(c,w+d) for d in (0,1e-9,-1e-9)) and not any(q[0]<=w<=q[2] and (q[1] if q[0]==w else q[3] if q[2]==w else 1) for q in P): return f'WRONG open end {w:.5g}'
    return ''
if __name__=='__main__':
    L=list(dict.fromkeys(one() for _ in range(n)))
    with ThreadPoolExecutor(4) as e: A={k:v for d in e.map(lambda k:ask(L[k::4],k),range(4)) for k,v in d.items()}
    bad=un=0
    for c in L:
        r=check(c,A[c]) if c in A else 'NO ANSWER'
        if r=='unsolved': un+=1; print('not solved:',c)
        elif r: bad+=1; print(c,'->',A.get(c),'|',r)
    print(f'seed {seed}: {len(L)} asked, {bad} wrong, {un} not solved')
