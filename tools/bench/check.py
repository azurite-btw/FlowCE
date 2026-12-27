#!/usr/bin/env python3
"""check.py quick [area...] | full | ref <state>       (areas: ui history graph steps analyze math; quick alone: ui)
Builds the working tree, installs it as the state "dev" and compares it with the reference build (the state named in ref/STATE).
quick: a few scenes of the areas named, while working. full: everything, once, before packing a test build.
Prints one line per check, details of failures only; exit code 1 if any failed. A scene that differs is run again: the emulator's
clock sometimes jumps 1-2 s and turns a press into a hold. Its screens stay in tmp/check when it differs each time.
The parts run side by side, at most EMUS emulators at once (a few MB each).
ref <state>: from now on compare with that state (do it once a test build is accepted). NOBUILD=1: test "dev" as it is."""
import sys, os, subprocess, glob, shutil, time, threading
from concurrent.futures import ThreadPoolExecutor
KB = os.path.dirname(os.path.abspath(__file__)); os.chdir(KB); os.environ['KB'] = KB
for l in open('env.sh'):
    if 'KHICAS_ROM=' in l: os.environ['KHICAS_ROM'] = os.path.expandvars(l.split('=', 1)[1].strip().strip('"'))
V = 'en-steps-p1111-v15-nightly'; T = 'tmp/check'; GIAC = os.path.expanduser('~/Projects/flowce/tools/hostgiac/build.sh')
QUICK = {'ui': ['m1', 'typ', 'hist'], 'history': ['clr', 'math-a'], 'graph': ['sin', 'inv']}
AREAS = ['ui', 'history', 'graph', 'steps', 'analyze', 'math']
fails = []
def sh(*a, **k): return subprocess.run([str(x) for x in a], capture_output=True, text=True, **k)
def report(name, ok, detail='', t0=None):
    print(f"{'ok  ' if ok else 'FAIL'} {name}" + (f' ({time.time() - t0:.0f} s, from {t0 - t:.0f})' if t0 else ''), flush=True)
    if not ok: fails.append(name); print('     ' + detail.strip()[-1500:].replace('\n', '\n     '), flush=True)
def need(r, what):
    if r.returncode: report(what, False, r.stdout + r.stderr); sys.exit(1)
def pics(d, scene): return {os.path.basename(f): open(f, 'rb').read() for f in glob.glob(f'{d}/{scene}-*.bmp')}
def differ(area, ref, scene): # history: by content, since a stretched press shifts the steps after it
    a, b = pics(f'ref/{ref}/{area}', scene), pics(f'{T}/{area}', scene)
    if not a or not b: return ['no screens']
    more = [pics(d, scene) for d in glob.glob(f'ref/{ref}/{area}-s*')] # (the reference from other start times)
    if area == 'history': old = set(a.values()).union(*(m.values() for m in more)); return [n for n in b if b[n] not in old]
    return [n for n in a if b.get(n) not in [a[n]] + [m.get(n) for m in more]]
def shots(area, state, out, scenes, shift='0'):
    c = {'ui': ['uishots.py', state, out], 'history': ['histshots.py', state, out], 'graph': ['graphtest.py', 'shots', state, out]}[area]
    os.makedirs(out, exist_ok=True); need(sh('python3', *c, *scenes, env={**os.environ, 'SHIFT': shift}), f'{area} screens of {state}')
