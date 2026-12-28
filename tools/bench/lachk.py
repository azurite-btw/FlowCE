#!/usr/bin/env python3
"""Random problems of build 90 on the PC build, checked by numbers, not by giac: rref, inv, det (fractions, and the steps' last matrix),
eigenvectors, curl and div, critical points (against Newton's method from a grid), limits at a point of the plane (against many ways in),
equations with two absolute values. usage: lachk.py [how many of each] [seed]"""
import math, os, random, re, subprocess, sys
from fractions import Fraction as Q

N = int(sys.argv[1]) if len(sys.argv) > 1 else 60
R = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
B = os.path.expanduser('~/Projects/flowce-bench')
H = os.environ.get('HOSTGIAC', B + '/host/bin/hostgiac-worktree')


def run(qs, *o):
    f = B + '/tmp/lachk%d.txt' % os.getpid()
    open(f, 'w').write('\n'.join(qs) + '\n')
    r = subprocess.run([H, *o, '-k', '-f', f], capture_output=True, text=True).stdout
    os.remove(f)
    return r


def ask(qs):
    d, k = {}, None
    for l in run(qs, '-p').split('\n'):
        if ' -> ' in l and l.split(' -> ', 1)[0] in qs: k, a = l.split(' -> ', 1); d[k] = a
        elif k: d[k] += l
    return [re.sub(r'  ~.*', '', d.get(q, 'NOTHING')).strip() for q in qs]


def steps(qs): # the last line of each one's steps, None: no steps
    d, k = {}, None
    for l in run(qs, '-S').split('\n'):
        if l.startswith('== '): k = l[3:].split('   [')[0]; d[k] = None if 'NO STEPS' in l else ''
        elif 'FlowCE answer' in l: k = None
        elif k and d[k] is not None and l.strip(): d[k] = l.strip()
    return [d.get(q) for q in qs]


bad = 0


def wrong(q, a, why):
    global bad
    bad += 1
    print('WRONG', q, '->', a, '|', why)


def mat(s): return [[Q(eval(re.sub(r'(\d+)', r'Q(\1)', c))) for c in r.split(',')] for r in re.findall(r'\[([^\[\]]+)\]', s)]
def txt(M): return '[' + ','.join('[' + ','.join(map(str, r)) + ']' for r in M) + ']'


def rref(M):
    M = [[Q(c) for c in r] for r in M]; r = 0; d = Q(1)
    for c in range(len(M[0])):
        p = next((i for i in range(r, len(M)) if M[i][c]), None)
        if p is None: continue
        if p != r: M[r], M[p] = M[p], M[r]; d = -d
        d *= M[r][c]; M[r] = [v / M[r][c] for v in M[r]]
        for i in range(len(M)):
            if i != r and M[i][c]: M[i] = [a - M[i][c] * b for a, b in zip(M[i], M[r])]
        r += 1
        if r == len(M): break
    return M, d if r == len(M) else Q(0)


rnd = lambda n, m: [[R.choice([0, 0, 1, -1, 2, -2, 3, 4, -5]) for _ in range(m)] for _ in range(n)]
# 1: matrices
P = []
for i in range(3 * N):
    n = R.choice([2, 3, 3, 4])
    k = ('rref', 'inv', 'det')[i % 3]
    P.append((k, rnd(n, R.choice([n, n + 1]) if k == 'rref' else n)))
qs = ['%s(%s)' % (k, txt(M)) for k, M in P]
for q, a, s, (k, M) in zip(qs, ask(qs), steps(qs), P):
    try:
        E, d = rref([r + [int(i == j) for j in range(len(M))] for i, r in enumerate(M)] if k == 'inv' else M)
        if k == 'inv': d = rref(M)[1]
        want = d if k == 'det' else [r[len(M):] for r in E] if k == 'inv' else E
        if s is None: raise ValueError('no steps')
        if k == 'inv' and not d:
            if 'no inverse' not in a or 'no inverse' not in s: raise ValueError('singular: ' + s)
        elif k == 'det':
            last = s.split(': ')[-1].split('=')[-1]
            if Q(a) != want or Q(last) != want: raise ValueError('%s, steps %s' % (want, last))
        elif mat(a) != want or mat(s) != want: raise ValueError('steps ' + s)
    except Exception as e: wrong(q, a, e)
print('matrices:', len(P))

# 2: eigenvectors: A P = P diag, the steps' last matrix the answer
qs, P = [], []
for _ in range(N):
    n = R.choice([2, 3]); D = [R.randint(-3, 4) for _ in range(n)]
    while True:
        S = [[R.randint(-1, 2) for _ in range(n)] for _ in range(n)]
        I, d = rref([r + [int(i == j) for j in range(n)] for i, r in enumerate(S)])
        if rref(S)[1] in (1, -1): break
    I = [r[n:] for r in I]
    A = [[int(sum(S[i][k] * D[k] * I[k][j] for k in range(n))) for j in range(n)] for i in range(n)]
    qs.append('egv(%s)' % txt(A)); P.append((A, D))
