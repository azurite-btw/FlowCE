# menus_cmp.py [older state, v68]: every 2nd/alpha menu, the File menu's pages: it against dev, screen by screen
import sys,os
sys.argv=['x']; from concurrent.futures import ThreadPoolExecutor
import subprocess
from PIL import Image,ImageChops
K=['y=','window','zoom','trace','graph']
S=[f'{l} {k} w2' for l in('2nd','alpha') for k in K]+['graph 8 w3','graph 8 w3 down w1 down w1 down w1 down w1 down w1 down w1 down w1 down w1','2nd y= w2 3 w3','alpha zoom w2 1 w3','graph 8 w3 9 w3','graph 8 w3 7 w3','2nd y= w2 2nd window w2','2nd y= w2 alpha y= w2',
 'p:1+1 enter w2 p:x^2 enter w2 up w1 y= w1','p:1/2 enter w2 p:x^2 enter w2 up w1 up w1 trace w2 trace w2','p:1/2 enter w2 trace w2','p:2+3 enter w2 graph 8 w3 5 w5','p:2+3 enter w2 p:a:=5 enter w2 graph 8 w3 1 w3']
import sys; OLD=(sys.argv+['v68'])[1]
A=[f'{b}|{s}' for s in S for b in(OLD,'dev')]
def run(i):
    n=f'mn{i}'; r=subprocess.run(['python3','keys.py',n]+A[i:i+12],capture_output=True,text=True)
    if r.returncode: return print(r.stderr[-300:])
    im=Image.open(f'shots/{n}.png').convert('RGB'); t=lambda k:im.crop((k%4*324,k//4*244,k%4*324+320,k//4*244+240))
    for j in range(0,len(A[i:i+12]),2):
        d=ImageChops.difference(t(j),t(j+1)).getbbox(); print('same' if not d else f'DIFFERS {d}',A[i+j][4:],flush=True)
with ThreadPoolExecutor(2) as p: list(p.map(run,range(0,len(A),12)))
