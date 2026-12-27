"""Numeric evaluation of giac text, without giac: parser, complex-safe functions, quadrature."""
import cmath, functools, math, re

class Unsupported(Exception): pass      # text this evaluator does not know
class NoRef(Exception): pass            # quadrature did not converge
BAD = (ZeroDivisionError, OverflowError, ValueError)

# signs of the arguments of sqrt, abs, ln...: where they change, the integrand has an edge or a kink
SIG = []
CPLX = [False]                          # an intermediate value left the reals

def real(z): return not isinstance(z, complex)
def mark(z):
    if real(z): SIG.append(z > 0)
def cx(z):
    CPLX[0] = True
    return complex(z)
def pow_(a, b):
    if real(a) and real(b):
        if float(b).is_integer(): return a ** b
        mark(a)
        if a >= 0: return a ** b
    return cx(a) ** b
def sqrt_(a):
    mark(a)
    return math.sqrt(a) if real(a) and a >= 0 else cmath.sqrt(cx(a))
def ln_(a):
    mark(a)
    return math.log(a) if real(a) and a > 0 else cmath.log(cx(a))
def abs_(a): mark(a); return abs(a)
def sign_(a):
    if not real(a): return a / abs(a)
    mark(a); return (a > 0) - (a < 0) + 0.0
def both(name, ok=lambda a: True):
    r, c = getattr(math, name), getattr(cmath, name)
    return lambda a: r(a) if real(a) and ok(a) else c(cx(a))
def surd_(a, n):
    return -((-a) ** (1 / n)) if real(a) and a < 0 and n % 2 == 1 else pow_(a, 1 / n)
def real_only(f):
    def g(a):
        if not real(a): raise Unsupported('complex argument')
        return f(a)
    return g

def roots(q):
    n = len(q) - 1
    z = [(0.4 + 0.9j) ** k * (1 + max(abs(c / q[0]) for c in q[1:])) ** 0.5 for k in range(n)]
    for _ in range(2000):
        d = 0
        for i in range(n):
            v = 0
            for c in q: v = v * z[i] + c / q[0]
            for j in range(n):
                if j != i: v /= z[i] - z[j]
            z[i] -= v; d = max(d, abs(v))
        if d < 1e-14 * (1 + max(map(abs, z))): break
    return z
@functools.lru_cache(None)
def rootof_t(p, q):
    r = [z.real for z in roots(q) if abs(z.imag) < 1e-9]
    if not r: raise Unsupported('rootof without a real root')
    a, v = max(r), 0.0                  # giac: the largest real root
    for c in p: v = v * a + c
    return v
def rootof_(p, q=None):
    if q is None: p, q = p
    if not all(real(c) for c in p + q): raise Unsupported('rootof')
    return rootof_t(tuple(p), tuple(q))

cosh, sinh, sin, cos = both('cosh'), both('sinh'), both('sin'), both('cos')
in1 = lambda a: abs(a) <= 1
def acosh_(a): mark(a - 1 if real(a) else a); return both('acosh', lambda a: a >= 1)(a)
FN = dict(sqrt=sqrt_, ln=ln_, log=ln_, abs=abs_, sign=sign_, exp=both('exp'), sin=sin, cos=cos, tan=both('tan'),
          sec=lambda a: 1 / cos(a), csc=lambda a: 1 / sin(a), cot=lambda a: cos(a) / sin(a), sinh=sinh, cosh=cosh,
          tanh=both('tanh'), asin=both('asin', in1), acos=both('acos', in1), atan=both('atan'), asinh=both('asinh'),
          acosh=acosh_, atanh=both('atanh', lambda a: abs(a) < 1), surd=surd_, rootof=rootof_,
          erf=real_only(math.erf), erfc=real_only(math.erfc), log10=lambda a: ln_(a) / math.log(10))
ALIAS = {'arcsin': 'asin', 'arccos': 'acos', 'arctan': 'atan', 'int': 'integrate'}
CONST = {'pi': math.pi, 'e': math.e, 'i': 1j, 'infinity': math.inf, 'inf': math.inf}

TOK = re.compile(r'\s*(?:(\d+\.?\d*(?:e[-+]?\d+)?(?![\w.])|\d+\.?\d*|\.\d+)|([A-Za-z_]\w*)|(\S))')

