#!/usr/bin/env python3
"""compare.py <old label> <new label>: per-problem time change, and every answer that changed."""
import os, sys
def load(l):
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'results', l, 'times.txt')
    r = {}
    for x in open(p):
        a, ms = x.rsplit('  @@', 1); q, ans = a.split(' -> ', 1); r[q] = (ans, int(ms))
    return r
a, b = load(sys.argv[1]), load(sys.argv[2])
both = [q for q in a if q in b]
for q in sorted(both, key=lambda q: b[q][1] - a[q][1]):
    o, n = a[q][1], b[q][1]
    if o > 0 and n > 0: print(f'{o:7} {n:7} {100 * (n - o) / o:+6.1f}%  {q}')
o, n = (sum(r[q][1] for q in both) for r in (a, b))
print(f'total {o} -> {n} ms ({100 * (n - o) / o:+.1f}%)')
for q in both:
    if a[q][0] != b[q][0]: print(f'ANSWER CHANGED {q}\n  old {a[q][0]}\n  new {b[q][0]}')
for q in a.keys() ^ b.keys(): print('ONLY IN ONE RUN', q)
