"""incprof.py <state> <problem> [least ms]: which functions are on the stack while a problem's steps are worked out (phase 130), sampled every 4 ms: ms inside each, callees counted. ALL=1: until the page is ready; ANS=1: while the answer is worked out instead (first 60 s, every 20 ms); IN=<symbol>: only what is called inside it"""
import os,re,sys,bisect,collections; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
st,x=sys.argv[1:3]; LEAST=int(sys.argv[3]) if len(sys.argv)>3 else 60; mf=f'{KB}/emu/states/{st}.map'; S=[]; IN=os.environ.get('IN')
for l in open(mf,errors='replace'):
    p=l.split()
    if len(p)>=3 and p[1]=='=' and re.fullmatch('[0-9A-Fa-f]{6}',p[2]) and int(p[2],16)<0xD00000 and not p[0].startswith('___') and p[0]!='__app_version': S.append((int(p[2],16),p[0]))
S.sort(); A=[a for a,_ in S]; u=lambda b,i=0:int.from_bytes(b[i:i+3],'little'); sy=lambda n:map_symbol(n,mapfile=mf)
HK,TK,PO,FP=sy('__ZN4giac14control_c_hookE'),sy('__Z15focus_busy_tickv'),sy('_getkey_polls'),sy('_focus_phase')
e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000); top=int(re.search(r'sp=([0-9A-F]+)',e.cmd('regs'))[1],16)+1024
ANS=os.environ.get('ANS'); e.paste(x); e.key('enter') if not ANS else None; c=e.peek(PO,3); t=0
while not ANS and t<60000 and e.peek(PO,3)==c: e.run(20); t+=20
e.run(1500); e.key('enter'); DT=20 if ANS else 4; c=e.peek(PO,3); off=None; T=collections.Counter(); N=0; call={}
while e.peek(PO,3)==c and N<(3000 if ANS else 8000):
    e.run(DT)
    if not ANS and e.peek(FP,1)[0]!=130 and not (os.environ.get('ALL') and N): continue
    if off is None:
        h=u(e.peek(HK,3))
        if not h: continue
        off=h-TK
    N+=1; r=e.cmd('regs'); sp=int(re.search(r'sp=([0-9A-F]+)',r)[1],16); pc=int(re.search(r'pc=([0-9A-F]+)',r)[1],16)-off; n=min(top-sp,8000); b=e.peek(sp,min(n,4096))+(e.peek(sp+4096,n-4096) if n>4096 else b''); o=[]
    if A[0]<pc<A[-1]: o.append(S[bisect.bisect_right(A,pc)-1][1])
    for k in range(len(b)-2):
        a=u(b,k)
        if not A[0]<a-off<A[-1] or a<=4: continue
        if a not in call: call[a]=e.peek(a-4,1)[0]==0xCD
        if call[a]: o.append(S[bisect.bisect_right(A,a-off)-1][1])
    if IN: o=o[:max((i for i,n in enumerate(o) if n==IN),default=-1)+1]
    T.update(set(o))
e.close(); print(f'== {st} {x}: {N*DT} ms sampled')
for n,k in T.most_common(75):
    if k*DT>=LEAST: print(f'{k*DT:6} ms  {n[:90]}')
