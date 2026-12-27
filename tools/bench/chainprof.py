"""chainprof.py <state> <problem> [min %=5]: the call tree while a problem is answered (STEPS=1: while its steps are worked out), from the saved frame pointers (ix), every 20 ms: true inclusive times, no stale addresses; functions without a frame are missing"""
import os,re,sys,bisect; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
import subprocess
st,x=sys.argv[1:3]; MIN=float(sys.argv[3]) if len(sys.argv)>3 else 5; mf=f'{KB}/emu/states/{st}.map'; sy=lambda n:map_symbol(n,mapfile=mf)
S=sorted((int(p[2],16),p[0]) for p in (l.split() for l in open(mf,errors='replace')) if len(p)>=3 and p[1]=='=' and re.fullmatch('[0-9A-Fa-f]{6}',p[2]) and int(p[2],16)<0xD00000 and not re.search('_len$|^___',p[0]))
A=[a for a,_ in S]; u=lambda b,i=0:int.from_bytes(b[i:i+3],'little')
HK,TK,PO=sy('__ZN4giac14control_c_hookE'),sy('__Z15focus_busy_tickv'),sy('_getkey_polls')
LO=sy('__start')-0x1000; seen={}
e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000); e.paste(x); e.key('enter'); c=e.peek(PO,3); t=0
if os.environ.get('STEPS'):
    while t<90000 and (u(e.peek(PO,3))-u(c))&0xffffff<10: e.run(20); t+=20
    e.run(1500); e.key('enter'); c=e.peek(PO,3)
top=u(e.peek(sy('_flowce_stack_top'),3)); N=0; off=None; root=[0,{}]
def call(v):
    if v not in seen: seen[v]=e.peek(v-4,1)[0] in (0xCD,0xC4,0xCC,0xD4,0xDC,0xE4,0xEC,0xF4,0xFC)
    return seen[v]
more=lambda:(u(e.peek(PO,3))-u(c))&0xffffff # (10 polls: keys are read again)
while more()<10 and N<4500:
    e.run(20)
    if off is None:
        h=u(e.peek(HK,3))
        if not h: continue
        off=h-TK
    r=e.cmd('regs'); g=lambda n:int(re.search(rf'\b{n}=([0-9A-F]+)',r,re.I)[1],16)
    pc,ix,sp=g('pc'),g('ix'),g('sp'); N+=1; ch=[pc]; n=min(top-sp,9000); B=b''.join(e.peek(sp+i,min(4096,n-i)) for i in range(0,n,4096)); k=0
    ok=lambda v:LO<=v-off<A[-1] and call(v)
    while k<n-6:
        if sp+k==ix or sp<=ix<=sp+k: ix=0
        v,q=u(B,k),u(B,k+3) # (a frame: the caller's ix, further up, then the return address)
        if ix and sp+k<ix: k=ix-sp; continue
        if ok(q) and (sp+k<v<top): ch.append(q); ix=v; k+=6; continue
        k+=1
    p=root; p[0]+=1; last=None
    for a in reversed(ch):
        a-=off
        if not LO<=a<A[-1]: continue
        n=S[bisect.bisect_right(A,a)-1][1]
        if n==last: continue
        last=n; p=p[1].setdefault(n,[0,{}]); p[0]+=1
e.close(); print(f'== {st} {x}: {N*20} ms')
out=[]
def show(p,d):
    for n,q in sorted(p[1].items(),key=lambda t:-t[1][0]):
        if 100*q[0]/N>=MIN and d<60: out.append((d,q[0]*20,n)); show(q,d+1)
show(root,0)
names=subprocess.run(['c++filt'],input='\n'.join(n[1:] if n.startswith('__Z') else n for _,_,n in out),capture_output=True,text=True).stdout.split('\n')
for (d,ms,_),n in zip(out,names): print(f'{ms:6} '+' '*d+re.sub(r'giac::|\(.*','',n)[:80])