class Parser:
    """text to a Python expression over the variables, with implicit products and sin^2(x)"""
    def __init__(s, text):
        s.t = [m.groups() for m in TOK.finditer(text.replace('π', 'pi').strip())]
        s.p = 0; s.free = set()
    def peek(s): return s.t[s.p] if s.p < len(s.t) else (None, None, None)
    def op(s, *c):
        if s.peek()[2] and s.peek()[2] in c: s.p += 1; return s.t[s.p - 1][2]
    def need(s, c):
        if not s.op(c): raise Unsupported('syntax near token %d: %s' % (s.p, s.peek()))
    def parse(s):
        r = s.sum()
        if s.p < len(s.t): raise Unsupported('syntax near token %d: %s' % (s.p, s.peek()))
        return r
    def sum(s):
        r = s.prod()
        while o := s.op('+', '-'): r = f'({r}{o}{s.prod()})'
        return r
    def prod(s):
        r = s.unary()
        while True:
            if o := s.op('*', '/'): r = f'({r}{o}{s.unary()})'
            elif s.peek()[0] or s.peek()[1] or s.peek()[2] == '(': r = f'({r}*{s.power()})'
            else: return r
    def unary(s):
        if o := s.op('+', '-'): return f'({o}{s.unary()})'
        return s.power()
    def power(s):
        r = s.atom()
        if s.op('^'): return f'pow_({r},{s.unary()})'
        return r
    def args(s, close=')'):
        a = [s.sum()]
        while s.op(','): a.append(s.sum())
        s.need(close)
        return a
    def atom(s):
        n, w, c = s.peek(); s.p += 1
        if n: return repr(float(n))
        if c == '(': r = s.sum(); s.need(')'); return r
        if c == '[': return '[' + ','.join(s.args(']')) + ']'
        if not w: raise Unsupported('syntax near token %d: %s' % (s.p - 1, (n, w, c)))
        w = ALIAS.get(w, w)
        if w in ('integrate', 'diff'):
            s.need('('); outer = s.free; s.free = set(); f = s.sum(); s.need(',')
            v = s.peek()[1]; s.p += 1; inner = s.free; s.free = outer | (inner - {v})
            b = s.args() if s.op(',') else (s.need(')') or [])
            if w == 'diff' or not b: s.free.add(v)
            if w == 'diff' and not b: return f'diff_(lambda {v}:{f},{v})'
            if w == 'integrate' and len(b) in (0, 2):
                return f'inner_(lambda {v}:{f},{",".join(b) if b else f"BASE,{v}"})'
            raise Unsupported(w)
        if w in FN:
            e = s.unary() if s.op('^') else None
            s.need('('); r = f'{w}_f({",".join(s.args())})'
            return f'pow_({r},{e})' if e else r
        if s.peek()[2] == '(' and w not in CONST and len(w) > 1: raise Unsupported('function ' + w)
        if w in CONST: return f'C_{w}'
        s.free.add(w); return w

GL = {3: ((0, 8 / 9), (.6 ** .5, 5 / 9)),
      5: ((0, 128 / 225), (0.5384693101056831, 0.47862867049936647), (0.9061798459386640, 0.23692688505618908))}
def gauss(f, a, b, n=5):
    m, h = (a + b) / 2, (b - a) / 2
    return h * sum(w * (f(m + h * x) + f(m - h * x)) / (1 if x else 2) for x, w in GL[n])

def diff_(f, x):
    h = 1e-3 * max(1, abs(x)) ** .5
    return (8 * (f(x + h) - f(x - h)) - f(x + 2 * h) + f(x - 2 * h)) / (12 * h)
def inner_(f, a, b):
    if a == b: return 0.0
    if abs(b - a) < 0.2: return gauss(f, a, b)
    return quad(f, a, b)[0]

ENV = {k + '_f': v for k, v in FN.items()} | {'C_' + k: v for k, v in CONST.items()} | dict(pow_=pow_, diff_=diff_, inner_=inner_)

def compile_(text, var=None, params={}, base=0.0):
    """function of var (no var: a number); an indefinite integral in the text starts at base"""
    p = Parser(text); src = p.parse()
    miss = p.free - {var} - set(params)
    if miss: raise Unsupported('unknown names ' + ','.join(sorted(miss)))
    return eval(f'lambda {var or "_"}=0:{src}', {**ENV, **params, 'BASE': base})
def names(text):
    p = Parser(text); p.parse(); return p.free

def probe(f, x):
    """(value or None, signature, real?)"""
    SIG.clear(); CPLX[0] = False
    try: v = f(x)
    except BAD: return None, tuple(SIG), not CPLX[0]
    if isinstance(v, complex) and not CPLX[0] and v.imag == 0: v = v.real
    ok = cmath.isfinite(v)
    return (v if ok else None), tuple(SIG), not CPLX[0] and real(v)

