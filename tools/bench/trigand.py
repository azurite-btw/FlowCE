#!/usr/bin/env python3
"""trigand.py: two inequalities with sin, cos or tan joined (a chain, and, or) against their values (PC, seconds)"""
import itertools, math, re, subprocess
F = ['sin(x)', 'cos(x)', 'tan(x)', 'sin(2x)', '2cos(x)+1', 'sin(x)^2']; C = ['0', '1/2', '-1', 'sqrt(3)/2', '-1/2', '1']; Q = []
for i, (f, a, b) in enumerate(itertools.product(F, C, C)):
    if eval(a, math.__dict__) < eval(b, math.__dict__): Q.append(f'{a}{"<" if i % 2 else "<="}{f}{"<" if i % 3 else "<="}{b}')
for i, (f, g, a) in enumerate(itertools.product(F, F, C[:4])): Q.append(f'{f}{"><"[i % 2]}{a} {["and", "or"][i // 2 % 2]} {g}{"<>"[i // 4 % 2]}={C[i % 6]}')
E = {k: getattr(math, k) for k in 'sin cos tan sqrt pi atan asin acos'.split()}
py = lambda t: re.sub(r'(\d)(x|cos|pi)', r'\1*\2', t).replace('^', '**')
out = subprocess.run(['host/bin/hostgiac-worktree', '-p', '-k'] + [a for q in Q for a in ('-e', q)], capture_output=True, text=True).stdout.strip().split('\n')
bad = no = 0
for q, l in zip(Q, out):
    r = l.split(' -> ', 1)[1]
    if 'could not' in r: no += 1; print('not solved:', q); continue
    P = [] if r == 'no solution' else [py(p.replace('x=', 'x==') if re.match('x=', p) else p) for p in r.split(', ')]
    for k in range(400):
        x = (k + .37) * 2 * math.pi / 400; w = eval(py(q), E, {'x': x}); g = 'all x' in r or 'true' in r or any(eval(p, E, {'x': x}) for p in P)
        if w != g: bad += 1; print(l, 'at', x, w); break
print(len(Q), 'lines,', bad, 'wrong,', no, 'not solved')
