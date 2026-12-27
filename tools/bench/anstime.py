"""anstime.py <a> <b> [problem file]: time of each answer on two builds, the least of four start moments, so that the emulator's clock jumps (1 s) do not count (~1 min)"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
S=sys.argv[1:3]; Q=[l.strip() for l in open(sys.argv[3] if len(sys.argv)>3 else 'problems.txt') if l.strip() and l[0]!='#']
def go(a):
    st,q,h=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); P=map_symbol('_getkey_polls',mapfile=e.mapfile)
    try:
        e.run(800+h); e.wait_idle(timeout=5000); e.paste(q); e.run(100+h); e.key('enter'); c=e.peek(P,3); t=0
        while t<90000 and e.peek(P,3)==c: e.run(10); t+=10
        return t
    finally: e.close()
J=[(s,q,h) for q in Q for h in (0,190,470,790) for s in S]
with ThreadPoolExecutor(16) as p: R=dict(zip(J,p.map(go,J)))
T=[(min(R[S[0],q,h] for h in (0,190,470,790)),min(R[S[1],q,h] for h in (0,190,470,790)),q) for q in Q]
for a,b,q in sorted(T,key=lambda t:t[0]-t[1])[:8]+sorted(T,key=lambda t:t[1]-t[0])[:3]: print(f'{a:6d} {b:6d} {b-a:+5d}  {q[:70]}')
a,b=(sum(t[k] for t in T) for k in (0,1)); print(f'total {a} -> {b} ms ({100*(b-a)/a:+.2f}%)')
r=sorted(b/a for a,b,_ in T if a>=300); print(f'median of {len(r)} problems of 0.3 s and more: {100*(r[len(r)//2]-1):+.2f}% (the total holds the 1 s jumps that are left)')
