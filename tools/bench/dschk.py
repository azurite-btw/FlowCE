#!/usr/bin/env python3
"""Random problems of build 88 on the PC build, checked by numbers, not by giac: systems of differential equations
(the answer put into both equations and the given values), the domain of f and g combined with a sine, cosine or tan
(against where Python can work it out), systems of inequalities with |x| or a root (the region against a grid, corners on
two borders). usage: dschk.py [how many of each] [seed]"""
import cmath, math, os, random, re, subprocess, sys

N = int(sys.argv[1]) if len(sys.argv) > 1 else 60
R = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
B = os.path.expanduser('~/Projects/flowce-bench')
H = os.environ.get('HOSTGIAC', B + '/host/bin/hostgiac-worktree')


def ask(qs):
    f = B + '/tmp/dschk%d.txt' % os.getpid()
    open(f, 'w').write('\n'.join(qs) + '\n')
    o = subprocess.run([H, '-p', '-k', '-f', f], capture_output=True, text=True).stdout.split('\n')
    os.remove(f)
    d = dict(l.split(' -> ', 1) for l in o if ' -> ' in l)
    return [d.get(q, 'NOTHING') for q in qs]


ENV = {'exp': cmath.exp, 'sin': cmath.sin, 'cos': cmath.cos, 'tan': cmath.tan, 'ln': cmath.log, 'abs': abs, 'sqrt': cmath.sqrt, 'pi': math.pi}


def val(e, **v):
    return eval(e.replace('^', '**'), dict(ENV, **v))


def sides(s):  # split at the commas outside parentheses
    r, d, c = [], 0, ''
    for k in s:
        d += (k in '([') - (k in ')]')
        if k == ',' and not d: r.append(c.strip()); c = ''
        else: c += k
    return r + [c.strip()]


bad = 0


def wrong(q, a, why):
    global bad
    bad += 1
    print('WRONG', q, '->', a, '|', why)


def lin(a, b, f):
    t = ''.join('%+d*%s' % (k, n) for k, n in ((a, 'x'), (b, 'y')) if k) + ('+' + f if f else '')
    return t.lstrip('+') or '0'


# 1: systems of differential equations
qs, sys_ = [], []
for _ in range(N):
    m = [R.randint(-4, 4) for _ in range(4)]
    f = [R.choice(['', '', '', 't', '3', 'exp(t)', 'sin(t)']) for _ in range(2)]
    if R.random() < .5: f = ['', '']
    ic = [R.randint(-3, 3) for _ in range(2)] if R.random() < .5 else None
    F = [lin(m[0], m[1], f[0]), lin(m[2], m[3], f[1])]
    qs.append("x'=%s,y'=%s" % tuple(F) + (',x(0)=%d,y(0)=%d' % tuple(ic) if ic else ''))
    sys_.append((F, ic))
none = 0
for q, a, (F, ic) in zip(qs, ask(qs), sys_):
    p = sides(a)
    if len(p) != 2 or not p[0].startswith('x=') or not p[1].startswith('y='):
        none += 1; print('none ', q, '->', a); continue
    try:
        g = lambda t: [val(p[i][2:], t=t, C1=.7, C2=-1.3) for i in (0, 1)]
        for t in (.31, .83):
            h = 1e-5
            u, w, v = g(t - h), g(t + h), g(t)
            for i in (0, 1):
                d, r = (w[i] - u[i]) / (2 * h), val(F[i], t=t, x=v[0], y=v[1])
                if abs(d - r) > 1e-4 * (1 + abs(r) + abs(v[0]) + abs(v[1])): raise ValueError('equation %d: %s, %s' % (i + 1, d, r))
        if ic and any(abs(x - k) > 1e-6 for x, k in zip(g(0), ic)): raise ValueError('the given values: %s' % g(0))
        if not ic and ('C1' not in a or 'C2' not in a): raise ValueError('a constant is missing')
    except Exception as e: wrong(q, a, e)
print('systems of differential equations: %d, %d without an answer' % (N, none))

# 2: domains
A = ['x', '2x', 'x/2', '3x', 'x+pi/3', '2x-pi/4']
TR = ['sin(%s)', 'cos(%s)', 'tan(%s)', '2*sin(%s)-1', '2*cos(%s)+1', 'sin(%s)^2', 'sin(%s)+2']
qs = []
for _ in range(N):
    t = R.choice(TR) % R.choice(A)
    qs.append(R.choice(['combfg(f(x)/g(x),f=%s,g=%s)' % (R.choice(['x', '1', '1/x', 'sqrt(x)', 'x^2-1']), t),
                        'combfg(f(g(x)),f=%s,g=%s)' % (R.choice(['sqrt(x)', 'ln(x)', '1/x']), t)]))
