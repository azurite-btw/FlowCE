#!/usr/bin/env python3
"""fcmp_ir.py <in.ll> <out.ll>: the float comparisons of the linked program (LLVM text) as calls of a few functions.
The compiler writes the test for "not a number" at each comparison, about 117 bytes: 98 KB in all. The functions
(src/fcmp.c) give the same results, "not a number" included: a>b is b<a, and the unordered ones are the opposite
of an ordered one (a "ult" b: not b <= a). ord, uno, one and ueq (rare) stay as they are."""
import re, sys
# predicate: function, operands swapped, result inverted
P = {'olt': ('olt', 0, 0), 'ogt': ('olt', 1, 0), 'ole': ('ole', 0, 0), 'oge': ('ole', 1, 0), 'oeq': ('oeq', 0, 0),
     'une': ('oeq', 0, 1), 'uge': ('olt', 0, 1), 'ule': ('olt', 1, 1), 'ugt': ('ole', 0, 1), 'ult': ('ole', 1, 1)}
CMP = re.compile(r'^(\s*)(%[\w.$-]+|%"[^"]+") = fcmp (?:[a-z]+ )*?(' + '|'.join(P) + r') float (\S+), (\S+?)((?:, !.*)?)$')
def check(): # each rewriting gives the comparison's own result, "not a number" included
    v = (float('nan'), -float('inf'), -1., -0., 0., 1., float('inf'))
    t = {'lt': lambda a, b: a < b, 'le': lambda a, b: a <= b, 'eq': lambda a, b: a == b, 'gt': lambda a, b: a > b, 'ge': lambda a, b: a >= b, 'ne': lambda a, b: a != b}
    for p, (f, swap, inv) in P.items():
        for a in v:
            for b in v:
                want = t[p[1:]](a, b) if a == a and b == b else p[0] == 'u'
                assert (t[f[1:]](*((b, a) if swap else (a, b))) != bool(inv)) == want, (p, a, b)
check()
n = 0
def call(m):
    global n
    n += 1
    ind, res, pred, a, b, tail = m.groups(); f, swap, inv = P[pred]
    if swap: a, b = b, a
    if not inv: return f'{ind}{res} = call zeroext i1 @flt_{f}(float {a}, float {b}){tail}'
    return f'{ind}%flt.{n} = call zeroext i1 @flt_{f}(float {a}, float {b}){tail}\n{ind}{res} = xor i1 %flt.{n}, true{tail}'
out = [CMP.sub(call, l) if ' = fcmp ' in l else l for l in open(sys.argv[1]).read().split('\n')]
open(sys.argv[2], 'w').write('\n'.join(out) + '\n')
print(f'[fcmp] {n} float comparisons as calls')
