"""graphpix.py <a> <b>: 26 graphs on two builds, opened, panned, zoomed and traced; the pixels that differ after each key (a screen caught by a stretched press: tried again)"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from concurrent.futures import ThreadPoolExecutor
from cemu import Emu,KB
from PIL import Image,ImageChops
F=['x^2-3','x^3-3x','x^5/20-x^3+x','sin(x)','tan(x)','10sin(3x)','(x^2-1)/(x-2)','1/x','sqrt(25-x^2)','x*exp(-x)','ln(x)','abs(x-1)','floor(x)','[sin(x),x^2/4]','x^2+y^2=25','x=3','y<-2','[y<x+1,y>=x^2-4]','x^3+y^3=6x*y','plotparam([cos(3t),sin(2t)],t,0,2*pi)','plotpolar(1+cos(t),t,0,2*pi)','100x^2+x^6','plotfield(x-y,[x,y])','plotparam([tan(t),t],t,-3,3)','plotpolar(2sin(3t),t,0,pi)','sin(x)/100']
K=['','right','up','+','+','-','y=','right','right','left']
O=os.path.expanduser('~/Projects/flowce-bench/tmp/kl')
def go(a):
    st,i,tr=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800+211*tr); e.wait_idle(timeout=5000); e.paste(F[i]); e.cmd('key graph 30'); e.run(600); e.cmd('key enter 30'); e.run(5500)
    R=[]; clk=lambda:int.from_bytes(e.peek(0xF20000,4),'little')
    for n,k in enumerate(K):
        ok=True
        if k: c=clk(); e.cmd('key '+k+' 30'); ok=((clk()-c)&0xffffffff)/32.768<100; e.run(2600)
        p=f'{O}/{st}-{i}-{tr}-{n}.bmp'; e.cmd('screenshot '+p); R.append(p)
        if not ok: break
    e.close(); return a,R
S=sys.argv[1:3]; J=[(s,i,t) for t in (0,1) for i in range(len(F)) for s in S]
with ThreadPoolExecutor(14) as p: D=dict(p.map(go,J))
bad=0
for i,f in enumerate(F):
    o=[]
    for n,k in enumerate(K):
        best=None
        for ta in (0,1):
            for tb in (0,1):
                A,B=D[(S[0],i,ta)],D[(S[1],i,tb)]
                if n<len(A) and n<len(B):
                    d=ImageChops.difference(Image.open(A[n]).convert('RGB'),Image.open(B[n]).convert('RGB')); m=sum(1 for q in d.getdata() if q!=(0,0,0)); mx=max(max(x) for x in d.getextrema())
                    if best is None or m<best[0]: best=(m,mx,A[n],B[n])
        o.append('%s:%s'%(k or 'open','?' if best is None else best[0])); bad+=bool(best and best[0])
    print('%-42s'%f,' '.join(o),flush=True)
print(bad,'screens differ')
