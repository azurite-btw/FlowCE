"""endtest.py: the ends of the interval of convergence tested in the steps against the console's answer, on power series (PC build, seconds)"""
import re,subprocess
from concurrent.futures import ThreadPoolExecutor
H='host/bin/hostgiac-worktree'
U=['x','(x-1)','(x+2)','(2x-1)','(3-x)']; C=['1/n','1/n^2','1/sqrt(n)','n','n^2','(-1)^n/n','(-1)^n/n^3','1/(n*3^n)','2^n/n^2','(-1)^n/(2n+1)','1/(n*(n+1))','n/(n^2+1)','(-2)^n/sqrt(n+1)','1/(n^2*5^n)']
P=[f'sum({u}^{p}*{c},n,1,inf)' for u in U for c in C for p in ('n','(2n)')]
def one(p):
    t=subprocess.run([H,'-S','-e',p],capture_output=True,text=True,timeout=60).stdout
    s=re.findall(r'  The interval of convergence:  (\S+)',t); a=re.findall(r'FlowCE answer: (\S+)',t)
    return p,s[-1] if s else None,a[-1] if a else None
bad=none=0
with ThreadPoolExecutor(6) as ex:
    for p,s,a in ex.map(one,P):
        if s is None: none+=1; print('not tested',p,a)
        elif s!=a: bad+=1; print('DIFFERS',p,'steps',s,'answer',a)
print(len(P),'series,',bad,'differ,',none,'without the ends')
