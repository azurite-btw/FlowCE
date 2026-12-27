#!/usr/bin/env python3
"""mapdiff.py <old DEMO.map> <new DEMO.map>: the functions and tables whose size changed (numbered compiler names are grouped)"""
import re, sys, collections
def sz(f):
    L = sorted((int(a, 16), n) for n, a in re.findall(r'^(\S+) = ([0-9A-F]+)$', open(f).read(), re.M)); d = collections.Counter(); at = {}
    for (a, n), (b, _) in zip(L, L[1:]):
        if 0 < b - a < 200000 and a < 0xD00000: d[re.sub(r'(_\.str|\.L\w*|__const\S*?)?(\.\d+)+(\.llvm\.\d+)?$', r'\1', re.sub(r'(OUTLINED_FUNCTION)_\d+', r'\1', n))] += b - a
    return d
a, b = sz(sys.argv[1]), sz(sys.argv[2]); t = 0
for n in sorted(set(a) | set(b), key=lambda n: a[n] - b[n]):
    if a[n] != b[n] and not n.startswith('JTI'): t += b[n] - a[n]; print(f'{b[n] - a[n]:+6d}  {a[n]:6d} -> {b[n]:6d}  {n}')
print('total', t)
