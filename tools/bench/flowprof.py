#!/usr/bin/env python3
"""flowprof.py <state> <keys, commas; the last one is timed> <ms> [step]: inclusive and self time by function from the last key's press on, sampled every <step> ms (PASTE=<text>: typed first; a key wN waits N s)"""
import sys,os,re,bisect,collections,subprocess
sys.path.insert(0, os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu, KB, map_symbol
st,keys,ms=sys.argv[1],sys.argv[2].split(','),int(sys.argv[3]); step=int(sys.argv[4]) if len(sys.argv)>4 else 2
e=Emu(image=f'{KB}/emu/states/{st}.ce'); syms=[]
for l in open(e.mapfile,errors='replace'):
    p=l.split()
    if len(p)>=3 and p[1]=='=' and re.fullmatch('[0-9A-Fa-f]{6}',p[2]) and not p[0].startswith('___len') and p[0]!='__app_version': syms.append((int(p[2],16),p[0]))
syms.sort(); A=[a for a,_ in syms]; LO=map_symbol('__start',mapfile=e.mapfile)-0x1000; HI=map_symbol('app.signature',mapfile=e.mapfile) or 0x3B0000
fn=lambda a: syms[bisect.bisect_right(A,a)-1][1] if LO<=a<HI or a>=0xD00000 else '(OS)'
CALLS={0xCD,0xC4,0xCC,0xD4,0xDC,0xE4,0xEC,0xF4,0xFC}; oc={}
def ret(v):
    if v not in oc: oc[v]=e.peek(v-4,1)[0] in CALLS
    return oc[v]
e.run(800); e.wait_idle(timeout=5000)
if 'PASTE' in os.environ: e.paste(os.environ['PASTE']); e.run(400)
for k in keys[:-1]:
    if k[0]=='w' and k[1:].isdigit(): e.run(int(k[1:])*1000)
    else: e.key(k); e.run(900)
top=map_symbol('_flowce_stack_top',mapfile=e.mapfile)
R=re.compile(r'pc=([0-9A-F]+)'); P=re.compile(r'sp=([0-9A-F]+)'); I,Sf=collections.Counter(),collections.Counter(); first,last={},{}
e.cmd(f'keydown {keys[-1]}')
for t in range(0,ms,step):
    e.run(step)
    if t==60 or step>60: e.cmd(f'keyup {keys[-1]}')
    r=e.cmd('regs'); pc=int(R.search(r).group(1),16); sp=int(P.search(r).group(1),16); tp=int.from_bytes(e.peek(top,3),'little')
    n=min(tp-sp,12000) if 0<tp-sp<60000 else 0; b=b''.join(e.peek(sp+i,min(4096,n-i)) for i in range(0,n,4096)); seen={fn(pc)}; own=fn(pc)
    for i in range(len(b)-2):
        v=b[i]|b[i+1]<<8|b[i+2]<<16
        if LO<=v<HI and ret(v):
            f=fn(v)
            if own=='(OS)': own='(OS) < '+f
            seen.add(f)
    Sf[own]+=step
    for f in seen: I[f]+=step; first.setdefault(f,t); last[f]=t
e.close()
D=lambda s: subprocess.run(['c++filt','-_'],input='\n'.join(s),capture_output=True,text=True).stdout.split('\n')
for h,C in (('inclusive',I),('self',Sf)):
    q=C.most_common(45 if C is I else 28); print(h)
    for (k,v),n in zip(q,D([k for k,_ in q])): print(f'{v:6d} {n[:90]}'+(f'   [{first[k]}..{last[k]}]' if C is I else ''))
