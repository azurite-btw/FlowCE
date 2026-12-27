#!/usr/bin/env python3
"""check.py <binary> <corpus> <out>: run each integral, check the answer numerically (see numeval.py).

out: one line per case, tab separated: class, ms, note, integral, answer. Classes:
  correct      derivative equals the integrand at every sample point (definite: equals the quadrature;
               infinity or undef for a divergent integral)
  decimal      right, but with decimals the input does not have
  unevaluated  integrate( is left in the answer, and what is there is right
  wrong        a value differs (the note says where); also a wrong partly evaluated answer
  error        undef, a message, no answer or a crash; timeout: no answer after 20 s
  unverified   this checker has no verdict (the note says why): read it by hand
Tags that begin a note mark weaker right answers: jump (discontinuous where the integrand is not),
complex (not real at points where the integrand is), neg-param (indefinite: fails for a = -1.7 or k = -1.3).
"""
import collections, math, multiprocessing, os, re, resource, signal, subprocess, sys, time
import numeval as ne

LIMIT, PROCS, FLAGS = 20, 6, ['-i', '-a', '-p', '-T']
SETS = [dict(a=1.7, b=0.9, c=2.3, k=1.3, m=2.1, p=0.7, r=1.9, s=1.1, t=0.8, u=1.5, x=1.2, y=1.8), dict(a=0.6, b=2.2, c=0.8, k=2.9, m=1.4, p=1.6, r=2.7, s=2.4, t=1.9, u=0.7, x=2.5, y=0.6)]
NEG = [dict(SETS[0], a=-1.7), dict(SETS[0], k=-1.3)]

def split(text):
    """arguments of integrate(...), or None when the text is something else"""
    if not text.startswith('integrate('): return None
    d, out, cur = 0, [], ''
    for i, ch in enumerate(text[10:]):
        if ch == ')' and d == 0: return out + [cur.strip()] if i == len(text) - 11 else None
        d += (ch in '([') - (ch in ')]')
        if ch == ',' and d == 0: out.append(cur.strip()); cur = ''
        else: cur += ch

def show(z): return '%.6g' % z if ne.real(z) else '%.4g%+.4gi' % (z.real, z.imag)

def domain(f):
    """runs of neighbouring grid points where the integrand is real and not huge"""
    for w, n in ((0.0737, 170), (0.0037, 170)):
        xs = [w * (k + 0.4142) for k in range(-n, n)]
        runs = [[]]
        for x in xs:
            v, _, ok = ne.probe(f, x)
            if v is not None and ok and abs(v) < 1e6: runs[-1].append((x, v))
            elif runs[-1]: runs.append([])
        runs = [r for r in runs if len(r) > 5]
        if runs: return runs, w
    return [], w

def slope(F, x, v, h0):
    """the numeric derivative of F at x that is closest to v, over several steps;
    (it, F(x), how far off round-off in F can put it)"""
    best = None; F0 = F(x)
    for h in (h0, h0 / 5, h0 / 30, h0 / 300, h0 / 1e4, h0 / 1e5):
        try: d = (8 * (F(x + h) - F(x - h)) - F(x + 2 * h) + F(x - 2 * h)) / (12 * h)
        except ne.BAD: continue
        if best is None or abs(d - v) < abs(best - v): best, hb = d, h
    if best is None: return None, F0, 0
    noise = max(abs(F(x + t) - 2 * F(x) + F(x - t)) for t in (1e-6, 1.7e-6, 2.3e-6))
    return best, F0, 4 * noise / hb

