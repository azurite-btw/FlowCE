"""rhs.py: what each grammar rule reads, from the parser's tables (the .yy file is not in the repo), with the tokens the reader returns"""
import re,sys,io,contextlib,os
p=os.path.expanduser('~/Projects/flowce/tools/dev/parser_tables.py'); s=open(p).read()
cut=s.index('# states that do the same on every token'); 
g={'__file__':p}; exec(compile(s[:cut],p,'exec'),g)
tr=g['trans']; tok=g['tok']; NT=g['NT']; nm={tr[v]:k for k,v in tok.items()}; r1,r2=g['r1'],g['r2']
name=lambda x: nm.get(x,'$%d'%x) if x<NT else 'n%d'%(x-NT)
S={s for s in g['seen']}; out={}
stos={0:0}
for st in S:
    if st==g['FINAL']: continue
    for t in g['live']:
        a=g['act'](st,t)
        if a[0]=='s': stos[a[1]]=t
for (st,n),q in g['gots'].items(): stos[q]=NT+n
for st in S:
    if st==g['FINAL']: continue
    for t in g['live']:
        if t==1: continue
        a=g['act'](st,t)
        if a[0]=='r':
            k=r2[a[1]]; at={st}; rhs=[]
            for _ in range(k): rhs.append('|'.join(sorted({name(stos[x]) for x in at}))); at=set().union(*(g['pred'].get(x,()) for x in at))
            out.setdefault(a[1],set()).add(' '.join(reversed(rhs)))
for r in sorted(out): print(r,name(r1[r]),'<-',' / '.join(out[r]) or '(empty)')
