"""stepsession.py <a> <b>: the steps pages of many problems one after another in one session (4 sessions per build): screens that differ, stuck or lost (3 pixels may differ: F5 draws the page whole)"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
from refcache import cached
D=f'{KB}/tmp/kl/'
L=[l.strip() for l in open('problems/steps_all.txt') if l.strip() and l[0]!='#']; L=[x for x in L if 'sin^4' not in x and '9+x^2)/x^2' not in x][:120]
polls=lambda e,P:int.from_bytes(e.peek(P,3),'little')
def go(a):
    st,s=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); P=map_symbol('_getkey_polls',mapfile=e.mapfile); e.run(800+int(os.environ.get('SHIFT','0'))); e.wait_idle(timeout=5000); R=[]
    for i,x in enumerate(L[s::4]):
        e.paste(x); ok=1; T=[]
        for _ in 0,1:
            e.key('enter'); c=polls(e,P)+10; t=0 # (10: FlowCE waits for keys again; the first poll may be the one that reads this enter, late after work done ahead)
            while t<95000 and polls(e,P)<c: e.run(20); t+=20
            ok&=t<95000; T.append(t); e.run(1200)
        for g in 0,1: # (until nothing moves for 1.5 s: the dots of "Working out the steps" turn 4 times a second, a photo after a fixed time caught them)
            if g: e.key('graph') # (build 23: F5, the long page; nothing in older builds)
            h=e.hash(); q=t=0
            while q<1500 and t<95000: e.run(100); t+=100; n=e.hash(); q=0 if n!=h else q+100; h=n
            ok&=t<95000
        f=f'{D}ss-{st}-{s}-{i}.bmp'; e.cmd('screenshot '+f); R.append((x,ok,T[1],open(f,'rb').read()))
        e.key('clear'); e.run(1000)
    e.close(); return R
N=[int(c) for c in os.environ.get('ONLY','0123')] # (the sessions to run; SHIFT=<ms>: another start time)
J=[(b,s) for b in sys.argv[1:3] for s in N]
with ThreadPoolExecutor(8) as p: R=list(p.map(lambda a:cached(a[0],(a[1],L),lambda:go(a)),J))
A=sum(R[:len(N)],[]); B=sum(R[len(N):],[]); W=[s for s,r in zip(N,R) for _ in r]
print(len(A),'problems; stuck',[x[0] for x in A if not x[1]],[x[0] for x in B if not x[1]],'; steps s',sum(x[2] for x in A)/1000,sum(x[2] for x in B)/1000,'; same page as the one before (not opened):',sum(a[3]==b[3] for R1 in R for a,b in zip(R1,R1[1:])))
for i,(a,b) in enumerate(zip(A,B)):
    if sum(x!=y for x,y in zip(a[3],b[3]))>9: print('differs:',W[i],a[0])