def indefinite(ftext, var, ans, params):
    """(ok, note)"""
    f = ne.compile_(ftext, var, params)
    runs, w = domain(f)
    if not runs: return None, 'integrand not real on the grid'
    pick = runs if len(runs) <= 6 else [runs[i * (len(runs) - 1) // 5] for i in range(6)]
    tags, bad, n, unsure = set(), [], 0, 0
    partial = 'integrate(' in ans
    F = ne.compile_(ans, var, params)
    for run in pick:
        # evenly, and near 0, where a small wrong term is not lost under x^5
        at = {int((q + .5) / 24 * len(run)) for q in range(24)}
        at |= {min(range(len(run)), key=lambda i: abs(run[i][0] - z)) for z in (-1.1, -.7, -.3, -.04, .04, .3, .7, 1.1)}
        for x, v in (run[i] for i in sorted(at)):
            n += 1
            G = ne.compile_(ans, var, params, base=x) if partial else F
            try: d, F0, off = slope(G, x, v, w / 8)
            except ne.BAD: d = None
            if d is None: bad.append(f'{var}={x:.4g}: answer undefined, f={show(v)}'); continue
            err = abs(d - v); tol = 1e-5 * abs(v) + 1e-10 * (1 + abs(F0))
            if tol < err <= tol + off: unsure += 1
            elif err > tol: bad.append(f"{var}={x:.4g}: F'={show(d)} f={show(v)}")
            if not ne.real(F0) and abs(F0.imag) > 1e-9 * (1 + abs(F0)): tags.add('complex')
    if bad: return False, f'{len(bad)}/{n} points, {bad[0]}'
    if unsure > n / 3: return None, f'round-off hides the derivative at {unsure}/{n} points'
    if not partial:
        for run in pick:
            for (x, _), (y, _) in zip(run, run[1:]):
                try:
                    g3, g5, D = ne.gauss(f, x, y, 3), ne.gauss(f, x, y), F(y) - F(x)
                    tol = 50 * abs(g5 - g3) + 1e-4 * (1 + abs(D) + abs(F(x)))
                    if abs(D - g5) <= tol: continue
                    s = (y - x) / 8
                    if abs(sum(ne.gauss(f, x + i * s, x + i * s + s) for i in range(8)) - g5) < tol:
                        tags.add('jump'); where = x
                except ne.BAD: pass
    note = ' '.join(sorted(tags))
    return True, note + (f' near {var}={where:.3g}' if 'jump' in tags else '')

def definite(args, ans, params):
    f = ne.compile_(args[0], args[1], params)
    lo, hi = (ne.compile_(t, None, params)() for t in args[2:])
    ref, note = ne.quad(f, lo, hi)
    if note == 'divergent':
        if 'undef' in ans: return True, 'divergent'
        v = ne.compile_(ans, None, params)()
        return ref == v, f'divergent ({ref}), answer {show(v)}'
    if 'undef' in ans: return None, ''
    v = ne.compile_(ans, None, params)()
    return abs(v - ref) <= 1e-6 * (1 + abs(ref)), f'value {show(v)}, quadrature {show(ref)}'

def judge(problem, ans):
    """(class, note)"""
    if not ans or re.search(r'[Ee]rror|recursion|[Bb]ad |[Ii]nterrupted|memory', ans): return 'error', ans[:60]
    if ans[0] == '[': return 'error', 'a list, not a value'
    args = split(problem)
    if not args or len(args) not in (2, 4): return 'unverified', 'not a plain integral'
    undef = 'undef' in ans
    try:
        if undef and len(args) == 2: return 'error', 'undef'
        symbolic = ne.names(args[0]) - {args[1]}
        if len(args) == 4: symbolic |= ne.names(args[2]) | ne.names(args[3])
        test = (lambda p: indefinite(args[0], args[1], ans, p)) if len(args) == 2 else (lambda p: definite(args, ans, p))
        note = ''
        for p in SETS if symbolic else [{}]:
            ok, why = test(p)
            if ok is None: return ('error', 'undef') if undef else ('unverified', why)
            if not ok: return 'wrong', why + (f' ({", ".join(f"{k}={p[k]}" for k in sorted(symbolic))})' if symbolic else '')
            note = note or (why if len(args) == 2 or 'divergent' in why else '')
        if symbolic and not note and len(args) == 2:
            for p in NEG:
                if any(p[k] < 0 for k in symbolic):
                    try: ok, why = test(p)
                    except (ne.Unsupported, ne.NoRef, *ne.BAD): continue
                    if ok is False: note = f'neg-param {why} ({", ".join(f"{k}={p[k]}" for k in sorted(symbolic))})'; break
    except ne.Unsupported as e: return 'unverified', str(e)
    except ne.NoRef: return 'unverified', 'quadrature did not converge'
    except ne.BAD as e: return 'unverified', f'{type(e).__name__}: {e}'
    if 'integrate(' in ans: return 'unevaluated', note
    dec = r'\d\.\d|\d\.(?!\d)|\de-?\d'
    if re.search(dec, ans) and not re.search(dec, problem): return 'decimal', note
    return 'correct', note

def limits():
    resource.setrlimit(resource.RLIMIT_AS, (1 << 30, 1 << 30))  # six at once fit in the PC's memory

def case(job):
    binary, problem = job
    try:
        p = subprocess.run([binary, *FLAGS, '-e', problem], capture_output=True, text=True, timeout=LIMIT, preexec_fn=limits)
    except subprocess.TimeoutExpired: return 'timeout', LIMIT * 1000.0, '', problem, ''
    m = re.search(re.escape(problem) + r' -> (.*)  @@([\d.]+)\s*$', p.stdout, re.S)
    if not m: return 'error', 0.0, f'no answer, exit code {p.returncode}', problem, ''
    ans = ' '.join(m[1].split())
    if p.returncode: return 'error', float(m[2]), f'exit code {p.returncode}', problem, ans
    def late(*_): raise TimeoutError
    signal.signal(signal.SIGALRM, late); signal.alarm(20)
    try: c, note = judge(problem, ans)
    except TimeoutError: c, note = 'unverified', 'the check took over 20 s'
    finally: signal.alarm(0)
    return c, float(m[2]), note, problem, ans

if __name__ == '__main__':
    if len(sys.argv) != 4: sys.exit(__doc__)
    binary, corpus, out = os.path.abspath(sys.argv[1]), sys.argv[2], sys.argv[3]
    todo = [l.strip() for l in open(corpus) if l.strip() and l[0] != '#']
    t = time.time()
    with multiprocessing.Pool(PROCS) as pool: res = pool.map(case, [(binary, q) for q in todo], chunksize=1)
    with open(out, 'w') as o:
        for c, ms, note, q, ans in res: o.write(f'{c}\t{ms:.1f}\t{note}\t{q}\t{ans}\n')
    n = collections.Counter(r[0] for r in res)
    print(', '.join(f'{k} {v}' for k, v in n.most_common()), f'({len(res)} cases, {time.time() - t:.0f} s)')
