"""treediff.py <texts>...: the texts whose tree the old and the new reader make differently"""
import subprocess,re,sys
def run(b,f):
    o=subprocess.run(['./'+b],stdin=open(f,'rb'),capture_output=True).stdout.decode('latin-1'); return re.sub(r'1\.-?\d+:(-?0x|-?nan|-?inf)',r'1:\1',o).split('\n')
for f in sys.argv[1:]:
    T=open(f,encoding='latin-1').read().split('\n')
    if T[-1]=='': T.pop()
    if f.endswith('removed.txt'): # one at a time: some end the old program
        A,B=[],[]
        for t in T:
            open('one.txt','w',encoding='latin-1').write(t+'\n'); A.append((run('tree-old','one.txt')+['(ends)'])[0] or '(ends)'); B.append((run('tree-now','one.txt')+['(ends)'])[0] or '(ends)')
    else: A,B=run('tree-old',f),run('tree-now',f)
    n=0
    for t,a,b in zip(T,A,B):
        if a!=b or f.endswith('removed.txt'): n+=a!=b; print(('' if a!=b else '= ')+t[:110].encode('latin-1').decode('utf8','replace')); print('    old',a[:150]); a!=b and print('    new',b[:150])
    print(f,len(T),len(A),len(B),n,'different')
import os
if os.path.exists('one.txt'): os.remove('one.txt')
