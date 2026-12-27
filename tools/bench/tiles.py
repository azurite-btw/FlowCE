"""tiles.py <state> <out.png> <problem>...: the answer page of each problem, five a row (a missed Enter shows the typed line: again)"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from concurrent.futures import ThreadPoolExecutor
from cemu import Emu,KB
from PIL import Image
st,out=sys.argv[1:3]; Q=sys.argv[3:]
def go(a):
    i,q=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000); e.paste(q); e.run(300); e.key('enter'); e.run(500); e.wait_idle(timeout=12000); e.run(900)
    p=f'{KB}/tmp/tile{os.getpid()}-{i}.bmp'; e.cmd('screenshot '+p); e.close(); return p
with ThreadPoolExecutor(12) as p: P=list(p.map(go,enumerate(Q)))
n=5; W=Image.new('RGB',(324*n,244*((len(P)+n-1)//n)),'red')
for i,p in enumerate(P): W.paste(Image.open(p).convert('RGB'),(324*(i%n),244*(i//n))); os.remove(p)
W.save(out)
