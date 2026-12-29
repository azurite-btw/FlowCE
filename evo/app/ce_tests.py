#!/usr/bin/env python3
"""ce_tests.py <folder>: the CE's full check (tools/bench/check.py) as scenes for compare_ce.py, one file a part, from the same lists: <folder>/<part>.txt,
all.txt with all of them, and answers.txt, its problems for answers.py with the PC build's answers. Env KB: the bench."""
import ast, glob, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
KB = Path(os.environ.get('KB', Path.home() / 'Projects/flowce-bench')); D = Path(sys.argv[1]); D.mkdir(parents=True, exist_ok=True)
N = {'x_var': 'x', 'xton': 'x', 'x': '*', 'apps': 'frac', 'sq': 'square', 'y=': 'f1', 'trace': 'f4', 'graph': 'f5'} # (a key's name there, on the Evo)
K = lambda s: ' '.join(N.get(k, k) for k in s.split())
def table(script, var): # a script's dictionary or list
    t = (KB / script).read_text(); m = re.search(rf'^{var}=', t, re.M); b = ast.parse(t[m.start():].split('\ndef ')[0].split('\nif ')[0].split('\nwith ')[0]).body[0]
    return eval(compile(ast.Expression(b.value), script, 'eval'), {'os': os, 'D': '{xton,^}2{right}', 'X': 'xton'})
def lines(f): return [l.strip() for l in open(KB / f) if l.strip() and l[0] != '#']
P = lambda x: 'p:' + x.replace(' ', '~'); parts = {}
parts['ui'] = {n: K(s) for n, s in table('uishots.py', 'SC').items()}
S = table('genbench.py', 'S'); hist = {}
def typed(l): # genbench's lines: characters, {key,key}
    return [N.get(k, k) for w in re.findall(r'\{[^}]*\}|.', l) for k in (w[1:-1].split(',') if w[0] == '{' and len(w) > 1 else [w])]
for n, (s, ks, _) in table('histshots.py', 'SC').items(): # (from the typed lines, h-: FlowCE opened again)
    pre = ' '.join((' '.join(typed(l)) if '{' in l else P(l)) + ' enter' for l in S[s[2:]]); ks = re.sub(r'\b(WAIT|FAST|SLOW)\b', '', ks); ks = re.sub(r'^apps\s+2\b', '', ks.strip())
    hist[n] = f"{pre} {'restart ' if s[0] == 'h' else ''}{K(ks)}"
parts['history'] = hist
g = (KB / 'graphtest.py').read_text(); k = re.search(r"^K='(.*)'", g, re.M).group(1)
parts['graph'] = {n: K(f'{x} f5 enter w5 {k}') for n, x in table('graphtest.py', 'E').items() if n != 'sys'}
F = table('graphsession.py', 'F')
parts['graph-sessions'] = {f'gs{o}': ' '.join(P(f) + (' f5' if 'plot' not in f else '') + ' enter right + f1 left up - f4 clear clear clear clear' for r in range(20) for f in [F[(r + 5 * o) % 10]]) + ' p:integrate(x*sin(x),x) enter' for o in range(5)}
L = [x for x in lines('problems/steps_all.txt') if 'sin^4' not in x and '9+x^2)/x^2' not in x][:120]
parts['steps-sessions'] = {f'ss{s}': ' '.join(f'{P(x)} enter enter f5 clear' for x in L[s::4]) for s in range(4)}
parts['steps-keys'] = {n: K(q) + ' f5 ' + 'down ' * 14 + 'up ' * 14 for n, q in table('steptest.py', 'Q').items()}
c = (KB / 'cardtest.py').read_text(); Q = eval(re.search(r'^Q=(\[.*\])', c, re.M).group(1)); A = eval(re.search(r'for f in (\(.*?\))\]', c, re.M).group(1))
parts['steps-cards'] = {f'card{i}': f'{P(x)} enter enter ' + 'right ' * 20 + 'left ' * 20 for i, x in enumerate(Q)}
parts['analyze-cards'] = {f'ana{i}': f'{P(f"analyze({x})")} enter ' + 'right ' * 12 + 'left ' * 12 for i, x in enumerate(A)}
L = [x for x in lines('problems/ana.txt') if 'sin^4' not in x and '9+x^2)/x^2' not in x] * 2
parts['analyze-sessions'] = {f'as{s}': ' '.join(f'{P(f"analyze({x})")} enter f5 clear' for x in L[s::4]) for s in range(4)}
parts['intervals'] = {f'iv{i}': P(l.split('\t')[0]) + ' enter up' for i, l in enumerate(x for x in open(Path(__file__).resolve().parents[2] / 'tools/hostgiac/intervals.txt') if x[0] != '#')}
for n, q in parts.items(): (D / f'{n}.txt').write_text(''.join(f'{a}: {b}\n' for a, b in q.items())); print(n, len(q), 'scenes,', sum(k[:2] != 'p:' and k != 'restart' and not re.match(r'w\d+$', k) for b in q.values() for k in b.split()), 'screens')
# all.txt: every part in one file, the long sessions cut so that no job is left alone at the end, and scenes.txt's sessions run again
cut = {'graph-sessions': 7, 'steps-sessions': 15, 'analyze-sessions': 15}; A = []
for n in sorted(parts, key=lambda n: n not in cut):
    for a, k in parts[n].items():
        Q = re.split(r' (?=p:)', k); c = cut.get(n, len(Q)); A += [(f'{a}_{i // c}' if n in cut else a, ' '.join(Q[i:i + c])) for i in range(0, len(Q), c)]
rs = [l for l in open(Path(__file__).parent / 'scenes.txt') if l[:2] == 'rs']
assert len({a for a, _ in A}) == len(A); (D / 'all.txt').write_text(''.join(f'{a}: {k}\n' for a, k in A) + ''.join(rs))
# the problems answered: check.py's two lists, then pccmp.sh's (results/pccmp/all: run it once)
U = list(dict.fromkeys(lines('problems.txt') + lines('problems/broad.txt') + lines('results/pccmp/all'))); (D / 'in.txt').write_text('\n'.join(U) + '\n')
def pc(part): # (a part a session, as pccmp.sh)
    (D / f'in.{part}').write_text('\n'.join(U[part::12]) + '\n')
    r = subprocess.run(['bash', '-c', f'ulimit -v 1500000; exec timeout 100 {KB}/host/bin/hostgiac-worktree -p -k -f {D}/in.{part}'], capture_output=True, text=True).stdout
    G = {}; q = None
    for l in r.split('\n'): # (an answer of several lines: a matrix's rows)
        if ' -> ' in l and l.split(' -> ', 1)[0] in U: q, a = l.split(' -> ', 1); G[q] = a.split('  ~ ')[0].split('  @@')[0].strip()
        elif q and l.strip(): G[q] += ' ' + l.split('  ~ ')[0].split('  @@')[0].strip()
    return G
with ThreadPoolExecutor(6) as p: G = {q: a for d in p.map(pc, range(12)) for q, a in d.items()}
no = [u for u in U if u not in G]; print('answers', len(U), 'problems; none from the PC:', no)
(D / 'answers.txt').write_text(''.join(f'{u}\t{G[u]}\n' for u in U if u in G))
