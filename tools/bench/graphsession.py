"""graphsession.py <state> <dir>: 60 graphs of every kind one after another in one session, keys pressed while they draw, then a sum: it must still work"""
import sys; from graphtest_core import *
from PIL import Image
F=['x^3+y^3=6x*y','sin(x)','x^2+y^2=25','1/x','plotpolar(1+cos(t),t,0,2*pi)','(x^2+y^2)^2=18*(x^2-y^2)','[sin(x),x^2/4]','plotparam([cos(3t),sin(2t)],t,0,2*pi)','cos(x)*cos(y)=0.3','plotfield(x-y,[x,y])']
def go(a):
    st,o=a; log=[]
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800+o*31); e.wait_idle(timeout=5000)
    for r in range(20):
        f=F[(r+5*o)%10]; e.paste(f)
        if 'plot' not in f: e.cmd('key graph 60'); e.run(1200)
        e.cmd('key enter 60'); e.run(2500)
        for k in ('right','+','y=','left','up','-','trace','clear'): e.cmd(f'key {k} 60'); e.run(350+90*(r%5))
        e.run(3000); e.cmd(f'screenshot {sys.argv[2]}/{st}-{o}-{r}-a.bmp')
        for q in range(3):
            e.cmd('key clear 60'); e.run(1300); e.cmd(f'screenshot {sys.argv[2]}/{st}-{o}-{r}-{q}.bmp')
            if Image.open(f'{sys.argv[2]}/{st}-{o}-{r}-{q}.bmp').convert('RGB').getpixel((100,200))==(255,255,255) and Image.open(f'{sys.argv[2]}/{st}-{o}-{r}-{q}.bmp').convert('RGB').getpixel((200,20))[0]<120: log.append((r,f,'clear',q)); e.close(); return a,log
    e.paste('integrate(x*sin(x),x)'); e.cmd('key enter 60'); e.run(9000); e.cmd(f'screenshot {sys.argv[2]}/{st}-s{o}.bmp'); e.close(); return a,log
with ThreadPoolExecutor(10) as p:
    for r in p.map(go,[(st,o) for st in sys.argv[1].split(',') for o in range(5)]): print(r)
