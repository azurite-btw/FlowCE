#!/usr/bin/env python3
"""pcprof.py <state> <keys> <symbol> <from ms> <to ms>: the addresses inside one function where the time goes after the last key"""
import sys,os,re,collections
sys.path.insert(0, os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu, KB
st,keys,sym,a,b=sys.argv[1],sys.argv[2].split(','),sys.argv[3],int(sys.argv[4]),int(sys.argv[5])
e=Emu(image=f'{KB}/emu/states/{st}.ce'); A=sorted((int(p[2],16),p[0]) for p in (l.split() for l in open(e.mapfile,errors='replace')) if len(p)>=3 and p[1]=='=' and re.fullmatch('[0-9A-Fa-f]{6}',p[2]))
i=[k for k,(x,n) in enumerate(A) if sym in n][0]; lo=A[i][0]; hi=next(x for x,n in A[i:] if x>lo)
e.run(500)
for k in keys[:-1]: e.key(k); e.run(900)
e.cmd(f'key {keys[-1]} 60'); e.run(a-60); C=collections.Counter(); t=a
while t<b:
    e.run(1); t+=1; pc=int(re.search(r'pc=([0-9A-F]+)',e.cmd('regs')).group(1),16)
    if lo<=pc<hi: C[pc-lo]+=1
print(sym,hex(lo),hi-lo,'B',sum(C.values()),'ms'); print(' '.join(f'+{k:x}:{v}' for k,v in sorted(C.items())))
