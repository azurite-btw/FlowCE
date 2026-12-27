#!/usr/bin/env python3
"""uishots.py <state> <outdir>: walks through the interface and saves the settled screen after every key. uishots.py cmp <dir1> <dir2>: the screens that differ."""
import sys,os,glob
sys.path.insert(0, os.path.expanduser('~/Projects/flowce/tools/emu'))
from concurrent.futures import ThreadPoolExecutor
SC={
 'm1':'f1 down down right up 2 clear f1 enter clear clear f1 f2 f3 f4 f5 clear',
 'm2':'f2 down right down down up left clear f2 2 clear clear f2 1 x_var ) clear',
 'm3':'f3 down down down up clear f4 right right down clear f5 down down down clear',
 'm4':'math down down down right clear mode down down up clear 2nd clear alpha clear alpha clear 2nd f1 clear 2nd f3 clear alpha f2 clear',
 'typ':'1 / x_var ^ 2 right right + sin x_var ) right + 2nd * 5 right left left left del del del clear',
 'hist':'1 + 1 enter 2 / 3 enter f4 clear 2nd ^ enter x_var ^ 2 enter up up up up down left right enter clear clear f4 clear',
 'long':'2 x x_var ^ 3 right + 5 x x_var ^ 2 right - 4 x x_var + 7 + 1 2 3 + 4 5 + 6 7 8 9 + 1 1 1 f2 clear enter up up f1 clear clear',
 'steps':'x_var ^ 2 enter enter down down clear f2 clear f1 1 clear clear',
 'answ':'f2 1 x_var ^ 2 enter f4 f4 f2 clear enter clear enter down clear clear',
 'pick':'f2 2 clear clear f2 1 x_var right enter f1 1 clear 1 + 2 enter up up f3 1 clear f2 0 clear clear f4 5 9 right clear mode 9 clear clear f5 1 clear clear 2nd f1 2 clear f2 enter clear math 3 clear clear',
 'form':'f2 0 1 clear clear clear f2 0 enter x_var ^ 2 down clear clear f2 7 clear f1 7 clear',
 'theme':'f5 down down enter down down enter clear f2 clear 1 / 2 enter f1 clear' }
N={'x_var':'xton','f1':'y=','f2':'window','f3':'zoom','f4':'trace','f5':'graph','x':'*'}
def go(a):
    from cemu import Emu, KB
    st,d,n=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800+int(os.environ.get('SHIFT','0'))); e.wait_idle(timeout=5000)
    for i,k in enumerate(SC[n].split()):
        e.cmd(f'key {N.get(k,k)} 40'); e.run(2600 if k=='enter' else 1010); e.cmd(f'screenshot {d}/{n}-{i:02d}-{k.replace("/","div").replace("*","mul")}.bmp')
    e.close()
if sys.argv[1]=='cmp':
    a,b=({os.path.basename(f):open(f,'rb').read() for f in glob.glob(d+'/*.bmp')} for d in sys.argv[2:4])
    bad=0
    for k in sorted(a):
        x,y=a[k],b.get(k,b'')
        if x!=y:
            bad+=1; o=int.from_bytes(x[10:14],'little'); p=[(i-o)//3 for i in range(o,min(len(x),len(y)),3) if x[i:i+3]!=y[i:i+3]]
            if p: print(k,len(p),'px, rows',239-max(q//320 for q in p),'-',239-min(q//320 for q in p),'cols',min(q%320 for q in p),'-',max(q%320 for q in p))
    print(len(a),'screens,',bad,'differ')
else:
    os.makedirs(sys.argv[2],exist_ok=True); SC={n:SC[n] for n in sys.argv[3:] or SC}
    with ThreadPoolExecutor(6) as p: list(p.map(go,[(sys.argv[1],os.path.abspath(sys.argv[2]),n) for n in SC]))
    print(len(glob.glob(sys.argv[2]+'/*.bmp')),'screens')
