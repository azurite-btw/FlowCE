"""graphself.py <state> <keys, commas; the last is timed> <ms> <function>...: self time by function for each frame drawn after the last key (the rest: waiting), sampled every ms"""
import sys,os,re,bisect,collections,subprocess
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
st,keys,ms=sys.argv[1],sys.argv[2].split(','),int(sys.argv[3])
def go(f):
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(1000); e.wait_idle(timeout=5000)
    S=[]
    for l in open(e.mapfile,errors='replace'):
        p=l.split()
        if len(p)>=3 and p[1]=='=' and re.fullmatch('[0-9A-Fa-f]{6}',p[2]) and not p[0].startswith('___len') and p[0]!='__app_version': S.append((int(p[2],16),p[0]))
    S.sort(); A=[a for a,_ in S]; LO=map_symbol('__start',mapfile=e.mapfile)-0x1000; HI=map_symbol('app.signature',mapfile=e.mapfile) or 0x3B0000
    fr=map_symbol('_graph_frames',mapfile=e.mapfile)
    e.paste(f); e.cmd('key graph 30'); e.run(2000)
    for k in keys[:-1]:
        if k[0]=='w' and k[1:].isdigit(): e.run(1000*int(k[1:]))
        else: e.cmd(f'key {k} 30'); e.run(200)
    n0=int.from_bytes(e.peek(fr,3),'little'); e.cmd('keydown '+keys[-1])
    T=collections.defaultdict(collections.Counter); span={}
    for t in range(ms):
        if t==30: e.cmd('keyup '+keys[-1])
        e.run(1); r=e.cmd('regs'); pc=int(re.search(r'PC=(?:0x)?([0-9A-Fa-f]+)',r,re.I)[1],16)
        k=int.from_bytes(e.peek(fr,3),'little')-n0; i=bisect.bisect_right(A,pc)-1
        n=S[i][1] if LO<=pc<HI or pc>=0xD00000 else '(boot)' if pc<0x20000 else '(OS)'
        T[k][n]+=1; span.setdefault(k,[t,t])[1]=t
    e.close(); return f,T,span
with ThreadPoolExecutor(6) as p:
    for f,T,span in p.map(go,sys.argv[4:]):
        for k in sorted(T):
            print(f'== {f}: frame {k}, {span[k][0]}..{span[k][1]} ms:',subprocess.run(['c++filt'],input=', '.join(f'{re.sub("^__Z","_Z",n)} {c}' for n,c in T[k].most_common(26) if c>=3),capture_output=True,text=True).stdout.strip())