none = 0
for q, a, s, (A, D) in zip(qs, ask(qs), steps(qs), P):
    try:
        if s is None: none += 1; print('none ', q, '->', a); continue
        V, n = mat(a), len(A)
        if mat(s) != V: raise ValueError('steps ' + s)
        L = []
        for c in range(n):
            v = [V[i][c] for i in range(n)]; w = [sum(A[i][j] * v[j] for j in range(n)) for i in range(n)]
            i = next(i for i in range(n) if v[i]); L.append(w[i] / v[i])
            if w != [L[-1] * x for x in v]: raise ValueError('column %d' % (c + 1))
        if L != sorted(D): raise ValueError('eigenvalues %s' % L)
        if not rref(V)[1]: raise ValueError('columns dependent')
    except Exception as e: wrong(q, a, e)
print('eigenvectors: %d, %d without steps' % (N, none))

ENV = {'exp': math.exp, 'sin': math.sin, 'cos': math.cos, 'sqrt': math.sqrt, 'ln': math.log, 'abs': abs, 'pi': math.pi}
def fn(e, v='x,y'):
    return eval('lambda %s: %s' % (v, re.sub(r'(\d+)/(\d+)', r'\1.0/\2', e.replace('^', '**'))), ENV)
def split(s):
    r, d, c = [], 0, ''
    for k in s:
        d += (k in '([') - (k in ')]')
        if k == ',' and not d: r.append(c.strip()); c = ''
        else: c += k
    return r + [c.strip()]

# 3: curl and div
qs, P = [], []
for i in range(N):
    F = [R.choice(['x*y', 'y*z^2', 'x^2-z', 'sin(x*y)', 'exp(z)*x', 'z', '-y', 'x*y*z', 'cos(y)+z', '3*x']) for _ in range(3)]
    qs.append(('curl' if i % 2 else 'div') + '([' + ','.join(F) + '])'); P.append(F)
for q, a, s, F in zip(qs, ask(qs), steps(qs), P):
    try:
        g, p, h = [fn(e, 'x,y,z') for e in F], [.7, -.4, 1.1], 1e-5
        def d(i, j):
            u, v = p[:], p[:]; u[j] += h; v[j] -= h
            return (g[i](*u) - g[i](*v)) / (2 * h)
        want = [d(2, 1) - d(1, 2), d(0, 2) - d(2, 0), d(1, 0) - d(0, 1)] if q[0] == 'c' else [d(0, 0) + d(1, 1) + d(2, 2)]
        got = [fn(e, 'x,y,z')(*p) for e in (split(a[1:-1]) if q[0] == 'c' else [a])]
        if s is None or len(got) != len(want) or any(abs(x - y) > 1e-6 for x, y in zip(got, want)): raise ValueError('%s %s' % (want, s))
    except Exception as e: wrong(q, a, e)
print('curl and div:', N)

# 4: critical points
qs = []
for _ in range(N):
    c = lambda: R.choice([-3, -2, -1, 1, 2, 3])
    k = R.randrange(5)
    qs.append('crit(' + ['x^3%+d*x*y%+d*y^3', '%d*x^2%+d*x*y%+d*y^2%+d*x+y', 'x^3%+d*x%+d*y^2%+d*x*y', 'x^4%+d*x^2%+d*y^2%+d*y', 'x^2*y%+d*x^2%+d*y^2%+d*x'][k] % tuple(c() for _ in range([2, 4, 3, 3, 3][k])) + ')')
qs = list(dict.fromkeys(qs)); none = 0
for q, a, s in zip(qs, ask(qs), steps(qs)):
    f = fn(q[5:-1])
    def grad(x, y, h=1e-4): return (f(x + h, y) - f(x - h, y)) / (2 * h), (f(x, y + h) - f(x, y - h)) / (2 * h)
    def hes(x, y, h=1e-3): return (f(x + h, y) - 2 * f(x, y) + f(x - h, y)) / h**2, (f(x, y + h) - 2 * f(x, y) + f(x, y - h)) / h**2, (f(x + h, y + h) - f(x + h, y - h) - f(x - h, y + h) + f(x - h, y - h)) / (4 * h * h)
    pts = []
    for i in range(-6, 7):
        for j in range(-6, 7):
            x, y = i + .13, j + .29
            try:
                for _ in range(60):
                    u, v = grad(x, y); p, r, t = hes(x, y); D = p * r - t * t
                    x, y = x - (r * u - t * v) / D, y - (p * v - t * u) / D
                if max(map(abs, grad(x, y))) < 1e-5 and max(abs(x), abs(y)) < 500 and not any(abs(x - X) + abs(y - Y) < 1e-2 for X, Y in pts): pts.append((x, y))
            except (ZeroDivisionError, OverflowError): pass
    try:
        if 'could not' in a or 'line' in a: none += 1; print('none ', q, '->', a); continue
        got = [(w, fn(X)(0, 0), fn(Y)(0, 0)) for w, X, Y in ((p.split('=')[0], *split(p.split('=', 1)[1][1:-1])) for p in split(a))] if '=' in a else []
        for w, X, Y in got:
            p, r, t = hes(X, Y); D = p * r - t * t
            if max(map(abs, grad(X, Y))) > 1e-4: raise ValueError('not critical: %s %s' % (X, Y))
            if w != ('unknown' if abs(D) < 1e-4 else 'saddle' if D < 0 else 'min' if p > 0 else 'max'): raise ValueError('%s %s: D=%s fxx=%s' % (w, (X, Y), D, p))
        for X, Y in pts:
            if not any(abs(X - x) + abs(Y - y) < 2e-2 for _, x, y in got): raise ValueError('missing %s %s' % (X, Y))
        if s is None and got: raise ValueError('no steps')
    except Exception as e: wrong(q, a, e)
