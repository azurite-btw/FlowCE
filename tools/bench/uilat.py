#!/usr/bin/env python3
"""uilat.py <state> [scene...]: how long the interface is busy after each key (emulated ms): the longest time without a keypad poll,
and when the screen changed last. A key pressed while busy waits (or is lost past 4)."""
import sys,os
sys.path.insert(0, os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu, KB
S={ 'type short':['1','+','2','x','3'],
 'type long':'2 x x_var ^ 3 right + 5 x x_var ^ 2 right - 4 x x_var + 7 + 1 2 3 + 4 5'.split(),
 'fraction':'1 / x_var + 2 right 3 + x_var ^ 2 right + sin x_var ) / 5 right'.split(),
 'search':'down sin down down down x_var ) clear'.split(),
 'cursor':'1 + 2 + 3 + 4 left left left right del'.split(),
 'menus':['f1','clear','f2','down','down','clear','f3','clear','f4','clear','f5','down','clear','mode','down','clear'],
 'history':['1','+','1','enter','2','+','2','enter','3','x','3','enter','4','+','4','enter','5','+','5','enter','up','up','up','up','up','up','down','down','clear','clear'] }
N={'x_var':'xton','f1':'y=','f2':'window','f3':'zoom','f4':'trace','f5':'graph','x':'*'}
def run(st,names):
    for name in names:
        e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000); out=[]
        for k in S[name]:
            c=e.polls(); h=e.hash(); e.cmd(f'key {N.get(k,k)} 30'); t=30; last=0; busy=0; since=0; q=0
            while t<4000:
                n=e.polls(); g=e.hash()
                if g!=h: h=g; last=t; q=0
                if n!=c: c=n; since=t; q+=1
                busy=max(busy,t-since)
                if q>12: break
                e.run(5); t+=5
            out.append((k,busy,last)); e.run(60)
        print(name.ljust(11),' '.join(f'{k}:{b}/{l}' for k,b,l in out),flush=True)
        e.close()
if __name__=='__main__': run(sys.argv[1],sys.argv[2:] or list(S))
