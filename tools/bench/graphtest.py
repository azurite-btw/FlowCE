"""graphtest.py shots <state> <dir>: graph scenes, a screen after every key, given time to settle. graphtest.py taps <state>...: n quick taps in trace must end as n slow ones; ms for one tap."""
import sys,os; sys.path.insert(0, os.path.expanduser('~/Projects/flowce/tools/emu'))
from concurrent.futures import ThreadPoolExecutor
from cemu import Emu, KB
N={'x_var':'xton','f1':'y=','f2':'window','f3':'zoom','f4':'trace','f5':'graph'}
E={'sin':'sin x_var )','inv':'1 / x_var','tan':'tan x_var )','sq':'x_var ^ 2 right - 3','ln':'ln x_var )','sys':'x_var ^ 2 right + y'}
K='f1 right right left right up down right + right - left f1 left up + right f1 right 2nd right right right f1 right clear'
def start(st,x,off=0): # (off, SHIFT: another start time)
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000); e.run(200+off+int(os.environ.get('SHIFT','0')))
    for k in x.split()+['f5','enter']: e.cmd(f'key {N.get(k,k)} 30'); e.run(400)
    e.run(6000); return e # (past the battery read, 0.1 s deaf, a few s after the graph opens)
def settle(e,most=9000):
    h=e.hash(); q=t=last=0
    while t<most and q<1500:
        e.run(20); t+=20; g=e.hash()
        if g!=h: h=g; q=0; last=t
        else: q+=20
    return h,last
def shots(a): # (a press the harness stretched to 1 s, by the hardware timer: the scene again, shifted)
    st,d,n=a
    for tr in range(8):
        e=start(st,E[n]); e.run(7*tr); clk=lambda: int.from_bytes(e.peek(0xF20000,4),'little'); bad=False
        for i,k in enumerate(['']+K.split()):
            if k:
                c=clk(); e.cmd(f'keydown {N.get(k,k)}'); e.run(30); e.cmd(f'keyup {N.get(k,k)}')
                if ((clk()-c)&0xffffffff)/32.768>80: bad=True; break
                settle(e)
            e.cmd(f'screenshot {os.path.abspath(d)}/{n}-{i:02d}-{k}.bmp'.replace('+','plus').replace('--','-minus-'))
        e.close()
        if not bad: return n,tr
    return n,'NO CLEAN RUN'
def taps(a):
    st,n,mode=a; r=[]
    for gap,hold in ((3000,30),(300,30),(300,120),(200,60),(500,60),(700,200)):
        e=start(st,E[n])
        if mode: e.cmd('key y= 30'); settle(e)
        for i in range(5): e.cmd(f'key right {hold}'); e.run(gap)
        h,_=settle(e)
        if gap==3000: ref=h
        r.append((gap,hold,h==ref)); e.close()
    e=start(st,E[n]); 
    if mode: e.cmd('key y= 30'); settle(e)
    e.cmd('key right 30'); settle(e); e.cmd('key right 60'); one=settle(e)[1]+60; e.close()
    return st,n,'trace' if mode else 'pan',one,[x[:2] for x in r if not x[2]]
if sys.argv[1]=='shots':
    os.makedirs(sys.argv[3],exist_ok=True)
    with ThreadPoolExecutor(6) as p: print(sys.argv[2],'retries',list(p.map(shots,[(sys.argv[2],sys.argv[3],n) for n in sys.argv[4:] or E if n!='sys'])))
else:
    with ThreadPoolExecutor(12) as p:
        for x in p.map(taps,[(s,n,m) for s in sys.argv[2:] for n in('sin','inv','sq') for m in (1,0)]): print(x[0],x[1],x[2],'one tap settles in',x[3],'ms; 5 taps ended elsewhere at (gap, hold):',x[4])
