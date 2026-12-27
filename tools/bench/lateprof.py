"""lateprof.py <state> <problem> <names regex>: every 5 s of a steps page being built, which of the named functions are on the stack (return addresses after a call only)"""
import os,re,sys,bisect; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
st,x,rx=sys.argv[1:4]; mf=f'{KB}/emu/states/{st}.map'; S=[]
for l in open(mf,errors='replace'):
    p=l.split()
    if len(p)>=3 and p[1]=='=' and re.fullmatch('[0-9A-Fa-f]{6}',p[2]) and int(p[2],16)<0xD00000 and not p[0].startswith('___') and p[0]!='__app_version': S.append((int(p[2],16),p[0]))
S.sort(); A=[a for a,_ in S]; PO=map_symbol(mf,'_focus_page_open') if 0 else None
u=lambda b,i=0:int.from_bytes(b[i:i+3],'little')
sy=lambda n:map_symbol(n,mapfile=mf)
HK,TK,PO,FP=sy('__ZN4giac14control_c_hookE'),sy('__Z15focus_busy_tickv'),sy('_getkey_polls'),sy('_focus_phase')
e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000); top=int(re.search(r'sp=([0-9A-F]+)',e.cmd('regs'))[1],16)+1024
e.paste(x); e.key('enter'); c=e.peek(PO,3); t=0
while t<60000 and e.peek(PO,3)==c: e.run(20); t+=20
e.run(300); e.key('enter'); off=None
for i in range(24):
    e.run(2500)
    if off is None:
        h=u(e.peek(HK,3))
        if h: off=h-TK
    if off is None: continue
    r=e.cmd('regs'); sp=int(re.search(r'sp=([0-9A-F]+)',r)[1],16); b=e.peek(sp,min(top-sp,4096)); o=[]
    for k in range(len(b)-2):
        v=u(b,k)-off
        if A[0]<v<A[-1] and u(b,k)>4 and e.peek(u(b,k)-4,1)[0]==0xCD:
            n=S[bisect.bisect_right(A,v)-1][1]
            if re.search(rx,n) and (not o or o[-1]!=n): o.append(n)
    print(f'{(i+1)*2.5:5.1f} s phase {e.peek(FP,1)[0]}',' < '.join(o[:14])[:330],flush=True)
e.close()
