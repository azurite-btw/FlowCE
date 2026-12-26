#!/usr/bin/env python3
"""parser_tables.py: writes src/giac/input_parser_small.h, the parser's tables without the programs (NO_PROGRAMS)

The grammar file is not here, so the full tables in input_parser.cc are read back into the parser's
states; those that no token of the lexer can reach go, states that behave the same become one, and the rest
is packed again. The rules in CUT are left out too: what they read is a syntax error. Then every reachable pair of states of the two parsers is compared on every token.
Run it after a change to the parser's tables, the tokens of kreader.cc or NO_PROGRAMS: it says what it left."""
import os, re, subprocess, sys
G = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../src/giac/')
src = open(G + 'input_parser.cc', encoding='latin-1').read()
def arr(n): return [int(x) for x in re.search(r'\by%s\[\] =\s*\{([^}]*)\}' % n, src).group(1).replace('\n', ' ').split(',')]
def num(n): return int(re.search(r'#define %s\s+(-?\d+)' % n, src).group(1))
trans, pact, defact, pgoto, defgoto, table, check, r1, r2 = (arr(n) for n in ('ytranslate', 'ypact', 'ydefact', 'ypgoto', 'ydefgoto', 'ytable', 'ycheck', 'yr1', 'yr2'))
NT, FINAL, PINF, TINF, LAST = num('YYNTOKENS'), num('YYFINAL'), num('YYPACT_NINF'), num('YYTABLE_NINF'), num('YYLAST')
NN = len(pgoto)

# the tokens the lexer returns: its own, those of its words and commands
tok = {m[1]: int(m[2]) for m in re.finditer(r'#define (TI?_[A-Z_0-9]+) (\d+)', src)}
def pre(text): # preprocessed for the calculator; names stay names
    r = subprocess.run(['g++', '-E', '-P', '-x', 'c++', '-DTICE', '-DFLOWCE', '-DHAVE_CONFIG_H', '-DHOSTGIAC', '-DNO_PROGRAMS', '-DFLOWCE_READER', '-DWITH_LAPLACE', '-DWITH_DESOLVE', '-DWITH_EQW', '-DWITH_PLOT', '-DWITH_STATS', '-DFLOWCE_SERIES', '-DFLOWCE_VECTORS', '-'],
                       input=re.sub(r'(?m)^\s*#\s*include.*', '', text).encode('latin-1'), stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=True)
    return r.stdout.decode('latin-1')
rd = lambda f: open(G + f, encoding='latin-1').read()
lx = pre(rd('kreader.cc'))
odd = [x for x in re.findall(r'return\s+([^;]*T_[^;]*);', lx) if not re.fullmatch(r'\(?\s*TI?_[A-Z_0-9]+\s*\)?', x)]
used = set(re.findall(r'\bTI?_[A-Z_0-9]+\b', lx + pre(rd('lexer_tab_int.h')))) # (named at all: enough)
code = {tok[t] for t in used if t in tok}
code |= {(int(x) + (512 if int(x) < 0 else 256)) for x in re.findall(r'\{"[^"]*",[^,]*,(-?\d+),', pre(rd('static_lexer.h')))}
code.add(tok['T_SYMBOL']) # (find_or_make_symbol)
live = sorted({trans[c] for c in code} | {0, 1, 2}) # end, error, undefined

# a=>, (22: a=>*, 21: a=>+ and 20: a=>cos stay) a=>=> 'restart' 'list' $x (a union b%) list x
CUT = {23, 24, 79, 91, 96, 100, 154}
defact = [0 if r in CUT else r for r in defact]
def act(s, t): # what state s does with token t: ('s', state), ('r', rule), ('e',)
    n = pact[s]
    if n != PINF and 0 <= n + t <= LAST and check[n + t] == t:
        v = table[n + t]
        return ('s', v) if v > 0 else ('e',) if v == TINF or v == 0 or -v in CUT else ('r', -v)
    return ('r', defact[s]) if defact[s] else ('e',)
def goto(s, a):
    n = pgoto[a] + s
    return table[n] if 0 <= n <= LAST and check[n] == s else defgoto[a]

# the states reached: from a state by a token, or from the one a rule began in by what the rule makes
seen, pred, gots = {0}, {}, {}
def edge(a, b):
    if b in seen and a in pred.get(b, ()): return False
    seen.add(b); pred.setdefault(b, set()).add(a); return True
more = True
while more:
    more = False
    for s in list(seen):
        if s == FINAL: continue
        for t in live:
            if pact[s] == PINF and t != live[0]: break # (does not look at the token)
            a = act(s, t)
            if t == 1 and a[0] == 'r': continue # (the error token is only shifted)
            if a[0] == 's': more |= edge(s, a[1])
            elif a[0] == 'r':
                at = {s}
                for _ in range(r2[a[1]]): at = set().union(*(pred.get(x, ()) for x in at))
                n = r1[a[1]] - NT
                for p in at: q = goto(p, n); gots[p, n] = q; more |= edge(p, q)
rules = {a[1] for s in seen if s != FINAL for t in live if t != 1 for a in [act(s, t)] if a[0] == 'r'}

# states that do the same on every token and after every rule become one
S = sorted(seen); looks = {s: pact[s] != PINF for s in S}
cls = {s: (s == FINAL, looks[s]) for s in S}
while True:
    key = {}
    for s in S:
        A = tuple((a[0], cls[a[1]]) if a[0] == 's' else a for t in live for a in [act(s, t)]) if s != FINAL else ()
        key[s] = (cls[s], defact[s], A, tuple(cls[gots[s, n]] if (s, n) in gots else None for n in range(NN)))
    ids = {}; new = {s: ids.setdefault(key[s], len(ids)) for s in S}
    if len(ids) == len(set(cls.values())): break
    cls = new
