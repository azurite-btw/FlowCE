"""cmpsteps.py <problem files, e.g. stepcorpus/*.txt>: the steps text of the PC build in host/bin against the reference: what differs, by kind (LOST STEPS and other: look at them)"""
import re,subprocess,os,sys
from collections import Counter
for f in sys.argv[1:]:
    print('##',f,subprocess.run(f'EXP= ./cmpsteps.sh $PWD/ref/$(cat ref/STATE)/hostgiac $PWD/host/bin/hostgiac-worktree {f}',shell=True,capture_output=True,text=True).stdout.strip()); P=[l.strip() for l in open(f)]; c=Counter()
    k=lambda s:re.findall(r'^ +([A-Z][^:]*):',s,re.M)
    for n in sorted(os.listdir('tmp/cs/a')):
        a,b=(open(f'tmp/cs/{d}/{n}').read() for d in 'ab')
        if a==b: continue
        x,y=k(a),k(b)
        if 'dumped core' in a: t='crashed before'+(' and now' if 'dumped core' in b else '')
        elif sorted(x)==sorted(y): t='same steps, terms in another order'
        elif y[:1]==['No antiderivative found']: t='title/new page: '+('no steps' if x[:1]==['FlowCE answer'] or not x else x[0] if len(x)<3 else 'LOST STEPS '+P[int(n)-1])
        else: t='other: '+P[int(n)-1]
        c[t]+=1
    for t,m in c.most_common(): print('  ',m,t)