def screens(area, ref, quick):
    t0 = time.time(); scenes = QUICK[area] if quick else SCENES[area]
    if area == 'history': states('dev'); states(ref)
    miss = [s for s in scenes if not pics(f'ref/{ref}/{area}', s)]
    if miss: shots(area, ref, f'ref/{ref}/{area}', miss)
    shutil.rmtree(f'{T}/{area}', ignore_errors=True); shots(area, 'dev', f'{T}/{area}', scenes)
    bad = {s: d for s in scenes if (d := differ(area, ref, s))}; real = {}
    look = lambda: {s: {n: pics(f'{T}/{area}', s).get(n) for n in d} for s, d in bad.items()}; was = look()
    for shift in '91', '37', '153': # (another start moves the emulator's clock jumps and lost presses: a real difference stays at each)
        if not bad: break
        for s in bad:
            for f in glob.glob(f'{T}/{area}/{s}-*.bmp'): os.remove(f)
        shots(area, 'dev', f'{T}/{area}', list(bad), shift); R = f'ref/{ref}/{area}-s{shift}'
        if m := [s for s in bad if not pics(R, s)]: shots(area, ref, R, m, shift)
        bad = {s: x for s in bad if (x := [n for n in differ(area, ref, s) if n in was[s] or pics(f'{T}/{area}', s).get(n) in was[s].values()])}; now = look() # (what differs each time)
        for s in list(bad): # (the same screens again from another start: a real difference, no need of a third look)
            if now[s] == was[s]: real[s] = bad.pop(s)
        was = now
    bad |= real
    report(f'{area}: {len(scenes)} scenes', not bad, '\n'.join(f'{s}: {len(d)} differ: ' + ' '.join(d[:8]) for s, d in bad.items()), t0)
    if not bad: shutil.rmtree(f'{T}/{area}')
def states(st): # genstates.py's, made again when the state is newer
    f = f'emu/states/{st}-h-long.ce'
    if not os.path.exists(f) or os.path.getmtime(f) < os.path.getmtime(f'emu/states/{st}.ce'): need(sh('python3', 'genstates.py', st), f'histories of {st}')
def sessions(name, script, ref):
    t0 = time.time(); only = '0123'; left = None
    for shift in '0', '91', '37': # (as steps_quick; only the sessions with a difference again, and only what differs each time counts)
        r = sh('python3', script, ref, 'dev', env={**os.environ, 'SHIFT': shift, 'ONLY': only}); o = r.stdout
        if r.returncode or o.count('stuck [] []') != 1: return report(name, False, o + r.stderr, t0)
        d = {l for l in o.split('\n') if l.startswith('differs:')}; left = d if left is None else left & d
        if not left: break
        only = ''.join(sorted({l.split()[1] for l in left}))
    report(name, not left, '\n'.join(sorted(left)), t0)
def cards(name='steps', ana=''): # the steps, an analysis, a part at a time
    env = {'ANA': ana} if ana else {}
    t0 = time.time(); left = set(range(8))
    for shift in '0', '91', '37': # (as steps_quick)
        r = sh('python3', 'cardtest.py', 'dev', env={**os.environ, 'SHIFT': shift, 'ONLY': ''.join(map(str, sorted(left))) if len(left) < 8 else '', **env}); L = r.stdout.split('\n')
        left -= {k for k, l in zip(sorted(left), L) if 'wrong []' in l} # (the others again)
        if not left: break
    report(name + ' a part at a time: 8 problems', not left, r.stdout + r.stderr, t0)
def steps_quick(ref):
    t0 = time.time(); left = {'poly', 'xsin', 'quad', 'frac'}
    for shift in '0', '91', '37': # the emulator's clock jumps at the same moment in every run of a build: another start moves it, a real difference stays
        r = sh('python3', 'steptest.py', ref, 'dev', env={**os.environ, 'SHIFT': shift, 'ONLY': ','.join(sorted(left))})
        left -= {l.split()[0] for l in r.stdout.split('\n') if 'screens that differ: []' in l}
        if not left: break
    report('steps: 4 problems', not left, r.stdout + r.stderr, t0)
