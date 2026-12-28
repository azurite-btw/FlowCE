"""slow.py <reference> <state>...: slowdown of answers, steps and analyses (median and sum over problems, longest of 3 start moments: the emulator's clock jumps only make a run look shorter)"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
rd=lambda f:[l.strip() for l in open(f) if l.strip() and l[0]!='#']
W=[('answer',q) for q in rd('problems.txt')]+[('steps',q) for q in rd('steps-hot.txt')]+[('analyze',q) for q in rd('ana-hot.txt')]
def go(a):
    st,(k,q),h=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); P=map_symbol('_getkey_polls',mapfile=e.mapfile)
    def enter():
        e.key('enter'); c=e.peek(P,3); t=0
        while t<90000 and e.peek(P,3)==c: e.run(5); t+=5
        return t
    try:
        e.run(800+h); e.wait_idle(timeout=5000); e.paste(q); e.run(100+h); t=enter()
        if k=='steps': e.run(300+h); t=enter()
        return t
    finally: e.close()
J=[(s,w,h) for w in W for h in (0,270,610) for s in sys.argv[1:]]
with ThreadPoolExecutor(14) as p: R=dict(zip(J,p.map(go,J)))
m=lambda s,w:max(R[s,w,h] for h in (0,270,610))
for s in sys.argv[2:]:
    o=[]
    for k in ('answer','steps','analyze'):
        T=[(m(sys.argv[1],w),m(s,w)) for w in W if w[0]==k]; r=sorted(b/a for a,b in T if a>=300)
        o.append(f'{k} median {100*(r[len(r)//2]-1):+.1f}% worst {100*(r[-1]-1):+.0f}% total {sum(a for a,_ in T)}->{sum(b for _,b in T)}')
    print(s,' | '.join(o))
