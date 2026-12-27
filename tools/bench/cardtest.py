"""cardtest.py <state>: the steps one at a time: the first screen, shown early, must be the one drawn once all is laid out; right to the
answer and back left must show the same screens; ms per step. A press the emulator's clock
stretched skips screens: allowed, a screen that is another one is not (SHIFT=<ms>: another start time; Q=<problem>: that one only; ONLY=025: those of the list; ANA=1: analyses)"""
import sys,os,difflib;  import graphtest_core as G
from cemu import Emu,KB
from concurrent.futures import ThreadPoolExecutor
D=os.path.expanduser('~/Projects/flowce-bench/tmp/'); st=sys.argv[1]
Q=['integrate(x^2*exp(x),x)','integrate(x^2/(x^2+x+1)^2,x)','(x^3-1)/(x-1)','solve(x^2-5x+6=0,x)','diff(x^2*sin(x),x)','integrate(1/(x^2-1),x)','limit(sin(x)/x,x=0)','2x+3<7']
if 'ANA' in os.environ: Q=['analyze(%s)'%f for f in ('x^3-3x','1/(x^2-1)','sin(x)','x*exp(x)','(x^3+1)/(x^2-4)','sqrt(4-x^2)','ln(x)/x','x^4-8x^2+3')]
ONLY=os.environ.get('ONLY','')
if ONLY: Q=[Q[int(c)] for c in ONLY]
if 'Q' in os.environ: Q=[os.environ['Q']]
def go(a):
    i,x=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800+int(os.environ.get('SHIFT','0'))); e.wait_idle(timeout=5000); e.paste(x); e.key('enter'); G.settle(e,20000); e.run(1000)
    if x[:7]!='analyze': e.key('enter'); G.settle(e,20000)
    e.run(12000)
    f=f'{D}card{i}-{os.getpid()}.bmp'; T=[]
    def shot():
        e.cmd('screenshot '+f); b=open(f,'rb').read()
        from PIL import Image
        return Image.open(f).convert('RGB').crop((0,0,280,240)).tobytes()
    def go(k): e.cmd(f'key {k} 30'); t=G.settle(e,5000)[1]+30; return t
    S=[shot()]
    for _ in range(40):
        T.append(go('right')); s=shot()
        if s==S[-1]: T.pop(); break
        S.append(s)
    B=[shot()]
    for _ in S[1:]: go('left'); B.append(shot())
    e.close(); os.remove(f); return x,len(S),[o[1:] for o in difflib.SequenceMatcher(None,S,B[::-1],False).get_opcodes() if o[0]=='replace'],sum(T)//max(1,len(T)),T if 'Q' in os.environ else max(T+[0])
with ThreadPoolExecutor(8) as p:
    for r in p.map(go,enumerate(Q)): print('%-32s %2d screens, wrong %s, ms a step %d, worst %s'%r)
# quick presses: 6 rights in steps with large fractions must all count (a hold in the emulator's clock may add some)
PRESS=int(os.environ.get('PRESS','90'))
def fast(g):
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800+int(os.environ.get('SHIFT','0'))); e.wait_idle(timeout=5000); e.paste('integrate(x^2/(x^2+x+1)^2,x)'); e.key('enter'); G.settle(e,20000); e.run(1000); e.key('enter'); e.run(36000)
    f=f'{D}fast{g}-{os.getpid()}.bmp'; H=[]
    from PIL import Image
    def shot(): e.cmd('screenshot '+f); return Image.open(f).convert('RGB').crop((0,0,280,240)).tobytes()
    for _ in range(6): e.cmd(f'key right {PRESS}'); e.run(g)
    e.run(3000); a=shot()
    for _ in range(9): e.cmd('key left 30'); G.settle(e,5000)
    H.append(shot())
    for _ in range(9): e.cmd('key right 30'); G.settle(e,5000); H.append(shot())
    e.close(); os.remove(f); return g,H.index(a) if a in H else None
if not ONLY and 'Q' not in os.environ and 'ANA' not in os.environ:
    with ThreadPoolExecutor(4) as p: print('6 quick rights (ms between, steps moved):',list(p.map(fast,[60,120,200,400])))
