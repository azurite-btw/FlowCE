"""hot.py <map> <hist files...>: self time by function and size"""
import sys,bisect
s=sorted((int(l.split()[2],16),l.split()[0]) for l in open(sys.argv[1]) if ' = ' in l); app=[x for x in s if 0x100000<=x[0]<0x3F0000]; A=[a for a,_ in app]
f={}; N=0
for p in sys.argv[2:]:
    for l in open(p):
        a,n=l.split(); a=int(a,16); n=int(n); N+=n
        if A[0]<=a<0x3F0000:
            i=bisect.bisect_right(A,a)-1; k=(app[i][1],app[i+1][0]-app[i][0] if i+1<len(app) else 0)
        else: k=(('RAM' if a>=0xD00000 else 'BOOT/OS')+f' {a>>6<<6:06X}',64)
        f[k]=f.get(k,0)+n
r=sorted(f.items(),key=lambda x:-x[1]); print('samples',N)
c=0
for (k,z),n in r[:60]: c+=n; print(f'{100*n/N:5.2f}% cum {100*c/N:5.1f}% {z:5d}B {k}')
