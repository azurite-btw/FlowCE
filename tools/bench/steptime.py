"""steptime.py <state> <problem> [problem...]: time on the calculator between changes of the steps search's budget (one per integrand tried, 2 per substitution candidate); read it beside the PC's STEPDBG=1 trace"""
import os,re,sys; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
st=sys.argv[1]; mf=f'{KB}/emu/states/{st}.map'; sy=lambda n:map_symbol(n,mapfile=mf)
PO,BU,ML,FP=sy('_getkey_polls'),sy('__ZL7budget_'),sy('__ZL7maxlev_'),sy('_focus_phase')
def go(x):
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); o=[]
    try:
        e.run(800); e.wait_idle(timeout=5000); e.paste(x); e.key('enter'); c=e.peek(PO,3); t=0
        while t<60000 and e.peek(PO,3)==c: e.run(20); t+=20
        e.run(300); e.key('enter'); c=e.peek(PO,3); t=0; last=None; t0=0
        while t<90000 and e.peek(PO,3)==c:
            e.run(20); t+=20; k=(e.peek(FP,1)[0],int.from_bytes(e.peek(BU,3),'little',signed=True),e.peek(ML,1)[0])
            if k!=last:
                if last and t-t0>=300: o.append(f'{t-t0:6} ms  phase {last[0]} budget {last[1]} maxlev {last[2]}')
                last=k; t0=t
    finally: e.close()
    return x+f'   {t} ms\n'+'\n'.join(o)
with ThreadPoolExecutor(6) as p: [print(r,flush=True) for r in p.map(go,sys.argv[2:])]
