#!/usr/bin/env python3
"""v15_flagcheck.py <lto.s>: refuses a build where a condition tests flags that a zeroing has just replaced
(tools/dev/wsl_build_v15.sh runs it after v15_carrycheck.py).

The nightly compiler can set the flags for `call nz`, then clear hl with `or a, a; sbc hl, hl` (or a with
`xor a, a`) before the call: the condition is then always the same, and the call is never made. Build 12 lost
i_sqrt_minus1(0) so, and f(i):=i^2 failed; builds 84 to 90 the width of "+ C", the flags saved by push af and
taken back by pop af between (kept in `saved` here). The way out: put the guarded call in a small noinline function.
Exit 1 and the places when found.
"""
import re, sys

COND = re.compile(r'^(jr|jp|call|ret)\s*(nz|z|nc|c|po|pe|p|m)\b(?!\s*:)')
# what leaves the flags alone (16/24-bit inc/dec too)
KEEP = re.compile(r'^(ld|push|pop|lea|pea|ex|exx|nop|mlt|res|set|out|di|ei)\b|^(inc|dec)\s+(hl|de|bc|ix|iy|sp)$')
func, zero, last, bad, saved = '?', None, '', [], []
for i, l in enumerate(open(sys.argv[1], encoding='utf-8', errors='replace'), 1):
    x = re.sub(r'\s+', ' ', l.split(';')[0]).strip()
    if not x or (x.startswith('.') and not x.endswith(':')):
        continue
    if x.endswith(':'):
        if not x.startswith('.'):
            func = x[:-1]
        zero = None; last = ''; saved = []
        continue
    if zero and COND.match(x):
        bad.append(f'{func}: line {i} `{x}` tests the flags of line {zero[0]} `{zero[1]}`')
    if x == 'sbc hl, hl' and last in ('or a, a', 'or a') or x in ('xor a, a', 'xor a'):
        zero = (i, x)
    elif x == 'push af':
        saved.append(zero)
    elif x == 'pop af':
        zero = saved.pop() if saved else None
    elif not KEEP.match(x):
        zero = None
    last = x
if bad:
    print('v15_flagcheck: a condition tests flags already replaced:')
    for b in bad:
        print('  ' + b)
    sys.exit(1)
