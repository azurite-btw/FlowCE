#!/usr/bin/env python3
"""previews.py <state> [name...]: the README's pictures, taken on the emulator, into flowce/docs (screenshots/<name>.png, flowce_<name>.gif), 640x480.
Keys as in keys.py; in a GIF every key's screen is a frame, tN after a key shows it N/10 s (default 7), ! leaves it out."""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
import graphtest_core as G
from cemu import Emu,KB
from PIL import Image
from concurrent.futures import ThreadPoolExecutor
D=os.path.expanduser('~/Projects/flowce/docs/')
S={'steps_parts':'p:integrate(x*sin(x),x) enter w4 enter w5','steps_quadratic':'p:solve(x^2-2x-5=0,x) enter w4 enter w4 right','steps_limit':'p:limit(sin(3x)/x,x,0) enter w4 enter w4',
 'steps_system':'p:solve([2x+y=7,x-y=2],[x,y]) enter w4 enter w5','steps_desolve':"p:desolve(y'=x*y,x,y) enter w5 enter w5",
 'typing_integral':'p:integrate((x^2+1)/(sqrt(x+1)/(x+2)),x,pi/6,pi/2) left','steps_eval':'p:integrate(sin(x)/2,x,pi/6,pi/2) enter w4 enter w4 right','basel':'p:sum(1/n^2,n,1,inf) enter w5',
 'diverges':'p:integrate(1/x^2,x,-1,inf) enter w5','inequality':'p:sin(x)>1/2 enter w5','analyze':'p:analyze((x^2-1)/(x-2)) enter w9 graph w3','analyze_work':'p:analyze(x^3-3x) enter w8 right w1 right w1 enter w4',
 'menu_calculus':'window w1','prob_normal':'graph w1 7 w3','vectors':'graph w1 5 w1',
 'region':'p:solve([y<x+2,y>=x^2],[x,y]) enter w5 graph w1 1 w9','graph_points':'p:x^3-3x enter w3 graph w1 1 w6 zoom w3 4 w3'}
A={'steps':'t12 window t10 enter t8 xton t4 * t4 sin t4 xton t8 enter w3 t16 enter w4 t28 enter w1 t22 enter w1 t22 enter w1 t22 enter w1 t26',
 'compose':'y= t8 up t5 enter w1 t8 right t5 enter w1 t10 xton t3 ^ t3 2 t6 enter w1 t6 xton t3 + t3 1 t6 enter w1 t6 enter w1 t6 enter w3 t22 enter w4 t22 right w1 t22 right w1 t22 right w1 t26',
 'graph':'xton t3 ^ t3 3 t3 right t3 - t3 3 t3 xton t8 graph w1 t7 1 w6 t18 + w3 t10 - w3 t10 right w2 t8 left w2 t8 zoom w2 t16 clear w1! y= w2 t10 2nd! right w1 t14 2nd! right w1 t14 2nd! left w1! 2nd! left w1! 2nd! left w1 t14',
 'themes':'window w1 t10 clear! graph w1! 3 w1 t10 right w1 t9 down w1 t9 left w1 t9 down w1 t9 right w1 t9 down w1 t9 left w1 t9 down w1 t9 right w1 t9 down w1 t9'}
def go(n):
    e=Emu(image=f'{KB}/emu/states/{sys.argv[1]}.ce'); e.run(800); e.wait_idle(timeout=5000); f=f'tmp/pv-{n}.bmp'; F=[]; T=[]
    def shot(): e.cmd('screenshot '+os.path.abspath(f)); return Image.open(f).convert('RGB').resize((640,480),0)
    if n in A: F.append(shot()); T.append(700)
    for k in (S.get(n) or A[n]).split():
        if k[0]=='t' and k[1:].isdigit(): T[-1]=int(k[1:])*100; continue
        if k[0]=='w' and k.strip('!w').isdigit():
            e.run(int(k.strip('!w'))*1000)
            if n in A: F[-1]=shot()
        elif k.startswith('p:'): e.paste(k[2:].replace('~',' ')); e.run(400); continue
        else:
            e.cmd(f"key {k.strip('!')} 40"); G.settle(e,20000); e.run(200)
            if n in A: F.append(shot()); T.append(700)
        if k[-1]=='!' and n in A: F.pop(); T.pop()
    if n in S: e.run(1500); shot().quantize(64,dither=0).save(D+f'screenshots/{n}.png',optimize=True)
    else:
        p=Image.new('RGB',(640,480*len(F))); [p.paste(x,(0,480*i)) for i,x in enumerate(F)]; p=p.quantize(128 if n!='themes' else 256,dither=0)
        Q=[x.quantize(palette=p,dither=0) for x in F]; Q[0].save(D+f'flowce_{n}.gif',save_all=True,append_images=Q[1:],duration=T,loop=0,optimize=True)
    e.close(); os.remove(f)
if __name__=='__main__':
    with ThreadPoolExecutor(8) as p:
        for n,r in [(n,p.submit(go,n)) for n in sys.argv[2:] or [*S,*A]]:
            try: r.result()
            except Exception as x: print(n,x)
