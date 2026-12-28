#!/usr/bin/env python3
"""Equations with two piecewise functions, and inequalities with one square root: random ones, each answer against the values
themselves on a grid that has every solution's neighbourhood. pw2chk.py [how many=150] [seed]; exit 1 if one is wrong. PC build only (~5 s)"""
import sys,random,re,subprocess,tempfile
from math import sqrt
n=int(sys.argv[1]) if len(sys.argv)>1 else 150; R=random.Random(int(sys.argv[2]) if len(sys.argv)>2 else 1); C=R.choice
lin=lambda: C(['x','-x','x+1','2-x','2*x','x^2','x^2-2','3','1-2*x','x-3'])
pw=lambda: (lambda c: f'piecewise(x{C(["<","<="])}{c},{lin()},{lin()})')(C([-1,0,1,2]))
P=[('=',f'{pw()}={C(["","2*"])}{pw()}') for _ in range(n)]+[('r',f'{C(["","3*","-2*"])}sqrt({C(["x","x-1","2*x+1","3-x"])}){C(["","+1","-2"])}{C(["<","<=",">",">="])}{C([-3,-1,0,1,2,4])}') for _ in range(n)]
piecewise=lambda c,a,b: a if c else b
py=lambda s: re.sub(r'(?<![<>=!])=(?!=)','==',s.replace('^','**'))
f=tempfile.NamedTemporaryFile('w',suffix='.txt',delete=False); f.write('\n'.join(f'solve({q},x)' for _,q in P)+'\n'); f.close()
out=[l.split(' -> ',1)[1].split('  ~ ')[0].split('  @@')[0].strip() for l in subprocess.run(['host/bin/hostgiac-worktree','-p','-k','-f',f.name],capture_output=True,text=True).stdout.split('\n') if ' -> ' in l]
assert len(out)==len(P),(len(out),len(P)); bad=0
def holds(q,x,kind):
    try:
        if kind=='=': l,r=re.fullmatch(r'(.*\))=(.*)',q).groups(); return abs(eval(py(l))-eval(py(r)))<1e-9
        l,o,r=re.fullmatch(r'(.*?)([<>]=?)(.*)',q).groups(); return bool(eval(f'{round(eval(py(l)),12)}{o}{r}')) # (1/9's root is not quite 1/3)
    except ValueError: return False # (the root of a negative number)
def said(a,x):
    if a in ('no solution','none'): return False
    if a.startswith('every'): return True
    def part(p): 
        p=p.strip()
        if re.fullmatch(r'x=[^<>]*',p): return abs(x-eval(py(p[2:])))<1e-9
        return bool(eval(py(p)))
    depth=0; w=['']
    for c in a:
        depth+=(c=='(')-(c==')')
        if c==',' and not depth: w.append('')
        else: w[-1]+=c
    return any(part(p) for q in w for p in q.split(' or '))
for (k,q),a in zip(P,out):
    try:
        pts=[i/8 for i in range(-80,161)]
        for m in re.finditer(r'(?<==)[^,<>=]+|(?<=[<>])[^,<>=]+',a):
            try: v=eval(py(m[0].split(' or ')[0])); pts+=[v,v-1e-3,v+1e-3]
            except Exception: pass
        w=[x for x in pts if holds(q,x,k)!=said(a,x)]
        if k=='=': # (a solution between the points: the sides cross)
            l,r=re.fullmatch(r'(.*\))=(.*)',q).groups(); d=[(x,eval(py(l))-eval(py(r))) for x in [i/64+.001 for i in range(-640,641)]]
            for (x,u),(y,v) in zip(d,d[1:]):
                if u*v<0 and abs(u-v)<.5 and not any(x-.02<=float(eval(py(m)))<=y+.02 for m in re.findall(r'x=([^,<>]+)',a)): w.append((x,'missed'))
    except Exception as e: w=[repr(e)]
    if w: bad+=1; print('WRONG',q,'->',a,w[:3])
print(len(P),'checked,',bad,'wrong'); sys.exit(bad>0)
