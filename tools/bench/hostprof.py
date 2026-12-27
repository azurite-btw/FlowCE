"""hostprof.py <binary> <samples> [min %=4]: call tree with true inclusive times; [callers NAME]: who calls NAME, first caller outside recursion"""
import sys,struct,bisect,subprocess,collections
b,f=sys.argv[1:3]
syms=[]
for l in subprocess.run(['nm','-C','--defined-only',b],capture_output=True,text=True).stdout.splitlines():
    a,t,n=l.split(' ',2)
    if t in 'tTwWuV': syms.append((int(a,16),n.split('(')[0].replace('giac::','').replace('ustl::','')))
syms.sort(); A=[s[0] for s in syms]
nm=lambda x: syms[bisect.bisect_right(A,x)-1][1] if A[0]<=x<A[-1]+99999 else '?'
d=open(f,'rb').read(); w=struct.unpack(f'<{len(d)//8}Q',d); S=[];i=0
while i<len(w):
    n=w[i]; S.append([nm(x-(k>0)) for k,x in enumerate(w[i+1:i+1+n])][::-1]); i+=n+1
N=len(S); print(N,'samples')
if len(sys.argv)>4 and sys.argv[3]=='callers':
    T=sys.argv[4]; c=collections.Counter(); tot=0
    for s in S:
        k=[j for j,x in enumerate(s) if x==T]
        if k: tot+=1; c[' < '.join(s[max(0,k[0]-3):k[0]][::-1])]+=1
    print(f'{T}: {100*tot/N:.1f}%'); [print(f'{100*n/N:5.1f}% {k}') for k,n in c.most_common(18)]
else:
    M=float(sys.argv[3]) if len(sys.argv)>3 else 4
    inc=collections.Counter(); 
    for s in S: inc.update(set(s))
    print('inclusive:'); [print(f'{100*n/N:5.1f}% {k}') for k,n in inc.most_common(70) if n<N*.97]
    tr=lambda: collections.defaultdict(tr2)
    tr2=lambda: [0,collections.defaultdict(tr2)]
    R=tr2()
    for s in S:
        p=R; p[0]+=1; last=None
        for x in s:
            if x==last: continue
            last=x; p=p[1][x]; p[0]+=1
    def show(p,dep):
        for k,v in sorted(p[1].items(),key=lambda x:-x[1][0]):
            if 100*v[0]/N>=M: print(f'{100*v[0]/N:5.1f} '+' '*min(dep,60)+k); show(v,dep+1)
    print('tree:'); show(R,0)
