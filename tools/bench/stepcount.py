"""stepcount.py <PC build>...: how many of the problems of stepcorpus/ have steps, each problem counted once (the table "Steps" of docs/fork.md; 10 s a build).
The lists grow; that table keeps to those of release 1.2: git archive speed-1.2 tools/bench/stepcorpus | tar x --strip-components=2 -C <folder>, and run it there"""
import re,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
def prob(l):
    f=[x.strip() for x in l.split(' ; ')]
    return l if len(f)==1 else f'diff({f[1]},x)' if f[0]=='diff' else f[1] if f[0]=='eval' else f'sum({f[1]},n,{f[2]},inf)' if f[0]=='sum' else None
seen=set(); C={}
for n in ('steps-corpus','rat','alg','trg','roots'):
    C[n]=[]
    for l in open(f'stepcorpus/{n}.txt'):
        p=l.strip() and l[0]!='#' and prob(l.strip())
        if p and p not in seen: seen.add(p); C[n].append(p)
def go(a):
    try: return bool(re.search(r'\[ok, [1-9]',subprocess.run([a[0],'-S','-e',a[1]],capture_output=True,text=True,errors='replace',timeout=90).stdout.split('\n')[0]))
    except subprocess.TimeoutExpired: return False
with ThreadPoolExecutor(6) as p:
    for b in sys.argv[1:]:
        R={n:sum(p.map(go,[(b,q) for q in L])) for n,L in C.items()}
        print(b,*[f'{n} {R[n]}/{len(L)}' for n,L in C.items()],f'together {sum(R.values())}/{len(seen)}',flush=True)
