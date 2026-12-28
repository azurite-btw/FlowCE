#!/usr/bin/env python3
"""farchk.py: each place where share.py reads a far local through hl instead of iy (its far()), proved again by a forward search in the last build: iy is written before it is read (30 s)"""
import os; os.chdir(os.path.expanduser('~/Projects/flowce-bench/src15n/obj'))
import re,functools
src=open(os.path.expanduser('~/Projects/flowce/tools/dev/share.py')).read()
ns={'re':re,'functools':functools}
exec(src[src.index('@functools.cache # (the same'):src.index('def signatures')],ns)
exec(src[src.index('def far('):src.index('def frames(')],ns)
clean=ns['clean']
A=open('lto_c.s',errors='surrogateescape').read().split('\n'); B=ns['far'](list(A))
ch=[i for i in range(len(A)) if A[i]!=B[i]]; last=ch[2::3]; assert len(ch)%3==0
SA=[];code=False;pos={}
for i,l in enumerate(A):
    t=clean(l)
    if not t:continue
    if t.startswith('.section') or t in('.text','.data','.bss'):
        code=t.startswith('.section .text') or t=='.text'
        if code:SA.append([])
    elif code and(t.endswith(':') or t[0]!='.'):
        pos[i]=(len(SA)-1,len(SA[-1]));SA[-1].append((i,t))
bad=[];unk={}
def w(t): # exact full kill
    return re.match(r'(ld iy, (?!.*\biy)|lea iy, ix|pop iy$)',t)
for i in last:
    s,k=pos[i];s=SA[s];here={t[:-1]:n for n,(_,t) in enumerate(s) if t.endswith(':')}
    st=[k+1];seen=set()
    while st:
        k=st.pop()
        while True:
            if k>=len(s):bad.append((i,'fell off'));break
            if k in seen:break
            seen.add(k);t=s[k][1]
            if t.endswith(':'):k+=1;continue
            if w(t):break
            if re.search(r'\biy|\bexx|^rst',t):bad.append((i,t));break
            m=re.match(r'(jp|jr|djnz) (?:(\w+), )?(\S+)$',t)
            if m:
                if m[3] in here:st.append(here[m[3]])
                elif not m[3].startswith('_') or 'OUTLINED' in m[3]:bad.append((i,t))
                else:unk[m[3]]=unk.get(m[3],0)+1
                if not m[2] and m[1]!='djnz':break
            elif t=='ret':break
            elif re.match(r'call.*(OUTLINED| __[^Z])',t):bad.append((i,t));break
            k+=1
print(len(last),'rewrites, bad',len(bad),bad[:10]); print('tail jumps with iy dead',len(unk),sorted(unk,key=unk.get)[-5:], [u for u in unk if u.startswith('__') and not u.startswith('__Z')][:10])