def answers(ref, files):
    t0 = time.time(); bad = []; times = []
    for f in files:
        n = os.path.basename(f)[:-4]; L = f'ref-{ref}-{n}'
        if not os.path.exists(f'results/{L}/times.txt'): need(sh('./bench.sh', L, ref, f), 'reference answers')
        need(sh('./bench.sh', f'dev-{n}', 'dev', f, env={**os.environ, 'JOBS': '8'}), 'answers'); o = sh('python3', 'compare.py', L, f'dev-{n}').stdout
        i = min([k for k in (o.find('ANSWER CHANGED'), o.find('ONLY IN ONE RUN')) if k >= 0], default=-1)
        if i >= 0: bad.append(o[i:])
        times += [l for l in o.split('\n') if l.startswith('total')]
    report('math answers: ' + ', '.join(os.path.basename(f) for f in files) + '; ' + '; '.join(times), not bad, '\n'.join(bad), t0)
def pc(ref): # the same CAS code on the PC, ~1,450 problems
    t0 = time.time(); old = f'ref/{ref}/hostgiac'
    if not os.path.exists(old): return report('PC answers', False, f'no {old}: copy the PC build of {ref} there')
    r = sh('./pccmp.sh', old if old[0] == '/' else f'{KB}/{old}', f'{KB}/host/bin/hostgiac-worktree'); n = [l for l in r.stdout.split('\n') if l.strip().isdigit()]
    c = [int(l.split(' answers of ')[0].split()[-1]) for l in r.stdout.split('\n') if ' answers of ' in l]
    report(f'PC answers: {c}', n[:1] == ['0'] and len(c) == 2 and min(c) > 1000 and c[0] == c[1], r.stdout + r.stderr, t0)
def known(): # the audit's inputs: right answers, whatever the reference says
    t0 = time.time(); K = [l.rstrip('\n').split('\t')[:2] for l in open(os.path.dirname(GIAC) + '/known.txt') if '\t' in l and l[0] != '#']
    open(f'{T}/known.txt', 'w').write('\n'.join(k for k, _ in K) + '\n')
    r = sh('bash', '-c', f'ulimit -v 1500000; exec timeout 100 host/bin/hostgiac-worktree -p -k -f {T}/known.txt'); out = [l for l in r.stdout.split('\n') if ' -> ' in l]
    got = [l.split(' -> ', 1)[1].split('  ~ ')[0].split('  @@')[0].strip() for l in out]
    bad = [f'{k}: {g}, not {a}' for (k, a), g in zip(K, got + ['(no answer)'] * len(K)) if g != a]
    I = [l.rstrip('\n').split('\t') for l in open(os.path.dirname(GIAC) + '/intervals.txt') if l[0] != '#'] # interval notation
    open(f'{T}/iv.txt', 'w').write('\n'.join(k for k, _ in I) + '\n')
    bad += [f'{l} want {a}' for (k, a), l in zip(I, sh('host/bin/hostgiac-worktree', '-I', '-f', f'{T}/iv.txt').stdout.split('\n')) if l != f'{k} -> {a}']
    report(f'known answers: {len(K)}', not bad and len(out) == len(K), '\n'.join(bad) + r.stderr, t0)
EMUS = 22; free = EMUS; gate = threading.Condition()
def taking(n, f, *a): # f(*a) once n emulators may start
    global free
    with gate:
        gate.wait_for(lambda: free >= n); free -= n
    try: f(*a)
    finally:
        with gate: free += n; gate.notify_all()
def caret(): # the input line's arrows at every position of ~2,000 lines, on the PC
    t0 = time.time(); R = os.path.expanduser('~/Projects/flowce'); x = f'{T}/caret_test'
    r = sh('g++', '-O2', '-DMI_TEST', '-DHOSTGIAC', f'-I{R}/src', f'{R}/tools/dev/caret_test.cc', f'{R}/src/mathinput.cc', '-o', x)
    if not r.returncode: r = sh(x, *glob.glob('stepcorpus/*.txt'), f'{R}/tools/hostgiac/known.txt')
    report('cursor positions: ' + r.stdout.strip().split('\n')[-1], not r.returncode, r.stdout + r.stderr, t0)
