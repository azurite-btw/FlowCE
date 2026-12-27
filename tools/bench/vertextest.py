#!/usr/bin/env python3
# vertextest.py [seed]: the vertex form Analyze gives for 150 random quadratics, its vertex and the last line of its work,
# against the function's own values (PC build, seconds)
import random,subprocess,re,sys,os
from fractions import Fraction as Q
from concurrent.futures import ThreadPoolExecutor
random.seed(int(sys.argv[1]) if len(sys.argv)>1 else 1); H='host/bin/hostgiac-worktree'
def num(z=False):
    while 1:
        v=Q(random.randint(-9,9),random.choice([1,1,1,2,3,4]))
        if v or z: return v
def val(s,x): return eval(re.sub(r'(?<!\*\*)\b(\d+)\b',r'Q(\1)',s.replace('^','**')),{'Q':Q,'x':Q(x)})
def one(c):
    a,b,k=c; f=f'({a})*x^2+({b})*x+({k})'
    o=subprocess.run([H,'-A','-e',f],capture_output=True,text=True,env={**os.environ,'WORK':'Vertex form'}).stdout
    m=re.search(r'Vertex form\n    f\(x\)=(.*)\n    Vertex:  \((.*),(.*)\)',o)
    if not m: return 'none '+f
    h=-b/(2*a); y=k-b*b/(4*a); w=re.search(r'The vertex\n.*\n    \((.*),(.*)\)',o)
    if any(val(m[1],x)!=a*x*x+b*x+k for x in (0,1,2,5)) or (val(m[2],0),val(m[3],0))!=(h,y): return f'WRONG {f}: {m[1]} {m[2]} {m[3]}'
    if m[1].count('x')!=1: return f'NOT A VERTEX FORM {f}: {m[1]}'
    if bool(w)!=bool(b) or (w and (val(w[1],0),val(w[2],0))!=(h,y)): return 'WORK '+f
L=[(num(),num(True),num(True)) for _ in range(150)]
with ThreadPoolExecutor(2) as p: bad=[r for r in p.map(one,L) if r]
print(f'{len(L)} quadratics, {len(bad)} wrong',*bad[:5],sep='\n'); sys.exit(bool(bad))
