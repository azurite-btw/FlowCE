#!/usr/bin/env python3
"""keyways.py <state>: pairs of key presses that must end on the same screen (home with 2nd quit, undo, an error mended, enter through the steps); under a minute"""
import sys,os
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu')); sys.path.insert(0,os.path.expanduser('~/Projects/flowce-bench'))
import graphtest_core as G
from cemu import Emu,KB
from PIL import Image
D=os.path.expanduser('~/Projects/flowce-bench/tmp'); st=sys.argv[1]
SY='p:x+y=3,x-y=1 enter w3 '
PAIRS=[('steps, quit',SY+'enter w3 2nd mode',SY+'enter w3 clear'),
 ('through the steps',SY+'enter w3 enter enter enter enter enter',SY+'enter w3 clear'),
 ('graph, quit','p:plot(x^2) enter w4 2nd mode','p:plot(x^2) enter w4 clear'),
 ('menu, quit','window w1 2nd mode','window w1 clear'),
 ('form, quit','window 0 w1 1 w1 2nd mode','window 0 w1 1 w1 clear clear clear'),
 ('data, quit','stat w2 2nd mode','stat w2 clear'),
 ('search, quit','down w1 2nd mode','down w1 clear'),
 ('undo','xton + 1 clear up','xton + 1'),
 ('minus after x','xton (-) 3','xton - 3'),
 ('solve, inside the line','p:x^2-4=0 left left y= w1 1 w1','p:x^2-4=0 y= w1 1 w1'),
 ('analyze, before the line','p:x^2+1 left left left left window w1 8 w1','p:x^2+1 window w1 8 w1'),
 ('right, end of gcd','p:gcd(12,18) left right right right','p:gcd(12,18) 2nd right'),
 ('piecewise form','p:cases(x^2,x<0,x+1,x>=0) y= w1 up enter w1 1 w1 enter 2 enter w3','p:subst(cases(x^2,x<0,x+1,x>=0),x=2) enter w3')]
def run(a):
    n,ks=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000)
    for k in ks.split():
        if k[0]=='w' and k[1:].isdigit(): e.run(int(k[1:])*1000)
        elif k.startswith('p:'): e.paste(k[2:]); e.run(400)
        else: e.cmd(f'key {k} 40'); G.settle(e,20000); e.run(300)
    e.run(1500); f=f'{D}/kw{n}.bmp'; e.cmd('screenshot '+f); e.close(); return Image.open(f).convert('RGB').tobytes()
with ThreadPoolExecutor(6) as X: R=list(X.map(run,[(f'{i}{j}',p[j+1]) for i,p in enumerate(PAIRS) for j in (0,1)]))
bad=[p[0] for i,p in enumerate(PAIRS) if R[2*i]!=R[2*i+1]]
print(len(PAIRS)-len(bad),'of',len(PAIRS),'the same',*bad,sep='  '); sys.exit(bool(bad))
