#!/usr/bin/env python3
"""pwdeg.py [seed] [n]: Analyze in Degrees on n random piecewise functions with sines (PC) against a scan of the functions
themselves from -360 to 360: zeros, increasing/decreasing and concave parts, even or odd (seconds)"""
import os, random, re, subprocess, sys, math
from concurrent.futures import ThreadPoolExecutor
random.seed(int(sys.argv[1]) if len(sys.argv) > 1 else 1); N = int(sys.argv[2]) if len(sys.argv) > 2 else 150
P = ['sin(x)', 'cos(x)', '2*sin(3*x)-1', 'cos(2*x)-1/2', 'sin(x)+x/90', 'cos(x+30)', 'x/90', '1', '-1', 'x^2/3600-1', '3-x/60', 'sin(x)^2', 'sin(-x)', '-cos(x)']
D = math.pi / 180
E = {'sin': lambda t: math.sin(t * D), 'cos': lambda t: math.cos(t * D), 'pi': math.pi, 'sqrt': math.sqrt, 'oo': math.inf, 'asin': lambda t: math.asin(t) / D, 'acos': lambda t: math.acos(t) / D, 'atan': lambda t: math.atan(t) / D}
ev = lambda t, x=0: eval(t.replace('^', '**'), E, {'x': x})
def one(q):
    s, f, c = q
    r = subprocess.run(['host/bin/hostgiac-worktree', '-A', '-e', s], capture_output=True, text=True, timeout=60, env={**os.environ, 'ANDEG': '1'}).stdout
    if '[ok' not in r: return r.split('\n')[0]
    g = lambda k: (re.search(r'^    ' + re.escape(k) + r':  (.*)$', r, re.M) or [0, ''])[1]
    prs = lambda k: [tuple(map(ev, m)) for m in re.findall(r'[\(\[]([^|]*?),([^|]*?)[\)\]](?=\||$)', g(k))]
    inn = lambda L, x: any(a < x < b for a, b in L)
    if '-360<=x<=360' not in g('Shown for') and any('sin' in p or 'cos' in p for p in [s]): return 'window ' + g('Shown for')
    up, dn, cu, cd, z = map(prs, ('Increasing', 'Decreasing', 'Concave up', 'Concave down', 'x-intercepts'))
    pr = None
    for i in range(-719, 720):
        x = i / 2 + .13; h = .05
        if any(abs(x - d) < .2 for d in c): pr = None; continue
        a, m, b = f(x - h), f(x), f(x + h); s1, k = (b - a) / 2 / h, (a + b - 2 * m) / h / h
        if abs(s1) > 5e-5 and (inn(up, x), inn(dn, x)) != (s1 > 0, s1 < 0): return f'slope at {x}'
        if abs(k) > 5e-6 and (inn(cu, x), inn(cd, x)) != (k > 0, k < 0): return f'concavity at {x}'
        if pr is not None and pr * m < 0 and not any(x - .51 < u < x + .01 for u, w in z): return f'no zero near {x}'
        pr = m
    for u, w in z:
        if w == 0 and abs(f(u)) > 1e-6: return f'zero {u}'
    t = [i / 2 + .13 for i in range(720)]
    real = 'Even' if all(abs(f(x) - f(-x)) < 1e-9 for x in t) else 'Odd' if all(abs(f(x) + f(-x)) < 1e-9 for x in t) else 'Neither'
    if not re.search(r'^  Symmetry\n    ' + real, r, re.M): return 'not ' + real
Q = []
for _ in range(N):
    k = random.choice([1, 1, 2]); c = sorted(random.sample(range(-180, 211, 30), k)); p = random.sample(P, k + 1)
    if random.random() < .2: c = [-c[-1], c[-1]] if c[-1] > 0 else [c[0], -c[0]] if c[0] < 0 else [-90, 90]; p = [p[0], p[-1], p[0]]
    if not any('sin' in e or 'cos' in e for e in p): continue
    le = [random.random() < .5 for _ in c]
    def f(x, c=c, p=p, le=le):
        for b, l, e in zip(c, le, p):
            if x < b or l and x == b: return ev(e, x)
        return ev(p[-1], x)
    Q.append(('piecewise(' + ','.join(f"x{'<=' if l else '<'}{b},{e}" for b, l, e in zip(c, le, p)) + f',{p[-1]})', f, c))
bad = 0
with ThreadPoolExecutor(6) as T:
    for q, say in zip(Q, T.map(one, Q)):
        if say: bad += 1; print(q[0], '->', say)
print(len(Q), 'functions,', bad, 'to look at')
