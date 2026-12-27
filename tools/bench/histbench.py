#!/usr/bin/env python3
"""histbench.py <state> [n...]: after n different short calculations: Enter on 1+1, then Up x4, Down x2, busy ms each; restart: ready ms and first Up"""
import sys
from genbench import *
def busy(e,k):      # the longest stretch without a poll after the key
    c=e.polls(); e.cmd(f'key {k} 30'); t=30; b=0; since=0; q=0
    while t<9000 and q<12:
        n=e.polls()
        if n!=c: c=n; since=t; q+=1
        b=max(b,t-since)
        e.run(5); t+=5
        if t-since>30: q=0
    return b
def ready(e):       # from APPS 2 to the console waiting for a key: the session in (focus_hold back to 0), then steady polls
    from cemu import map_symbol
    h=map_symbol('_focus_hold',mapfile=e.mapfile); t=0; s=0
    while t<9000 and s<2:
        e.run(5); t+=5; v=e.peek(h,1)[0]; s=1 if v==1 else 2 if s==1 and v==0 else s
    g=map_symbol('_getkey_console',mapfile=e.mapfile)
    while t<20000 and e.peek(g,1)[0]!=1: e.run(5); t+=5
    return t
def one(a):
    st,n=a; e=Emu(image=f'{KB}/emu/states/{st}.ce',shotdir=os.environ.get('SHOT','/tmp')); e.run(6000)
    for i in range(n):
        for k in ('%d+%d'%(100+i,i)): e.cmd(f'key {k} 30'); e.run(150 if n<30 else 220)
        e.cmd('key enter 30'); poll(e); e.run(120)
    e.type('1+1'); r=['enter',busy(e,'enter')]; e.run(400); r+=['up']+[(e.run(200),busy(e,'up'))[1] for _ in range(4)]+['down']+[(e.run(200),busy(e,'down'))[1] for _ in range(2)]
    if 'SHOT' in os.environ: e.shot(f'hist{n}-{st}')
    e.key('clear'); e.run(500); e.cmd('key 2nd 60'); e.run(150); e.cmd('key mode 60'); e.run(3000); e.key('clear'); e.key('apps'); e.run(1000); e.cmd('key 2 60'); r+=['ready',ready(e)]; e.run(300); r+=['up',busy(e,'up')]
    if 'SHOT' in os.environ: e.shot(f'hist{n}-{st}-b')
    e.close(); return n,r
if __name__=='__main__':
    with ThreadPoolExecutor(5) as p:
        for n,r in p.map(one,[(sys.argv[1],int(n)) for n in (sys.argv[2:] or (2,12,34))]): print(sys.argv[1],n,*r,flush=True)