rep = {}
for s in S: rep.setdefault(new[s], s) # (S is sorted: state 0 is class 0)
N = len(rep); T = {t: i for i, t in enumerate(live)}

rows = {} # a state's tokens where it does not do its default; a rule's result for the states where it is not the usual one
def row(c):
    s = rep[c]; d = ('r', defact[s]) if defact[s] else ('e',)
    if not looks[s] or s == FINAL: return None
    return tuple((T[t], new[a[1]] if a[0] == 's' else -a[1] if a[0] == 'r' else 0) for t in live for a in [act(s, t)] if a != d)
R = [row(c) for c in range(N)]
dg, C = [], []
for n in range(NN):
    col = {}
    for s in S:
        if (s, n) in gots: col[new[s]] = new[gots[s, n]]
    v = list(col.values()); u = max(sorted(set(v)), key=v.count) if v else 0
    dg.append(u); C.append(tuple((c, q) for c, q in sorted(col.items()) if q != u))
place, tab, chk = {}, {}, {}
for r in sorted({r for r in R + C if r}, key=lambda r: (-len(r), r)): # the long ones first, each at the first place it fits
    b = -min(k for k, _ in r)
    while b in place.values() or any(b + k in tab for k, _ in r): b += 1
    place[r] = b
    for k, v in r: tab[b + k] = v; chk[b + k] = k
end = max(tab) + 1
NINF = -30000
none = end # (a row with nothing in it: past the table)
out = {'pact': [NINF if r is None else place[r] if r else none for r in R], 'defact': [defact[rep[c]] if rep[c] != FINAL else 0 for c in range(N)],
       'pgoto': [place[c] if c else none for c in C], 'defgoto': dg, 'table': [tab.get(i, 0) for i in range(end)], 'check': [chk.get(i, 255) for i in range(end)],
       'translate': [T.get(x, 2) if x else 0 for x in trans], 'r1': [0] + [x - NT + len(live) for x in r1[1:]]}
assert N < 255 and T[0] == 0 and T[1] == 1 and T[2] == 2

# proof: the two parsers side by side, from the start; every pair of states they can be in together
def act2(s, t):
    n = out['pact'][s]
    if n != NINF and 0 <= n + t < end and out['check'][n + t] == t:
        v = out['table'][n + t]; return ('s', v) if v > 0 else ('r', -v) if v else ('e',)
    d = out['defact'][s]; return ('r', d) if d else ('e',)
def goto2(s, a):
    n = out['pgoto'][a] + s
    return out['table'][n] if 0 <= n < end and out['check'][n] == s else out['defgoto'][a]
todo, done, tests = [(0, 0)], set(), 0
while todo:
    p = todo.pop()
    if p in done: continue
    done.add(p); s, c = p
    assert (s == FINAL) == (c == new[FINAL])
    if s == FINAL: continue
    assert (pact[s] == PINF) == (out['pact'][c] == NINF)
    for t in range(NT):
        if t not in T: continue
        a, b = act(s, t), act2(c, T[t]); tests += 1
        assert a[0] == b[0] and (a[0] == 's' or a == b), (s, c, t, a, b)
        if a[0] == 's': todo.append((a[1], b[1]))
    for n in range(NN):
        if (s, n) in gots: tests += 1; todo.append((goto(s, n), goto2(c, n)))
assert {s for s, _ in done} == seen

def w(t, n, v):
    L = [', '.join(map(str, v[i:i + 24])) for i in range(0, len(v), 24)]
    return 'static const %s yy%s[] = {\n%s\n};\n' % (t, n, ',\n'.join(L))
text = ('// written by tools/dev/parser_tables.py from the tables in input_parser.cc, for NO_PROGRAMS: do not edit\n'
        '#define YYFINAL %d\n#define YYLAST %d\n#define YYNTOKENS %d\n#define YYUNDEFTOK 2\n#define YYMAXUTOK %d\n'
        '#define YYTRANSLATE(YYX) ((unsigned int) (YYX) <= YYMAXUTOK ? yytranslate[YYX] : YYUNDEFTOK)\n'
        '#define YYSTOS(s) 0 // (only its debug texts used it)\n#define YYPACT_NINF (%d)\n#define yypact_value_is_default(Yystate) ((Yystate) == YYPACT_NINF)\n#define yytable_value_is_error(Yytable_value) ((Yytable_value) == 0)\n'
        % (new[FINAL], end - 1, len(live), len(trans) - 1, NINF))
for n, t in (('translate', 'yytype_uint8'), ('pact', 'yytype_int16'), ('defact', 'yytype_uint8'), ('pgoto', 'yytype_int16'), ('defgoto', 'yytype_uint8'), ('table', 'yytype_int16'), ('check', 'yytype_uint8'), ('r1', 'yytype_uint8')):
    text += w(t, n, out[n])
text += w('yytype_uint8', 'r2', r2)
open(G + 'input_parser_small.h', 'w').write(text)
size = lambda d: sum(len(v) * (2 if k in ('pact', 'pgoto', 'table') else 1) for k, v in d.items())
print(f'tokens {len(live)} of {NT}, states {len(S)} reached of {len(pact)}, {N} left; rules used {len(rules)} of {len(r1) - 1}; table {end} of {LAST + 1}')
print(f'bytes {size(out)} (before: {4 * len(table) + 3 * len(pact) + 4 * NN + len(trans) + len(r1)}); {tests} steps compared, all alike')
print('dead tokens:', ' '.join(sorted(k for k, v in tok.items() if trans[v] not in T)))
print('returns to look at:', odd or 'none')
print('rules without a use:', ' '.join(str(i) for i in range(2, len(r1)) if i not in rules))
