"""known.py: tools/hostgiac/known.txt on the PC build in host/bin; prints how many ran and each wrong answer"""
import os,subprocess
K=[l.rstrip('\n').split('\t')[:2] for l in open(os.path.expanduser('~')+'/Projects/flowce/tools/hostgiac/known.txt') if '\t' in l and l[0]!='#']
open('tmp/kn.txt','w').write('\n'.join(k for k,_ in K)+'\n')
r=subprocess.run(['bash','-c','ulimit -v 1500000; timeout 100 host/bin/hostgiac-worktree -p -k -f tmp/kn.txt'],capture_output=True,text=True)
out=[l for l in r.stdout.split('\n') if ' -> ' in l]; print(len(out),len(K))
for (k,a),l in zip(K,out):
    g=l.split(' -> ',1)[1].split('  ~ ')[0].split('  @@')[0].strip()
    if g!=a.split('  ~ ')[0]: print(k,'|',g,'| want',a)
K=[l.rstrip('\n').split('\t') for l in open(os.path.expanduser('~')+'/Projects/flowce/tools/hostgiac/intervals.txt') if l[0]!='#'] # interval notation
open('tmp/kn.txt','w').write('\n'.join(k for k,_ in K)+'\n')
out=subprocess.run(['host/bin/hostgiac-worktree','-I','-f','tmp/kn.txt'],capture_output=True,text=True).stdout.split('\n')
for (k,a),l in zip(K,out):
    if l!=k+' -> '+a: print(l,'| want',a)
