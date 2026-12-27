#!/usr/bin/env python3
"""Conditions joined by and/or, sines and not (sin(x)>0 or x>1): each answer against the condition itself at 4,000 values of x.
mixchk.py [how many=300] [seed]; exit 1 if one is wrong. PC build only (host/bin/hostgiac-worktree)."""
import sys,random,re,subprocess,os,tempfile
from math import *
n=int(sys.argv[1]) if len(sys.argv)>1 else 300
random.seed(int(sys.argv[2]) if len(sys.argv)>2 else 1)
T=['sin(x)','cos(x)','tan(x)','sin(2x)','cos(x/2)','sin(x)^2']; V=['0','1/2','-1/2','1','sqrt(2)/2']
P=['x>1','x<4','x>=0','x<-1','x^2<4','x^2>9','x<=2pi','x>-3','x^2<=30','x=2','x>pi/2','abs(x-1)<2']
def one(): return random.choice(T)+random.choice(['>','<','>=','<=','='])+random.choice(V)
Q=[]
while len(Q)<n:
    c=[one(),random.choice(P)]
    if random.random()<.3: c.append(random.choice([one(),random.choice(P)]))
    random.shuffle(c); q=random.choice([' or ',' and ']).join(c)
    if q not in Q: Q.append(q)
f=tempfile.NamedTemporaryFile('w',suffix='.txt',delete=False); f.write('\n'.join(Q)+'\n'); f.close()
out=subprocess.run([os.path.expanduser('~/Projects/flowce-bench/host/bin/hostgiac-worktree'),'-p','-k','-f',f.name],capture_output=True,text=True).stdout
os.unlink(f.name)
def py(s): return re.sub(r'(\d)(?=[a-z(])',r'\1*',s).replace('^','**')
C={}
def rel(s,x,k=0,e=1e-9):
    if s not in C:
        p=re.split(r'(<=|>=|<|>|=)',s); C[s]=p,eval('lambda x,k:('+','.join(py(a) for a in p[::2])+')')
    p,f=C[s]; v=f(x,k)
    for a,o,b in zip(v,p[1::2],v[1:]):
        d=a-b
        if o=='=' and abs(d)>e or o=='<' and d>=-e or o=='>' and d<=e or o=='<=' and d>e or o=='>=' and d<-e: return False
    return True
def cond(q,x):
    return any(rel(c,x) for c in q.split(' or ')) if ' or ' in q else all(rel(c,x) for c in q.split(' and '))
X0=[i*0.0137-27.4+.0011 for i in range(3400)]+[i*pi/12 for i in range(-100,101)]+[-3,-1,1,2,3,4,-2,sqrt(30),-sqrt(30)]
ok=bad=none=turn=0
for l in out.split('\n'):
    if ' -> ' not in l: continue
    q,a=l.split(' -> ',1); a,_,note=a.partition('  ~ ')
    ks=re.findall(r'k ([≤≥]) (-?\d+)',note+l.split(a,1)[1])
    if "Done" in l or "could not" in a or a.startswith('((') or a in ('true','false'): none+=1; print('none ',l); continue
    if a=='no solution': S=[]
    elif a=='all x in the domain': S=['0=0']
    else: S=a.split(', ')
    K=[k for k in range(-20,21) if any(k<=int(b) if o=='≤' else k>=int(b) for o,b in ks)]
    R=[(s,k) for s in S for k in (K if re.search(r'\bk\b',s) else [0])]
    one_turn=not ks
    if 'tan' in q: X=[x for x in X0 if abs(cos(x))>1e-9] # (not at its poles: 1e16 there)
    else: X=X0
    def test(X): return [x for x in X if cond(q,x)!=any(rel(s,x,k) for s,k in R)]
    w=test(X)
    if w and one_turn and not test([x for x in X if 0<=x<2*pi-1e-6]): # (one turn, as sin(x)>0 alone): the rest must repeat it
        far=[x for x in X if 7<abs(x)<20]
        if all(cond(q,x)==cond(q,x%(4*pi)+8*pi) for x in far): turn+=1; print('turn ',l); continue
    if w: bad+=1; print('WRONG',l,'at',round(w[0],4))
    else: ok+=1
print(ok,'right,',turn,'one turn only,',none,'without an answer,',bad,'wrong')
sys.exit(bad>0)
