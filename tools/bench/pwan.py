#!/usr/bin/env python3
"""pwan.py [seed] [n]: Analyze on n random piecewise functions (PC) against a scan of the functions themselves:
zeros, continuity at the joins, increasing/decreasing and concave parts, extrema (seconds)"""
import random, re, subprocess, sys, math
random.seed(int(sys.argv[1]) if len(sys.argv) > 1 else 1); N = int(sys.argv[2]) if len(sys.argv) > 2 else 150
P = ['x^2', '2*x', 'x/2', '-x/20', 'sqrt(2)*x', '4', '-x-2', 'x^2-2*x', '1/x', 'exp(-x)', 'x^3-3*x', '3-x', 'sqrt(x+5)', '-x^2+4', 'x+1', '2*x-1', 'abs(x-1)', '1/(x^2+1)', 'ln(x+6)', '0', '-3', 'x^3', '(x-1)^2']
py = lambda t: t.replace('^', '**').replace('oo', 'inf')
E = {**{k: getattr(math, k) for k in 'exp sqrt cos sin pi atan'.split()}, 'ln': math.log, 'abs': abs, 'inf': math.inf}
def val(t, x=0):
    try: r = eval(py(t), E, {'x': x}); return float(r) if not isinstance(r, complex) else None
    except Exception: return None
Q = []
for _ in range(N):
    k = random.choice([1, 1, 2]); c = sorted(random.sample([-2, -1, 0, 1, 2, 3], k)); p = random.sample(P, k + 1); cond = []; sp = []
    for i in range(k): le = random.random() < .5; cond.append(f"x{'<=' if le else '<'}{c[i]}"); sp.append((c[i], le))
    last = random.random() < .15
    s = ','.join(f'{a},{b}' for a, b in zip(cond, p)) + (f',x>{c[-1]},{p[-1]}' if last else f',{p[-1]}')
    if last: sp[-1] = (sp[-1][0], sp[-1][1])
    def f(x, sp=sp, p=p, last=last):
        for (b, le), e in zip(sp, p):
            if x < b or le and x == b: return val(e, x)
        return None if last and x == sp[-1][0] else val(p[-1], x)
    Q.append((f'piecewise({s})', f, c))
bad = 0
args = [a for q in Q for a in ('-e', q[0])]
out = '\n'.join(subprocess.run(['host/bin/hostgiac-worktree', '-A', '-e', q[0]], capture_output=True, text=True, timeout=60).stdout for q in Q)
R = re.split(r'^== ', out, flags=re.M)[1:]
def iv(t):
    r = []
    for m in re.finditer(r'[\(\[]([^|]*?),([^|]*?)[\)\]](?=\||$)', t): r.append((val(m[1]), val(m[2])))
    return r
for (q, f, c), r in zip(Q, R):
    g = lambda k: (re.search(r'^    ' + re.escape(k) + r':  (.*)$', r, re.M) or [0, ''])[1]
    say = []
    if '[ok' not in r: say.append(r.split('\n')[0])
    else:
        up, dn, cu, cd = [iv(g(k)) for k in ('Increasing', 'Decreasing', 'Concave up', 'Concave down')]
        inn = lambda L, x: any(a < x < b for a, b in L)
        for i in range(-900, 900):
            x = i / 100 + .0047; h = 1e-3
            if any(abs(x - d) < 3e-3 for d in c): continue
            a, m, b = f(x - h), f(x), f(x + h)
            if None in (a, m, b): continue
            if max(map(abs, (a, m, b))) > 1e4: continue
            s, k = (b - a) / 2 / h, (a + b - 2 * m) / h / h
            if abs(s) > .03 and (inn(up, x), inn(dn, x)) != (s > 0, s < 0): say.append(f'slope at {x:.3f}'); break
            if abs(k) > .05 and (inn(cu, x), inn(cd, x)) != (k > 0, k < 0): say.append(f'concavity at {x:.3f}'); break
        pts = lambda k: [(val(a[0]), val(a[1])) for a in re.findall(r'\(([^|]*),([^|,]*)\)(?=\||$)', g(k))]
        for z, w in pts('x-intercepts'):
            if w != 0: continue
            y = f(z)
            if y is None or abs(y) > 1e-4: say.append(f'zero {z}')
        zs = [z for z, _ in pts('x-intercepts')]
        pr = None; zi = [(val(a) - .003, val(b) + .003) for a, b in re.findall(r'[\[(](-?\w+),(-?\w+)[\])](?=\||$)', g('x-intercepts')) if b != '0' or val(a) is not None and a == '-oo']
        for t in g('x-intercepts').split('|'): # (a level piece on the axis: x<3, 1<=x<2)
            m = re.fullmatch(r'(?:(-?\w+)<=?)?x(?:(<=?|>=?)(-?\w+))?', t)
            if m and (m[1] or m[3]): lo, hi = (val(m[3]), math.inf) if (m[2] or '')[:1] == '>' else (val(m[1]) if m[1] else -math.inf, val(m[3]) if m[3] else math.inf); zi.append((lo - .003, hi + .003))
        for i in range(-4000, 4001):
            x = i / 500; y = f(x)
            if y is not None and abs(y) < 1e-12 and not any(a <= x <= b for a, b in zi) and not any(abs(x - z) < 1e-3 for z in zs): say.append(f'no zero {x}'); break
            if y is not None and pr is not None and y * pr < 0 and abs(y) + abs(pr) < .2 and not any(abs(x - d) <= .003 for d in c) and not any(abs(x - z) < 3e-3 for z in zs) and not any(a <= x <= b for a, b in zi): say.append(f'no zero near {x}'); break
            pr = y
        cand = {round(x, 6) for k in ('Local max', 'Local min') for x, _ in pts(k)}
        for k, sg in (('Local max', 1), ('Local min', -1)):
            P_ = [x for x, _ in pts(k)]
            for x in sorted(set(list(c) + [i / 2 for i in range(-10, 11)] + P_)):
                y = f(x); n = [f(x + d * s_) for s_ in (-1, 1) for d in (1e-3, 3e-3)]
                if y is None or None in n: ok = False
                else: ok = all(sg * (y - v) > 1e-12 for v in n)
                if ok != any(abs(x - p_) < 1e-5 for p_ in P_): say.append(f'{k} at {x}: {ok}')
        for d in c:
            m = re.search(rf'^    x={d}\t(.*?)\t(.*?)\t~(.*)$', r, re.M)
            if m:
                l, rr, y = f(d - 1e-7), f(d + 1e-7), f(d)
                w = 'infinite' if None in (l, rr) or max(abs(l), abs(rr)) > 1e5 else 'jump' if abs(l - rr) > 1e-3 else 'hole' if y is None else 'continuous'
                if m[3] != w: say.append(f'join {d}: {m[3]}, not {w}')
    if say: bad += 1; print(q, '->', '; '.join(say))
print(len(R), 'functions,', bad, 'to look at')
