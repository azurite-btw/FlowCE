"""worktime.py <a> <b>: s from enter on a part of an analysis to its first step drawn / all of its work done, on two builds (1 min)"""
import sys; import graphtest_core as G
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
F=('x^3-3x','(x^2+3)/(x-1)','x*exp(-x)','sin(2x)','sqrt(4-x^2)','x*(x^2-1)*(x^2-4)')
def go(a):
    x,st=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); P=map_symbol('_getkey_polls',mapfile=e.mapfile); e.run(800); e.wait_idle(timeout=5000); e.paste(f'analyze({x})')
    def press(k):
        e.cmd(f'key {k} 40'); c=e.peek(P,3); t=40; h=h0=e.hash(); same=0; first=None
        while t<60000 and e.peek(P,3)==c:
            e.run(20); t+=20; g=e.hash(); same=same+20 if g==h else 0; h=g
            if first is None and g!=h0 and same>=200: first=t-200
        return min(first or t,t)/1000,t/1000
    press('enter'); e.run(6000); T=[]
    for i in range(7):
        if i: press('right'); e.run(300)
        T.append(press('enter')); e.run(500); press('clear'); e.run(500)
    e.close(); return x,st,T
if __name__=='__main__':
    with ThreadPoolExecutor(12) as p:
        for x,st,T in p.map(go,[(x,s) for x in F for s in sys.argv[1:3]]): print('%-20s %-5s'%(x,st),*('%5.2f/%5.2f'%t for t in T))
