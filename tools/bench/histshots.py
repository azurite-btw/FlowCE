#!/usr/bin/env python3
"""histshots.py <state> <outdir>: the settled screen after every key while moving in histories (needs genstates.py <state>); compare with uishots.py cmp"""
import sys,os
from genbench import *
from uilat import N
SC={'long-a':('c-long','up '*22+'down '*22,600),'math-a':('c-math','up '*10+'left up right down f4 f4 down down f4 '+'down '*8,900),
 'vars-a':('c-vars','up up f4 up enter up up up clear 1 + 1 enter up up up down down down',1100),
 'long-b':('h-long','apps WAIT 2 WAIT '+'up '*22+'down down enter up up clear clear 1 + 1 enter up up up',700),
 'math-b':('h-math','apps WAIT 2 WAIT up up up f5 clear up up up f4 up up down clear 2 + 2 enter up up del up down',1000),
 'long-fast':('h-long','apps WAIT 2 WAIT FAST '+'up '*21+'SLOW up down down FAST '+'down '*15+'SLOW up',700),
 'clr':('c-long','f5 6 clear 1 + 1 enter 2 + 2 enter up up up down',1100),
 'long-c':('c-long',' '.join('%d + %d enter'%(i%9+1,i%7+1) for i in range(14))+' '+'up '*34,650)}
def go(a):
    st,d,n=a; s,ks,w=SC[n]; e=Emu(image=f'{KB}/emu/states/{st}-{s}.ce'); e.run((6500 if s[0]=='c' else 800)+int(os.environ.get('SHIFT','0'))); W=w
    for i,k in enumerate(ks.split()):
        if k=='WAIT': e.run(6000); continue
        if k=='FAST': W=170; continue
        if k=='SLOW': W=w; continue
        e.cmd(f'key {N.get(k,k)} 40'); e.run(W)
        if W==w: e.cmd(f'screenshot {d}/{n}-{i:02d}-{k.replace("+","plus")}.bmp')
    e.close()
if __name__=='__main__':
    os.makedirs(sys.argv[2],exist_ok=True); SC={n:SC[n] for n in sys.argv[3:] or SC}
    with ThreadPoolExecutor(5) as p: list(p.map(go,[(sys.argv[1],os.path.abspath(sys.argv[2]),n) for n in SC]))