def de(f, a, b):
    """double exponential rule; (value, error estimate)"""
    def term(t):
        s = math.pi / 2 * math.sinh(t)
        try:
            if b == math.inf: d = math.exp(s); x, w = a + d, d * math.pi / 2 * math.cosh(t)
            elif a == -math.inf: d = math.exp(s); x, w = b - d, d * math.pi / 2 * math.cosh(t)
            else:
                d = (b - a) / (1 + math.exp(2 * abs(s)))
                x = a + d if s < 0 else b - d
                if x == a and a or x == b and b: return 0.0
                w = (b - a) * math.pi / 4 * math.cosh(t) / math.cosh(s) ** 2
            if w == 0: return 0.0
            v = f(x) * w
            return v if cmath.isfinite(v) else 0.0
        except BAD: return 0.0
    h, T = 0.5, 4.5
    s = sum(term(k * h) for k in range(-9, 10)); old = s * h
    for _ in range(5):
        h /= 2
        s += sum(term(k * h) for k in range(-int(T / h), int(T / h) + 1) if k % 2)
        new = s * h; err = abs(new - old); old = new
        if err < 1e-10 * (1 + abs(new)): break
    return old, err

def order(f, s, d):
    """f ~ |x-s|^-p near s on the side d (s infinite: ~ x^-p): p, and f's sign there"""
    if math.isinf(s): u, v = (math.copysign(X, s) for X in (1e4, 1e7))
    else: u, v = s + d * 1e-7, s + d * 1e-4
    a, b = probe(f, u)[0], probe(f, v)[0]
    if not a or not b: return None, 0
    return math.log(abs(a) / abs(b)) / math.log(1e3), a

def quad(f, a, b):
    """(value, note). Splits at edges, kinks and poles; note 'divergent': value is +-inf or nan"""
    if a > b: v, n = quad(f, b, a); return -v, n
    lo, hi = max(a, min(b, 0) - 50), min(b, max(a, 0) + 50)
    N = 200; xs = [lo + (hi - lo) * (k + 0.4142) / N for k in range(N)]
    pr = [probe(f, x) for x in xs]; cut = set()
    if a == -math.inf and b == math.inf: cut.add(0.0)
    for k in range(N - 1):
        if pr[k][1] != pr[k + 1][1]:
            l, r = xs[k], xs[k + 1]
            for _ in range(60):
                m = (l + r) / 2
                if probe(f, m)[1] == pr[k][1]: l = m
                else: r = m
            cut.add(round(r, 13) if abs(round(r, 13) - r) < 1e-13 else r)
        if 0 < k and all(pr[j][0] is not None for j in (k - 1, k, k + 1)) and \
                abs(pr[k][0]) >= max(abs(pr[k - 1][0]), abs(pr[k + 1][0])):
            g = lambda x: (lambda v: math.inf if v is None else abs(v))(probe(f, x)[0])
            l, r = xs[k - 1], xs[k + 1]
            for _ in range(90):
                u, v = l + (r - l) * .382, l + (r - l) * .618
                if g(u) > g(v): r = v
                else: l = u
            m = round((l + r) / 2, 12) if abs(round((l + r) / 2, 9) - (l + r) / 2) < 1e-12 else (l + r) / 2
            if g(m) > 1e4 * (1 + abs(pr[k - 1][0])): cut.add(m)
    pts = [a] + sorted(c for c in cut if a < c < b) + [b]
    inf = []
    for l, r in zip(pts, pts[1:]):
        for s, d in ((l, 1), (r, -1)):
            p, v = order(f, s, d)
            if p is not None and (p < 1.001 if math.isinf(s) else p > 0.999): inf.append(v)
    if inf:
        if all(real(v) and v > 0 for v in inf): return math.inf, 'divergent'
        if all(real(v) and v < 0 for v in inf): return -math.inf, 'divergent'
        return math.nan, 'divergent'
    def rec(l, r, depth):
        v, e = de(f, l, r)
        if e < 1e-8 * (1 + abs(v)): return v
        if depth == 0 or math.isinf(l) or math.isinf(r): raise NoRef()
        m = (l + r) / 2
        return rec(l, m, depth - 1) + rec(m, r, depth - 1)
    return sum(rec(l, r, 9) for l, r in zip(pts, pts[1:])), ''
