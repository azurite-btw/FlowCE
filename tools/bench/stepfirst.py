"""stepfirst.py <state> <problem>...: ms from Enter to the first screen of the steps, and to the page being ready for keys"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
st=sys.argv[1]; mf=f'{KB}/emu/states/{st}.map'; PO,FP=(map_symbol(n,mapfile=mf) for n in ('_getkey_polls','_focus_phase'))
def go(x):
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000); e.paste(x); e.key('enter'); c=e.peek(PO,3); t=0
    while t<60000 and e.peek(PO,3)==c: e.run(20); t+=20
    e.run(300); e.key('enter'); c=e.peek(PO,3); t=0; f=s=None
    while t<120000 and e.peek(PO,3)==c:
        e.run(10); t+=10; p=e.peek(FP,1)[0]
        if p==138: s=1
        elif s and f is None and p in (133,134,135,136,137): f=t
    e.close(); return x,f or t,t
with ThreadPoolExecutor(8) as p:
    for x,f,t in p.map(go,sys.argv[2:]): print(f'{x:44} first screen {f:6d}   ready {t:6d}')
