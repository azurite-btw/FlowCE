"""regiontest.py <state>: ten systems of inequalities graphed: is each pixel tinted where they hold? A few differ under number labels and
on dashed lines (under 3%); more is a fault. (~1 min)"""
import sys,os,re,struct; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu')); sys.path.insert(0,os.path.expanduser('~/Projects/flowce-bench'))
import graphtest_core as G
from cemu import Emu,KB,map_symbol
from PIL import Image
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
st=sys.argv[1]; mf=f'{KB}/emu/states/{st}.map'; T=open(mf).read(); A={n:int(re.search(r'^\S*%s\S* = ([0-9A-F]+)$'%n,T,re.M).group(1),16) for n in ('ZL3vx0','ZL3vx1','ZL3vy0','ZL3vy1')}
Q=['[y<-2,x^2-y>=0]','[x+y<=4,x>=0,y>=0]','[x^2+y^2<9,y>x]','[x*y<2,x^2+y^2<16]','[x^3+y^3<6*x*y,y>0]','[y<1/x,y>0]','[y^2>x,x<5,y<4]','[y>sin(x),y<2]','[y<sqrt(x),y>x-3]','[x^2+4*y^2>16,x^2+y^2<25,y>-2]']
def ev(s,x,y):
    import math
    s=s.replace('^','**')
    try: return eval(s,{'x':x,'y':y,'sin':math.sin,'sqrt':math.sqrt})
    except (ValueError,ZeroDivisionError): return False
def go(a):
    n,q=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000); e.paste(f'plot({q})'); e.cmd('key enter 40'); G.settle(e,40000); e.run(9000)
    if n%2: e.cmd('key right 40'); G.settle(e,40000); e.cmd('key up 40'); G.settle(e,40000)
    e.run(1500); f=f'{KB}/shots/tint{n}.bmp' if os.path.isdir(f'{KB}/shots') else os.path.expanduser('~/Projects/flowce-bench')+f'/shots/tint{n}.bmp'
    e.cmd('screenshot '+f); v=[struct.unpack('<f',bytes(e.peek(A[k],4)))[0] for k in ('ZL3vx0','ZL3vx1','ZL3vy0','ZL3vy1')]; e.close()
    I=Image.open(f).convert('RGB'); W,H=I.size; os.remove(f); c=q[1:-1].split(','); bad=tot=0; ex=None
    GT,GB=16,218
    def m(px,py): return all(ev(i,v[0]+px*(v[1]-v[0])/319,v[3]-(py-GT)*(v[3]-v[2])/(GB-GT-1)) for i in c)
    for px in range(8,312,7):
        for py in range(GT+8,GB-8,6):
            t=m(px,py)
            if any(m(px+dx,py+dy)!=t for dx in (-6,0,6) for dy in (-6,0,6)): continue
            r,g,b=I.getpixel((px,py)); tint=(b-r>14 and r>200); bgc=(b-r<=14 and r>235)
            if not tint and not bgc: continue
            tot+=1
            if tint!=t: bad+=1; ex=ex or (px,py,(r,g,b),t)
    return q,tot,bad,ex,[round(z,2) for z in v]
with ThreadPoolExecutor(5) as p:
    for r in p.map(go,enumerate(Q)): print('ok  ' if r[2]<.03*r[1] else 'BAD ',*r)
