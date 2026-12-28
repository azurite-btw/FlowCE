#!/usr/bin/env python3
"""hotsize.py <weights> [limit=1.2] [DEMO.map]: the functions of tools/dev/hot.txt that take the most room for the least time, up to limit % of the time
together: take them off the list for room, then time it (slow.py). The weights: W=1 hotlist.py dev problems.txt steps-hot.txt ana-hot.txt packs-hot.txt > file.
Build 86: 43 functions, 162 KB, 1.2% of the time; off the list, 63 KB more room and answers 0.9% slower"""
import collections,os,re,sys
R=os.path.expanduser('~/Projects/flowce'); base=lambda n:re.sub(r'(\.\d+|\.llvm\.\d+)+$','',n)
m=sys.argv[3] if len(sys.argv)>3 else os.path.expanduser('~/Projects/flowce-bench/out/en-steps-p1111-v15-nightly/DEMO.map'); limit=float(sys.argv[2]) if len(sys.argv)>2 else 1.2
L=sorted((int(a,16),base(n)) for n,a in re.findall(r'^(\S+) = ([0-9A-F]+)$',open(m).read(),re.M)); S=collections.Counter(); T=collections.Counter()
for (a,n),(b,_) in zip(L,L[1:]):
    if 0<b-a<200000 and a<0xD00000: S[n]+=b-a
for l in open(sys.argv[1]): v,n=l.split(None,1); T[base(n.strip())]+=float(v)
c=s=0; tot=sum(T.values())
for d,n in sorted((T[n]/S[n],n) for n in open(f'{R}/tools/dev/hot.txt').read().split() if S[n]>=500 and T[n]): # (a graph's or a short one: left alone)
    c+=T[n]/tot*100; s+=S[n]
    if c>limit: break
    print(f'{S[n]:6d} B {T[n]/tot*100:6.3f}%  together {s/1024:6.1f} KB {c:5.2f}%  {n}')
