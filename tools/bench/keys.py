"""keys.py <out> "<state>|<keys>"...: types on the emulator, one screen for each argument, tiled 4 a row in shots/<out>.png.
Keys: enter up down left right clear 2nd..., F1-F5 are y= window zoom trace graph; p:<text> pastes (~ for a space), wN waits N s.
keys.py a "dev|p:x^2+1=0 enter w4 enter w6" "v17|p:x^2+1=0 enter w4 enter w6"   (~1 min at most: 8 screens at once)"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu')); sys.path.insert(0,os.path.expanduser('~/Projects/flowce-bench'))
import graphtest_core as G
from cemu import Emu,KB
from PIL import Image
D=os.path.expanduser('~/Projects/flowce-bench/shots'); out=sys.argv[1]; I=[]
def go(a):
    n,sp=a; st,ks=sp.split('|',1); e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000)
    for k in ks.split():
        if k[0]=='w' and k[1:].isdigit(): e.run(int(k[1:])*1000); continue
        if k.startswith('p:'): e.paste(k[2:].replace("~"," ")); e.run(400); continue
        e.cmd(f'key {k} 40'); G.settle(e,20000); e.run(300)
    e.run(1500); f=f'{D}/{out}-{n}.bmp'; e.cmd('screenshot '+f); e.close(); i=Image.open(f).convert('RGB'); os.remove(f); return i
from concurrent.futures import ThreadPoolExecutor
with ThreadPoolExecutor(8) as p: I=list(p.map(go,enumerate(sys.argv[2:])))
c=4; o=Image.new('RGB',(324*c,244*((len(I)+c-1)//c)),'red')
for n,i in enumerate(I): o.paste(i,((n%c)*324,(n//c)*244))
o.save(f'{D}/{out}.png')
