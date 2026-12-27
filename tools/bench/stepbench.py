"""stepbench.py <state> <file> <out>: per problem, ms from Enter on the answer to the finished steps page, split by focus_phase
(pre: parse, problem, waiting screen; 130 steps worked out; 133 their text; 134 layout; 131/132 the rest, drawing)"""
import sys,os,time; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
st,fn,out=sys.argv[1:4]; L=[l.strip() for l in open(fn) if l.strip() and l[0]!='#']
def go(x):
    e=None
    try:
        e=Emu(image=f'{KB}/emu/states/{st}.ce'); P=map_symbol('_getkey_polls',mapfile=e.mapfile); F=map_symbol('_focus_phase',mapfile=e.mapfile)
        e.run(800); e.wait_idle(timeout=5000); e.paste(x)
        def enter(lim,split):
            e.key('enter'); c=e.peek(P,3); t=0; o={}
            while t<lim:
                e.run(10); t+=10
                if split: p=e.peek(F,1)[0]; o[p]=o.get(p,0)+10
                if e.peek(P,3)!=c: return t,o
            return None,o
        a,_=enter(60000,0)
        if a is None: return x,None,None,{}
        e.run(300); s,o=enter(90000,1); return x,a,s,o
    except Exception as ex: return x,None,None,{'err':str(ex)[:80]}
    finally:
        if e: e.close()
t0=time.time()
with ThreadPoolExecutor(int(os.environ.get('JOBS','10'))) as p: R=list(p.map(go,L))
with open(out,'w') as f:
    for x,a,s,o in R: f.write(f'{x}\t{a}\t{s}\t{o}\n')
ok=[r for r in R if r[2]]; T={}
for _,_,_,o in ok:
    for k,v in o.items(): T[k]=T.get(k,0)+v
print(st,len(ok),'of',len(R),'timed; answers',sum(r[1] for r in ok)/1000,'s; steps',sum(r[2] for r in ok)/1000,'s; by phase',dict(sorted(T.items(),key=lambda k:-k[1])),'wall %.0f s'%(time.time()-t0))
