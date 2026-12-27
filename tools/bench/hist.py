"""Self time by address over many problems: hist.py <state> <problem file> <out> [IV_ms=3] [T_s=12]"""
import os,re,sys
sys.path.insert(0, os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu, KB, map_symbol
state,pf,out=sys.argv[1:4]; IV=int(sys.argv[4]) if len(sys.argv)>4 else 3; T=int(sys.argv[5]) if len(sys.argv)>5 else 12
pcs={}
for x in [l.strip() for l in open(pf) if l.strip() and l[0]!='#']:
    e=Emu(image=f'{KB}/emu/states/{state}.ce'); P=map_symbol('_getkey_polls',mapfile=e.mapfile)
    e.run(800); e.wait_idle(timeout=5000); e.paste(x); e.key('enter'); c=e.peek(P,3); t=0
    while t<T*1000:
        e.run(IV); t+=IV; pc=int(re.search(r'pc=([0-9A-F]+)',e.cmd('regs')).group(1),16); pcs[pc]=pcs.get(pc,0)+1
        if e.peek(P,3)!=c: break
    e.close()
open(out,'w').write('\n'.join(f'{p:06X} {n}' for p,n in sorted(pcs.items()))+'\n')
