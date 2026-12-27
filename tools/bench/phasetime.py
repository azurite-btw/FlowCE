"""phasetime.py <state> <problem>...: ms spent in each focus_phase between Enter for the steps and the page being ready, in order; and when the screen changed
(130 worked out, 133-137 their text and layout, 138 the first screen, 132 laid out)"""
import os,sys; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
st=sys.argv[1]; mf=f'{KB}/emu/states/{st}.map'; PO,FP=(map_symbol(n,mapfile=mf) for n in ('_getkey_polls','_focus_phase'))
def go(x):
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000); e.paste(x); e.key('enter'); c=e.peek(PO,3); t=0
    while t<60000 and e.peek(PO,3)==c: e.run(20); t+=20
    e.run(1500); e.key('enter'); c=e.peek(PO,3); t=0; L=[]; h=e.hash(); D=[]
    while t<60000 and e.peek(PO,3)==c:
        e.run(10); t+=10; p=e.peek(FP,1)[0]
        if L and L[-1][0]==p: L[-1][1]+=10
        else: L.append([p,10])
        k=e.hash()
        if k!=h: D.append(t); h=k
    e.close(); T={}
    for p,m in L: T[p]=T.get(p,0)+m
    return f'{st} {x}: {t} ms; by phase '+' '.join(f'{p}:{m}' for p,m in T.items())+'\n   order '+' '.join(f'{p}:{m}' for p,m in L if m>=40)+'\n   screen changed at '+' '.join(map(str,D[:14]))
with ThreadPoolExecutor(8) as p:
    for r in p.map(go,sys.argv[2:]): print(r,flush=True)
