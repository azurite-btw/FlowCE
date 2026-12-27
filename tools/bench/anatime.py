"""anatime.py <a> <b>: ms from enter to the first screen of an analysis, then per right, on two builds"""
import sys,os; import graphtest_core as G
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
def go(a):
    st,x=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); P=map_symbol('_getkey_polls',mapfile=e.mapfile); e.run(800); e.wait_idle(timeout=5000); e.paste(f'analyze({x})'); e.key('enter'); c=e.peek(P,3); t=0
    while t<60000 and e.peek(P,3)==c: e.run(10); t+=10
    e.run(1500); T=[]
    for _ in range(5): e.cmd('key right 30'); T.append(G.settle(e,5000)[1]+30)
    e.close(); return x,st,t,T
with ThreadPoolExecutor(8) as p:
    for r in p.map(go,[(s,x) for x in ('x^3-3x','1/(x^2-1)','sin(x)','(x^3+1)/(x^2-4)') for s in sys.argv[1:3]]): print(*r)
