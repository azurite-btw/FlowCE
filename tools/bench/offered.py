"""offered.py [out]: the problems of stepcorpus/ whose steps are offered but do not exist, on the PC build, one a line.
-Q does not know the answer, so the app's rule about it (focus_steps_able: rootof, or an integral left with a root) is applied here"""
import glob,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
H='host/bin/hostgiac-worktree'
def prob(l):
    f=[x.strip() for x in l.split(' ; ')]
    return l if len(f)==1 else f'diff({f[1]},x)' if f[0]=='diff' else f[1] if f[0]=='eval' else None
P=sorted({p for f in glob.glob('stepcorpus/*.txt') for l in open(f) if l.strip() and l[0]!='#' for p in [prob(l.strip())] if p})
def go(x):
    r=lambda *a: subprocess.run([H,*a,'-e',x],capture_output=True,text=True,timeout=60).stdout
    try:
        if r('-Q').strip().split('\n')[-1][:1]!='1' or 'NO STEPS' not in r('-S'): return None
        a=r('-p').split(' -> ',1)[-1]
        return None if 'rootof(' in a or ('integrate(' in a and 'sqrt(' in a) else x
    except subprocess.TimeoutExpired: return None
with ThreadPoolExecutor(5) as e: R=[x for x in e.map(go,P) if x]
if len(sys.argv)>1: open(sys.argv[1],'w').write('\n'.join(R)+'\n')
print(len(P),'problems,',len(R),'offered without steps')
