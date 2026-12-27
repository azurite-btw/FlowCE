"""reader/session.py <state>...: stores values of many kinds, leaves the app, opens it again and shows them (shots/session.png, a row a build)"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
SET=['f(x):=x^2+sin(x)','[1,2,3]=>l','[[1,2],[3,4]]=>m','x^2-3x=>p','{1,2}=>s','sqrt(2)+1/3=>r','2.5e-7=>d','"a b"=>t','piecewise(x<0,1,x^2)=>w','x=1..3=>v','3+2i=>c','-inf=>n','g(x,y):=x*y+1','rootof([1,0,-3,1])=>q','set[1,2]=>z','x->x^3=>h']
GET=['1+1','[l,m,p,s]','[r,d,t]','[w,v,c]','[n,q,z]','[f(3),g(2,3),h(2)]']
def go(st):
    e=Emu(image=f'{KB}/emu/states/{st}.ce',shotdir=f'{KB}/tmp'); e.run(800); e.wait_idle(timeout=5000)
    for x in SET: e.paste(x); e.key('enter'); e.wait_idle(timeout=8000); e.run(300)
    e.key('clear'); e.run(500); e.cmd('key 2nd 60'); e.run(150); e.cmd('key mode 60'); e.run(4000); e.key('clear'); e.key('apps'); e.run(1000); e.cmd('key 2 60'); e.run(3000); e.wait_idle(timeout=8000); R=[]
    for i,x in enumerate(GET): e.key('clear'); e.paste(x); e.key('enter'); e.wait_idle(timeout=8000); e.run(500); R.append(e.shot(f'ses_{st}_{i}',1))
    return R
S=sys.argv[1:]; P=list(ThreadPoolExecutor(4).map(go,S)); im=[[Image.open(p) for p in r] for r in P]; w,h=im[0][0].size
o=Image.new('RGB',((w+4)*len(GET),(h+4)*len(S)),'red')
for j,r in enumerate(im):
    for i,x in enumerate(r): o.paste(x,(i*(w+4),j*(h+4)))
o.save(f'{KB}/shots/session.png'); [os.remove(p) for r in P for p in r]
print([a.tobytes()==b.tobytes() for a,b in zip(im[0],im[-1])])
