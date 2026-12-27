#!/usr/bin/env python3
"""lptest.py [seed]: the steps of 200 random Laplace transforms and inverses, on the PC (seconds): which have none, and the
last line of the steps against the answer at a few numbers (the program checks this too, before it shows them)."""
import random,re,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
R=random.Random(int(sys.argv[1]) if len(sys.argv)>1 else 1); nz=lambda a,b:R.choice([k for k in range(a,b+1) if k])
def f():
    a,b,n=nz(-3,3),nz(1,4),R.randint(1,4)
    return R.choice([f"{nz(-4,4)}",f"t^{n}",f"e^({a}*t)",f"sin({b}*t)",f"cos({b}*t)",f"t*sin({b}*t)",f"t^2*cos({b}*t)",f"e^({a}*t)*cos({b}*t)",f"t^{n}*e^({a}*t)",f"sinh({b}*t)",f"t*e^({a}*t)*sin({b}*t)"])
def F():
    a,b,c,d=nz(-3,3),nz(1,4),nz(-4,4),nz(-4,4)
    return R.choice([f"{c}/s^{b}",f"{c}/(s-({a}))",f"({c}*s+{d})/(s^2+{b*b})",f"({c}*s+{d})/(s^2+({2*a})*s+{a*a+b*b})",f"{c}/((s-({a}))*(s+{b+3}))",f"{c}/(s*(s-({a}))^2)",f"({c}*s+{d})/(s*(s^2+{b*b}))",f"e^(-{b}*s)/s^2",f"{c}/(s^2-{b*b})",f"e^(-{b}*s)/(s^2+1)",f"1/(s^2+{b})"])
P=[]
for i in range(100): P+=["laplace("+f()+(f"+({nz(-3,3)})*"+f() if R.random()<.5 else "")+",t,s)","ilaplace("+F()+",s,t)"]
def run(q):
    t=subprocess.run(['host/bin/hostgiac-worktree','-S','-e',q],capture_output=True,text=True,timeout=20).stdout
    return q,'[ok' in t.split('\n')[0],t.strip().split('\n')[-1]
with ThreadPoolExecutor(6) as ex: res=list(ex.map(run,P))
bad=[r for r in res if not r[1] or 'could' in r[2] or 'undef' in r[2]]
for b in bad: print('NO STEPS:',b[0],b[2])
print(len(res),'transforms,',len(bad),'without steps')
