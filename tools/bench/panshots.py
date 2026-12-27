"""panshots.py <a> <b> <graph>...: time from each key (moves, a zoom) to the last change of the screen, looked at every 100 ms; the pixels that differ between the two builds; shots/pan.png"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB
from PIL import Image,ImageChops
from concurrent.futures import ThreadPoolExecutor
F=sys.argv[3:]; D=f'{KB}/tmp'; K=['right','right','up','left','down','+','right']
def go(a):
    n,(st,f)=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000); e.paste(f)
    e.cmd('key graph 30'); e.run(600); e.cmd('key enter 30'); e.run(22000 if 'sin(x' in f else 6000); im=[]; o=[]; p=f'{D}/pan2-{n}.bmp'
    def shot(): e.cmd('screenshot '+p); return Image.open(p).convert('RGB').copy()
    for k in K:
        e.cmd(f'key {k} 30'); old=shot(); last=0
        for t in range(1,161 if 'sin(x' in f else 41):
            e.run(100); q=shot()
            if q.tobytes()!=old.tobytes(): last=t*100
            old=q
        o.append(last); im.append(old)
    os.remove(p); e.close(); return o,im
J=[(s,f) for f in F for s in sys.argv[1:3]]
with ThreadPoolExecutor(10) as x: R=list(x.map(go,enumerate(J)))
W=Image.new('RGB',(330*4,250*len(J)))
for n,((s,f),(o,im)) in enumerate(zip(J,R)):
    d=''
    if n&1: d=' | pixels that differ '+' '.join(str(sum(1 for q in ImageChops.difference(a,b).getdata() if max(q)>60)) for a,b in zip(R[n-1][1],im))
    print(f'{s:5s} {f:18s}',*o,d)
    for i,k in enumerate((1,2,3,6)): W.paste(im[k],(330*i,250*n))
W.save(f'{KB}/shots/pan.png')
