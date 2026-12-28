#!/usr/bin/env python3
"""casetest.py: a*x^2>1, a*sqrt(x)>1, a/x>1, sqrt(x)>a and their kind: the cases given against the inequality's own values (PC, a second)"""
import math, re, subprocess
Q = [f'{l}{o}{k}' for l in ('a*x^2', 'a*sqrt(x)', 'a/x', '-2a*x^2', '3a/x', '-a*sqrt(x)') for o in ('<', '>', '<=', '>=') for k in (-3, 2, '1/4')] + [
     f'{l}{o}{k}' for l in ('sqrt(x)', '3*sqrt(2*x+1)', '-2*sqrt(3-x)') for o in ('<', '>', '<=', '>=') for k in ('a', '2a-1', '-a+1/2')]
out = subprocess.run(['host/bin/hostgiac-worktree', '-p', '-k'] + [a for q in Q for a in ('-e', q)], capture_output=True, text=True).stdout.split('\n')
S = {'sqrt': math.sqrt}; fix = lambda t: re.sub(r'(\d)a', r'\1*a', t).replace('^', '**'); bad = 0
def ev(t, **v):
    try: return bool(eval(t, S, v))
    except (ValueError, ZeroDivisionError): return False
for q, l in zip(Q, out):
    p = l.split(' -> cases(')[1][:-1].split(','); ca = dict(zip(p[1::2], p[::2])) # (value, condition, ...)
    for a in (2, -3, 0, .7, -.2):
        t = [v for c, v in ca.items() if ev(c.replace('a=0', 'a==0'), a=a)]
        for x in [i / 8 for i in range(-80, 81)]:
            w = ev(fix(q), a=a, x=x); g = [True if u.startswith('every') else False if u[:2] == 'no' else ev(fix(u), a=a, x=x) for u in t]
            if g != [w]: bad += 1; print(q, a, x, w, t); break
print(len(Q), 'inequalities,', bad, 'wrong')
