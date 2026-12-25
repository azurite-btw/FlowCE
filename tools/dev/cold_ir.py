#!/usr/bin/env python3
"""cold_ir.py <in.ll> <hot list> <threshold> <out.ll>: the linked program (LLVM text) with less inlining outside the functions where the
time goes (tools/dev/hot.txt). Every call in another function gets its own inline threshold. The functions in the list keep the link's
(LTOINL), and so do the short ones they call, whose own calls go into the hot function with them (without those: 5% slower)."""
import re, sys
SHORT = 30 # (lines of LLVM text; 80: 4 KB more, steps 1% faster)
src, hotfile, limit, dst = sys.argv[1:]
hot = {l.strip()[1:] for l in open(hotfile)} # (the assembler's names start with one more _)
DEF = re.compile(r'define .*?@("[^"]+"|[\w.$-]+)\(')
CALL = re.compile(r'^(\s+(?:%\S+ = )?(?:tail |musttail |notail )?call .*\))((?: #\d+)?(?:, !.*)?)$')
text = open(src).read().split('\n'); size = {}; calls = {}; f = None
for l in text:
    if m := DEF.match(l): f = m[1].strip('"'); size[f] = 0; calls[f] = set()
    elif l == '}': f = None
    elif f:
        size[f] += 1
        if ' call ' in l: calls[f].update(c.strip('"') for c in re.findall(r' @("[^"]+"|[\w.$-]+)\(', l))
hot &= set(size); keep = hot | {c for h in hot for c in calls[h] if size.get(c, SHORT + 1) <= SHORT}
cold = False; marked = 0
for i, l in enumerate(text):
    if m := DEF.match(l): cold = m[1].strip('"') not in keep
    elif cold and ' call ' in l and '@llvm.' not in l and (m := CALL.match(l)):
        text[i] = f'{m[1]} "function-inline-threshold"="{limit}"{m[2]}'; marked += 1
assert hot and marked, 'no hot function or no call found: has the form of the LLVM text changed?'
open(dst, 'w').write('\n'.join(text))
print(f'[cold] {marked} calls at {limit}; full inlining in {len(hot)} hot functions and {len(keep) - len(hot)} short ones they call')
