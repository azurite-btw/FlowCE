#!/usr/bin/env python3
"""Inequalities of degree 2 in x with a letter (a*x^2+x>1): each answer's cases against the inequality at values of the letter
(the cases' own bounds too) and of x. casechk.py [how many=300] [seed]; exit 1 if one is wrong. PC build only (~5 s)"""
import sys,random,re,subprocess,os,tempfile
from math import sqrt
n=int(sys.argv[1]) if len(sys.argv)>1 else 300; random.seed(int(sys.argv[2]) if len(sys.argv)>2 else 1); C=random.choice
def co(): return C(['a','2*a','-a','(a+1)','(3-a)','1','2','-1','3','0','-4'])
Q=[]
while len(Q)<n:
    A,B,c=co(),co(),co()
    if A=='0' or not any('a' in k for k in (A,B,c)): continue
    q=f'{A}*x^2+{B}*x{C([">","<",">=","<="])}{c}'.replace('+-','-')
    if q not in Q: Q.append(q)
f=tempfile.NamedTemporaryFile('w',suffix='.txt',delete=False); f.write('\n'.join(Q)+'\n'); f.close()
out=subprocess.run([os.path.expanduser('~/Projects/flowce-bench/host/bin/hostgiac-worktree'),'-p','-k','-f',f.name],capture_output=True,text=True).stdout; os.unlink(f.name)
def split(s): # at the commas outside parentheses
    r,d,k=[],0,''
    for c in s:
        d+=(c=='(')-(c==')')
        if c==',' and not d: r.append(k); k=''
        else: k+=c
    return r+[k]
def comp(s):
    if s in ('nosolution','everyx'): return lambda x,a,e: s=='everyx'
    P=[]
    for o in s.split(' or '):
        w=re.split(r'(<=|>=|!=|<|>|=)',o); P.append((w[1::2],eval('lambda x,a:('+','.join(re.sub(r'(\d)(?=[a-z(])',r'\1*',k).replace('^','**') for k in w[::2])+',)')))
    def t(x,a,e):
        for ops,g in P:
            v=g(x,a); ok=True
            for p,o,q in zip(v,ops,v[1:]):
                d=p-q; ok=ok and (abs(d)<=e if o=='=' else abs(d)>e if o=='!=' else d<-e if o=='<' else d>e if o=='>' else d<=e if o=='<=' else d>=-e)
            if ok: return True
        return False
    return t
X=[i*.0371-6.02 for i in range(325)]+[i/4 for i in range(-24,25)]; L=[i*.137-7.03 for i in range(103)]+[i/16 for i in range(-160,161)]
bad=none=ok=0
for l in out.split('\n'):
    if ' -> ' not in l: continue
    q,s=l.split(' -> ',1)
    s=s.split('  ~')[0]
    if not s.startswith('cases(') and re.fullmatch(r'(x[<>]=?[^<>]*, x[<>]=?[^<>]*|[^<>]*<=?x<=?[^<>]*)',s): s='cases('+s.replace(', ',' or ')+',0=0)' # (one for every a)
    if not s.startswith('cases('): none+=1; print('none ',l) if none<8 else 0; continue
    w=split(s[6:s.rindex(')')]); cs=[(comp(w[i]),comp(w[i+1])) for i in range(0,len(w)-1,2)]; Q0=comp(q); err=None
    for a in L:
        h=[v for v,c in cs if c(0,a,1e-9)]
        if len(h)!=1: err=f'a={a}: {len(h)} cases'; break
        for x in X:
            try: r=h[0](x,a,1e-7)
            except (ValueError,ZeroDivisionError): err=f'a={a}: no value'; break
            if r!=Q0(x,a,1e-7) and h[0](x,a,1e-9)!=Q0(x,a,1e-9): err=f'a={a} x={x}'; break
        if err: break
    if err: bad+=1; print('WRONG',l,'at',err) if bad<9 else 0
    else: ok+=1
# the steps: the zeros they name put into the inequality's two sides (its = there), at three values of the letter
F=tempfile.mktemp(suffix=".txt"); f=open(F,"w"); f.write('\n'.join(Q)+'\n'); f.close(); st=nost=0
for b in subprocess.run([os.path.expanduser('~/Projects/flowce-bench/host/bin/hostgiac-worktree'),'-S','-k','-f',F],capture_output=True,text=True).stdout.split('\n== ')[0:]:
    q=b.replace('== ','',1).split('   [')[0]; m=re.search(r'The zeros, where they are real:  (.*)',b)
    if not re.search(r'\[ok',b): nost+=1; print('no steps ',q) if nost<8 else 0; continue
    st+=1
    d=re.search(r'The discriminant:  (.*)',b)
    if d:
        u,v=[re.sub(r'(\d)(?=[a-z(])',r'\1*',s).replace('^','**') for s in d.group(1).split('=')]
        if any(abs(eval(u)-eval(v))>1e-6 for a in (0.37,-2.3,5.1)): bad+=1; print('WRONG discriminant',q,d.group(1))
    if not m: continue
    P=lambda s: re.sub(r'(\d)(?=[a-z(])',r'\1*',s).replace('^','**')
    l,r=[P(k) for k in re.split(r'[<>]=?',q)]
    for a in (0.37,-2.3,5.1):
        for z in split(m.group(1)):
            try: x=eval(P(z[2:]),{'sqrt':sqrt,'a':a}); e=abs(eval(l)-eval(r))
            except (ValueError,ZeroDivisionError): continue
            if e>1e-6*(1+x*x*8): bad+=1; print('WRONG zero',q,z,'a=',a); break
print(st,'with steps,',nost,'without')
print(ok,'right,',none,'without cases,',bad,'wrong'); sys.exit(bad>0)
