"""neverrun.py: giac functions, and parts of them, that no problem of cover-answers.txt and cover-steps.txt runs, by flash size. First, from flowce-bench (4 min):
HG_BUILD=$PWD/tmp/cov SAN=--coverage OPT="-O1 -fno-inline" bash ../flowce/tools/hostgiac/build.sh cov
split -n r/12 -d cover-answers.txt tmp/cov/a; split -n r/12 -d cover-steps.txt tmp/cov/s; H=tmp/cov/bin/hostgiac-cov
for f in tmp/cov/a??; do $H -p -k -f $f >/dev/null & done; wait; for f in tmp/cov/s??; do $H -p -S -f $f >/dev/null & done; wait
tommath's functions run differently on the PC (fast_s_mp_sqr is hot on the calculator): do not trust those lines."""
import subprocess,glob,os,re,json,collections,sys
from concurrent.futures import ThreadPoolExecutor
B=os.path.expanduser('~/Projects/flowce-bench/'); os.chdir(B)
O=glob.glob('tmp/cov/obj-cov/**/*.gcda',recursive=True)
def j(f): return f,subprocess.run(['gcov','-t','--json-format',os.path.abspath(f)],capture_output=True,text=True,cwd='/tmp').stdout
hit={};frac={};src={}
with ThreadPoolExecutor(6) as p:
    for f,t in p.map(j,O):
        for l in t.split('\n'):
            if not l.strip(): continue
            for x in json.loads(l)['files']:
                for u in x['functions']:
                    n=u['name']; hit[n]=hit.get(n,0)+u['execution_count']; src[n]=f.split('obj-cov/')[1][:-5]
                    if u['blocks']: frac[n]=max(frac.get(n,0),u['blocks_executed']/u['blocks'])
L=sorted((int(a,16),n) for n,a in re.findall(r'^(\S+) = ([0-9A-F]+)$',open('out/en-steps-p1111-v15-nightly/DEMO.map').read(),re.M))
sz=collections.Counter()
for (a,n),(b,_) in zip(L,L[1:]):
    if 0<b-a<200000 and a<0xD00000: sz[re.split(r'\.',n)[0][1:]]+=b-a
norm=lambda n:re.split(r'\.',n)[0]
H=collections.Counter()
for n,v in hit.items(): H[norm(n)]+=v
S={norm(n):s for n,s in src.items()}; FR=collections.defaultdict(float)
for n,v in frac.items(): FR[norm(n)]=max(FR[norm(n)],v)
D=[(v,n) for n,v in sz.items() if n in H and H[n]==0]; P=[(v*(1-FR[n]),v,FR[n],n) for n,v in sz.items() if n in H and H[n]]
g=lambda n:S[n].startswith(('giac','tommath'))
dm=lambda ns:subprocess.run(['c++filt'],input='\n'.join(ns),capture_output=True,text=True).stdout.split('\n')
print('known',sum(v for n,v in sz.items() if n in H),'never run: giac',sum(v for v,n in D if g(n)),'ours',sum(v for v,n in D if not g(n)))
print('estimated unrun parts of giac functions that ran',round(sum(p[0] for p in P if g(p[3]))))
D.sort(reverse=True); X=[d for d in D if g(d[1])][:130]
for (v,n),d in zip(X,dm([n for _,n in X])): print(f'{v:6d} {S[n].split("/")[1]:12} {re.sub("giac::","",d)[:60]}')
P.sort(reverse=True); X=[p for p in P if g(p[3])][:45]; print('--- partly run: unrun B (est.), size, share run')
for p,d in zip(X,dm([p[3] for p in X])): print(f'{p[0]:6.0f} {p[1]:6d} {100*p[2]:3.0f}% {S[p[3]].split("/")[1]:10} {re.sub("giac::","",d)[:50]}')
