#!/usr/bin/env python3
"""modpow.py <state> [seed]: 100 random powers modulo numbers of 9 to 26 digits, and five problems with primes, on the emulator against Python (1 min)"""
import random,subprocess,sys,os
os.chdir(os.path.dirname(os.path.abspath(__file__))); random.seed(int(sys.argv[2]) if len(sys.argv)>2 else 1)
W={'isprime(1000000000000037)':'true','isprime(552148472233279)':'true','isprime(1000000000000039)':'false','nextprime(10^15)':'1000000000000037','powmod(303712,667431,53607510845317)':'52356003421834'}
while len(W)<105:
    d=random.choice((9,11,13,14,15,16,17,19,22,26)); m=random.randrange(10**(d-1),10**d)|1; a=random.randrange(2,10**7); e=random.randrange(10**4,10**9); W[f'powmod({a},{e},{m})']=str(pow(a,e,m))
open('tmp/modpow.txt','w').write('\n'.join(W)+'\n'); subprocess.run(['./bench.sh','modpow',sys.argv[1],'tmp/modpow.txt'],env={**os.environ,'JOBS':'8'},stdout=subprocess.DEVNULL)
R=dict(l.split('  @@')[0].split(' -> ',1) for l in open('results/modpow/times.txt')); bad=[(q,R.get(q)) for q in W if R.get(q,'').strip()!=W[q]]
print(len(W),'problems, wrong:',len(bad),*bad); sys.exit(bool(bad))