silent = 0
for q, a in zip(qs, ask(qs)):
    r = a.split('  ~ domain: ')
    if len(r) < 2: silent += 1; print('silent', q, '->', a); continue
    f, g = re.match(r'.*,f=(.*),g=(.*)\)$', q).groups()
    im = lambda s: re.sub(r'(\d)x', r'\1*x', s)
    comp = 'f(g(x))' in q
    def there(x):
        try:
            v = val(im(g), x=x)
            if comp:
                v = v.real if isinstance(v, complex) else v
                if f == 'sqrt(x)': return v >= 0
                if f == 'ln(x)': return v > 0
                return abs(v) > 1e-9
            if f == 'sqrt(x)' and x < 0 or f == '1/x' and x == 0: return False
            return abs(v) > 1e-9
        except (ValueError, ZeroDivisionError): return False
    def said(x):
        if r[1] == 'all real numbers': return True
        ps = sides(r[1])
        cond = lambda s, n: eval(s.replace('^', '**').replace('!=', ' != '), {'x': x, 'n': n, 'pi': math.pi})
        inter = [s for s in ps if '<' in s and 'n' in s]
        if inter: return any(cond(s, n) for s in inter for n in range(-9, 10))
        return all(cond(s, 0) if '>' in s or '<' in s else all(abs(x - val(s.split('!=')[1], n=n).real) > 1e-7 for n in range(-40, 41)) for s in ps)
    try:
        for k in range(400):
            x = -9.013 + .0457 * k
            if there(x) != said(x): raise ValueError('at %.4f: %s, said %s' % (x, there(x), said(x)))
        for k in range(-24, 25): # (the zeros themselves)
            x = k * math.pi / 12
            if 'tan' in q or comp and f != '1/x': continue
            if there(x) != said(x): raise ValueError('at %d pi/12: %s, said %s' % (k, there(x), said(x)))
    except Exception as e: wrong(q, a, e)
print('domains: %d, %d without one' % (N, silent))

# 3: systems of inequalities
BD = ['abs(x)', 'abs(x-1)', '2-abs(x)', '3-abs(x+1)', 'sqrt(x)', 'sqrt(x+2)', 'sqrt(4-x^2)', '1-sqrt(x)', '2*abs(x)-1', 'x', '2', '-1', 'x/2+1', 'x^2-2', '4-x^2', '0']
qs = []
for _ in range(N):
    b = R.sample(BD[:9], R.choice([1, 1, 2])) + R.sample(BD[9:], R.choice([1, 1, 2]))
    qs.append('solve([%s],[x,y])' % ','.join('y%s%s' % (R.choice(['<', '>', '<=', '>=']), e) for e in b))
no = 0
for q, a in zip(qs, ask(qs)):
    def holds(l, x, y, e=0):
        for s in l:
            m = re.match(r'(.+?)(<=|>=|<|>)(.+)$', s)
            u, v = val(m[1], x=x, y=y), val(m[3], x=x, y=y)
            if isinstance(u, complex) and abs(u.imag) > 1e-12 or isinstance(v, complex) and abs(v.imag) > 1e-12: return False
            u, v = complex(u).real, complex(v).real
            if not {'<': u < v + e, '>': u > v - e, '<=': u <= v + e, '>=': u >= v - e}[m[2]]: return False
        return True
    l = sides(q[7:-8])
    if 'could not' in a or 'NOTHING' in a: no += 1; print('none ', q, '->', a); continue
    t = a.split('  ~ ')
    try:
        for i in range(90):
            for j in range(90):
                x, y = -6.03 + .1347 * i, -6.07 + .1361 * j
                k = holds(l, x, y)
                if k != (False if t[0] == 'no solution' else True if t[0] == 'all points' else holds(sides(t[0]), x, y)): raise ValueError('at (%.3f, %.3f)' % (x, y))
        for c in re.findall(r'\(([^()]*(?:\([^()]*\))?[^()]*), ([^()]*(?:\([^()]*\))?[^()]*)\)', t[1]) if len(t) > 1 and '...' not in t[1] else []:
            x, y = complex(val(c[0])).real, complex(val(c[1])).real
            if not any(holds(l, x + d, y + .004 * w, 1e-3) for w in range(-80, 81) for d in (0, .01, -.01, .03, -.03)): raise ValueError('corner %s off the region' % (c,))
    except Exception as e: wrong(q, a, e)
print('systems of inequalities: %d, %d without an answer' % (N, no))
print('%d wrong' % bad)
sys.exit(bad > 0)