def graph_sessions():
    t0 = time.time(); d = f'{T}/ses'; os.makedirs(d, exist_ok=True); r = sh('python3', 'graphsession.py', 'dev', d); L = [l for l in r.stdout.split('\n') if l]
    ok = not r.returncode and len(L) == 5 and all(l.endswith('[])') for l in L); report('5 long graph sessions', ok, r.stdout + r.stderr, t0)
    if ok: shutil.rmtree(d)
def build():
    t0 = time.time(); r = sh('./build.sh'); o = r.stdout + r.stderr
    if r.returncode or 'TOO BIG' in o or '[build] OK' not in o: report('build', False, '\n'.join([l for l in o.split('\n') if ' error' in l][:15]) or o); sys.exit(1)
    report('build, ' + next((l for l in o.split('\n') if 'room left' in l), '').replace('[build] ', ''), True, t0=t0)
    need(sh('python3', 'install.py', V, 'dev', 'shots'), 'install')
def names(script, var): # the scene names of a script's dictionary
    t = open(script).read(); i = t.index(var + '={') + len(var) + 1; d = 0
    for j in range(i, len(t)):
        d += (t[j] == '{') - (t[j] == '}')
        if not d: return [n for n in eval(t[i:j + 1]) if n != 'sys']
SCENES = {'ui': names('uishots.py', 'SC'), 'history': names('histshots.py', 'SC'), 'graph': names('graphtest.py', 'E')}

mode = sys.argv[1] if len(sys.argv) > 1 else ''
if mode == 'ref' and len(sys.argv) == 3:
    if not os.path.exists(f'emu/states/{sys.argv[2]}.ce'): sys.exit('no such state')
    if sys.argv[2] == 'dev': sys.exit('"dev" is overwritten by the next check: install the build under its own name first')
    open('ref/STATE', 'w').write(sys.argv[2]); os.makedirs(f'ref/{sys.argv[2]}', exist_ok=True)
    if not os.path.exists(f'ref/{sys.argv[2]}/hostgiac'): shutil.copy('host/bin/hostgiac-worktree', f'ref/{sys.argv[2]}/hostgiac') # (the PC build must be of the same sources)
    sys.exit()
if mode not in ('quick', 'full') or set(sys.argv[2:]) - set(AREAS): sys.exit(__doc__)
REF = open('ref/STATE').read().strip(); quick = mode == 'quick'; A = sys.argv[2:] or (['ui'] if quick else AREAS); t = time.time()
os.makedirs(T, exist_ok=True)
if not os.environ.get('NOBUILD'): build()
if 'math' in A: need(sh('bash', GIAC, 'worktree', env={**os.environ, 'HG_BUILD': KB + '/host', 'SAN': '', 'OPT': '-O2'}), 'PC build')
J = [] # (the emulators each needs, what to run): the longest first, so that no long part is left alone at the end
if 'steps' in A: J += ([] if quick else [(4, sessions, 'steps: 120 problems in 4 sessions', 'stepsession.py', REF)]) + [(8, cards), (4, steps_quick, REF)]
S = lambda *k: [(6, screens, a, REF, quick) for a in k if a in A]
J += S('history')
if 'analyze' in A: J += [(4, sessions, 'analyze: 4 sessions', 'anasession.py', REF)]
if not quick and 'graph' in A: J += [(5, graph_sessions)]
J += S('graph')
if 'math' in A: J += [(8, answers, REF, ['problems/quick.txt'] if quick else ['problems.txt', 'problems/broad.txt'])]
if 'analyze' in A: J += [(8, cards, 'analyze', '1')]
J += S('ui')
def on_pc(): # (one after another: known.txt may take 1.5 GB)
    if 'ui' in A: caret()
    if 'math' in A: known(); quick or pc(REF)
J += [(0, on_pc)]
with ThreadPoolExecutor(len(J)) as p:
    for r in [p.submit(taking, *j) for j in J]: r.result()
print(f"{'FAILED: ' + ', '.join(fails) if fails else 'all passed'}; dev against {REF}, {time.time() - t:.0f} s"); sys.exit(bool(fails))
