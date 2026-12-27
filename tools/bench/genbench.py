#!/usr/bin/env python3
"""genbench.py <state> [set...]: everyday use, emulated ms until the keypad is polled again. Per set of typed lines: each Enter, a trivial 1+1
afterwards, quit (2nd mode), start (APPS 2) to ready, the first Up, and 1+1 once more. SHOT=dir keeps screenshots."""
import sys,os
sys.path.insert(0, os.path.expanduser('~/Projects/flowce/tools/emu'))
from concurrent.futures import ThreadPoolExecutor
from cemu import Emu, KB
X='xton'
D='{%s,^}2{right}'%X
S={'empty':[],
 'sums':['%d+%d'%(i,i) for i in range(1,9)],
 'math':['1/{%s}{right}'%X, D+'+1', '{sin}{%s})'%X, '1/2{right}+1/3', D+'-5{%s}'%X+'+6', '2^10', '{2nd,sq}8)', '3{%s}'%X+'+4{%s}'%X],
 'vars':['5{sto}{alpha,math}', '1/3{right}{sto}{alpha,apps}', D+'+1{sto}{alpha,prgm}', '7{sto}{alpha,tan}', '{2nd,(}1,2,3,4{2nd,)}{sto}{alpha,)}','12{sto}{alpha,log}'],
 'long':['+'.join(str(j*111+i) for j in range(1,10)) for i in range(20)]}
def poll(e,limit=20000):            # until three polls in a row come quickly: ready, not a check inside a computation
    t=0; last=0; c=e.polls(); n=0; first=0
    while t<limit:
        e.run(5); t+=5; p=e.polls()
        if p!=c:
            if t-last>60: n=0; first=t
            c=p; last=t; n+=1
            if n>=8: return first
    return -1
def one(a):
    st,n=a; e=Emu(image=f'{KB}/emu/states/{st}.ce',shotdir=os.environ.get('SHOT','/tmp')); e.run(6000); r=[]
    def press(k,h=30):
        e.cmd(f'key {k} {h}'); return poll(e)
    ent=[]
    for l in S[n]: e.type(l); ent.append(press('enter')); e.run(300)
    e.type('1+1'); r.append(('1+1',press('enter'))); e.run(500)
    if 'SHOT' in os.environ: e.shot(n+'-a')
    e.cmd('key 2nd 60'); e.run(150); e.cmd('key mode 60'); r.append(('quit',e.wait_stable(step=10,stable=60,timeout=20000)))
    e.run(1500)
    if 'SHOT' in os.environ: e.shot(n+'-b')
    e.key('clear'); e.key('apps'); e.run(1000); e.cmd('key 2 60'); r.append(('start',poll(e))); r.append(('drawn',e.wait_stable(step=10,stable=60)))
    if 'SHOT' in os.environ: e.shot(n+'-c')
    e.run(500); r.append(('up',press('up'))); e.run(300); e.key('clear'); e.run(300)
    e.type('1+1'); r.append(('1+1',press('enter')))
    if 'SHOT' in os.environ: e.run(300); e.shot(n+'-d')
    e.close(); return n,ent,r
if __name__=='__main__':
    st=sys.argv[1]
    with ThreadPoolExecutor(6) as p:
        for n,ent,r in p.map(one,[(st,n) for n in (sys.argv[2:] or S)]): print(n.ljust(6),' '.join(f'{k}:{v}' for k,v in r),'| enter',*ent,flush=True)