print('critical points: %d, %d without an answer' % (len(qs), none))

# 5: limits: f along rays and curves close to the point
qs, P = [], []
T = ['x^2', 'x*y', 'y^2', 'x^3', 'x^2*y', 'x*y^2', 'y^3', 'x^4', 'x^2*y^2', 'x*y^3', 'x', 'y']
Dn = ['x^2+y^2', 'x^2+y^2', '2*x^2+y^2', 'x^2+x*y+y^2', 'x^4+y^2', 'x^2+y^4', 'x^2-y^2', 'x+y', 'x^4+y^4', 'x^2+y^2+x^3', 'x-y^2']
for _ in range(2 * N):
    f = '(%s%s)/(%s)' % (R.choice(T), R.choice(['', '', '+' + R.choice(T), '-' + R.choice(T)]), R.choice(Dn))
    qs.append('limit(%s,[x,y],[0,0])' % f); P.append(f)
none = 0
for q, a, s, e in zip(qs, ask(qs), steps(qs), P):
    f, v = fn(e), []
    for r in (1e-2, 1e-3):
        for k in range(48):
            t = k * math.pi / 24 + .01; w = [(r * math.cos(t), r * math.sin(t))]
            c = 3 * math.tan(k * math.pi / 48 - .7)
            for p in range(2, 7): w += [(r, c * r**p), (c * r**p, r), (r, -r + c * r**p), (r, r + c * r**p), (r * r + c * r**p, r), (-r * r + c * r**p, r)]
            for x, y in w:
                try: v.append((r, f(x, y)))
                except ZeroDivisionError: pass
    lo = [x for r, x in v if r == 1e-3]
    try:
        if 'could not' in a: none += 1; print('none ', q); continue
        if a.startswith('does not exist'):
            if max(lo) - min(lo) < 1e-2 and max(map(abs, lo)) < 100: raise ValueError('%s to %s near the point' % (min(lo), max(lo)))
        else:
            z = fn(a)(0, 0)
            if max(abs(x - z) for x in lo) > .05: raise ValueError('%s to %s near the point' % (min(lo), max(lo)))
        if s is None: raise ValueError('no steps')
    except Exception as e: wrong(q, a, e)
print('limits: %d, %d without an answer' % (len(qs), none))

# 6: |a x+b| + c |d x+e| = f x + g: piece by piece
qs, P = [], []
for _ in range(N):
    p = [R.choice([1, 1, 2, -1, 3]), R.randint(-5, 5), R.choice([1, 1, -1, 2, -2]), R.choice([1, 1, 2, -1]), R.randint(-5, 5), R.choice([0, 0, 0, 1, -2]), R.randint(-3, 9)]
    qs.append('solve(abs(%d*x%+d)%+d*abs(%d*x%+d)=%d*x%+d,x)' % tuple(p)); P.append(p)
none = 0
for q, a, s, (A, b, c, d, e, m, g) in zip(qs, ask(qs), steps(qs), P):
    cut = sorted({Q(-b, A), Q(-e, d)}); z = set(); whole = False
    f = lambda x: abs(A * x + b) + c * abs(d * x + e) - m * x - g
    ends = [cut[0] - 1000] + cut + [cut[-1] + 1000]
    for u, v in zip(ends, ends[1:]):
        U, V = f(u), f(v)
        if U == V == 0: whole = True
        elif U * V <= 0: z.add(u - U * (v - u) / (V - U))
    try:
        if s is None: none += 1; print('none ', q, '->', a); continue
        if whole: continue # (an interval: looked at by hand)
        got = {Q(eval(re.sub(r'(\d+)', r'Q(\1)', p.split('=')[1]))) for p in split(a)} if '=' in a else set()
        if got != z: raise ValueError('%s' % sorted(z))
        last = {Q(eval(re.sub(r'(\d+)', r'Q(\1)', p))) for p in re.findall(r'x=([^,]+)', s.split(': ')[-1])}
        if last != z: raise ValueError('steps ' + s)
    except Exception as e: wrong(q, a, e)
print('two absolute values: %d, %d without steps' % (N, none))
print('%d wrong' % bad)
