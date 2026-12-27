#!/usr/bin/env python3
"""gen_corpus.py > corpus.txt: the integrals for check.py. No randomness: same output each run."""
import os
seen = {}
def sec(t): seen['# ' + t] = 1
def add(f, *r, v='x'): seen['integrate(' + ','.join([f, v, *map(str, r)]) + ')'] = 1
def many(text, v='x'):
    for l in text.split(';'):
        if l.strip(): add(l.strip(), v=v)
def pw(n):   # x^n as a factor: (numerator, denominator)
    return ('', '') if n == 0 else (('x' if n == 1 else f'x^{n}'), '') if n > 0 else ('', 'x' if n == -1 else f'x^{-n}')
def root(q, k):
    a = abs(k); s = f'sqrt({q})' if a == 1 else f'({q})^({a}/2)'
    return (s, '') if k > 0 else ('', s)
def term(q, k, n):
    (a, b), (c, d) = pw(n), root(q, k)
    up, dn = '*'.join(t for t in (a, c) if t) or '1', [t for t in (b, d) if t]
    return up + ('/' + dn[0] if len(dn) == 1 else '/(' + '*'.join(dn) + ')' if dn else '')

sec('from results/all.txt')
for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../results/all.txt')):
    if 'integrate' in l and l[0] != '#': seen[l.strip()] = 1

sec('x^n * Q^(k/2): five quadratics in depth')
CORE = ['x^2+1', 'x^2-9', '9-x^2', 'x^2+2*x+5', '3-2*x-x^2']
for i, q in enumerate(CORE):
    for n in range(-4, 6):
        for k in (1, -1): add(term(q, k, n))
    for j, k in enumerate((-5, -3, 3, 5)):
        for n in (-2, -1, 0, 1, 2, 3):
            if (i + j + n) % 2 == 0: add(term(q, k, n))
    add(term(q, -2, 0).replace('(2/2)', '2')); add(term(q, 4, 1).replace('(4/2)', '2'))

sec('other quadratics: scaled, shifted, rational, irrational')
OTHER = ['4*x^2+9', '9*x^2-4', '25-4*x^2', '6*x-x^2', 'x^2-4*x', '2*x^2+3*x+1', 'x^2-2*x-3', 'x^2+4*x+13', '1+x-2*x^2',
         'x^2/4+1', 'x^2/9-1', '1/2-x^2', 'x^2+x+1/3', '3/4*x^2-1/3*x+2', 'x^2-2', '7-x^2', 'sqrt(2)*x^2+1',
         'x^2+sqrt(3)*x+1', '2-sqrt(5)*x^2', 'pi*x^2+1', '-x^2+5*x-4']
for i, q in enumerate(OTHER):
    for j, (k, n) in enumerate([(1, 0), (-1, 0), (1, 1), (-1, 1), (-1, 2), (-1, -1), (-3, 0), (1, 2), (1, -1), (-3, 2), (3, 0)]):
        if j < 2 or (i + j) % 3 == 0: add(term(q, k, n))

sec('perfect squares')
for q in ('x^2', 'x^2-2*x+1', '4*x^2+12*x+9', 'x^2/4-x+1', '2*x^2+4*x+2', 'x^2+2*sqrt(2)*x+2'):
    for k, n in ((1, 0), (-1, 0), (1, 1), (3, 0)): add(term(q, k, n))

sec('symbolic coefficients')
for i, q in enumerate(['x^2+a^2', 'a^2-x^2', 'x^2-a^2', 'x^2+k', 'a*x^2+k', 'k-a*x^2', 'x^2+a*x+k', 'a*x^2+b*x+c', '2*a*x-x^2']):
    for j, (k, n) in enumerate([(1, 0), (-1, 0), (1, 1), (-1, 2), (-1, -1), (-3, 0), (-1, 1)]):
        if j < 3 or (i + j) % 2: add(term(q, k, n))
many('k*sqrt(x^2+1); a*x/sqrt(x^2+4); (a*x+b)/sqrt(x^2+1); sqrt(k*x); 1/sqrt(a*x+b); 1/(x^2+k); 1/(k^2-x^2)')

sec('rational factors')
for i, q in enumerate(CORE):
    for j, r in enumerate(['x-1', 'x+2', '2*x-5', 'x^2+4', 'x^2-1', '(x-1)^2']):
        if (i + j) % 2 == 0: add(f'1/(({r})*sqrt({q}))')
        else: add(f'sqrt({q})/({r})')
many('x/((x-1)*sqrt(x^2+1)); (x+1)/((x-2)*sqrt(x^2-9)); 1/((x+1)*sqrt(x^2+2*x+5)); 1/((x+3)*sqrt(x^2-9));'
     '1/((x-3)*sqrt(9-x^2)); 1/((1+x)*sqrt(1-x^2)); x^2/((x^2+1)*sqrt(x^2+4)); 1/((x^2+1)*sqrt(1-x^2)); 1/((x^2+1)^2*sqrt(x^2+1))')

sec('polynomial factors and sums')
many('(x+1)*sqrt(x^2+1); (2*x-3)*sqrt(x^2-9); (x^2+x+1)/sqrt(9-x^2); (3*x^3-x+2)/sqrt(x^2+1); (x-1)^2*sqrt(3-2*x-x^2);'
     '(x+1)/sqrt(x^2+2*x+5); (x^4+1)/sqrt(x^2+4); (5-x)/(x^2-4)^(3/2); (x^2+1)/(x^2+4)^(3/2); (2*x+2)*(x^2+2*x+5)^(3/2);'
     'sqrt(x^2+1)+sqrt(x^2-9); sqrt(x^2+1)+1/sqrt(x^2+1); x^2+sqrt(9-x^2); 1/sqrt(x^2+1)-1/x; x*sqrt(x^2+1)-3*sqrt(4-x^2);'
     'sin(x)+sqrt(x^2+4); exp(x)-1/sqrt(1-x^2); 3/sqrt(4-x^2)+2*x/sqrt(4-x^2); sqrt(x^2+4)/x-1/x^2; 1/(x+sqrt(x^2+1));'
     '1/(1+sqrt(x^2+1)); 1/(sqrt(x^2+1)+sqrt(x^2-1)); (x+sqrt(x^2+1))^2; x/(1+sqrt(1-x^2)); sqrt(x^2+1)*sqrt(x^2+1); sqrt(x-1)*sqrt(x+1); sqrt(x+1)/sqrt(x-1); sqrt((x-1)/(x+1)); 1/(sqrt(x)*sqrt(1-x))')

sec('as a student types them')
many('x^2 / sqrt(x^2+9); 1/(x*sqrt(x^2+4)); 1/((x^2+4)^(3/2)); 1/((4x^2-9)^(3/2)); 1/(x^2 sqrt(x^2-16)); x^3/((x^2+1)^(3/2));'
     'x^3 sqrt(1-x^2); 5/sqrt(25-16x^2); sqrt(4x^2-1)/x; 3x*sqrt(x^2-5); (x^2)/((9-x^2)^(3/2)); 1/sqrt(4x-x^2); 1/sqrt(x^2-6x+13);'
     'x/sqrt(x^2-6x+13); sqrt(5-4x-x^2); 2x/(x^2+1)^0.5; sqrt(1-4x^2)/x^2; (1-x^2)^(-1/2); (x^2+1)^(1/2); x(x^2+1)^(1/2); 1/(x sqrt(5-x^2)); sqrt(0.25-x^2); 1/(e^x sqrt(1-e^(-2x)))')

sec('other variables')
many('sqrt(t^2+4t+1); 1/sqrt(t^2-9); t^2/sqrt(4-t^2); 1/(t*sqrt(t^2+1)); t*sqrt(1-t^2); sqrt(2t-t^2)', 't')
many('sqrt(u^2+1); 1/(u^2*sqrt(u^2-4)); u^3/sqrt(u^2+9); 1/(u^2+4)^(3/2)', 'u')
many('sqrt(16-y^2); y/sqrt(y^2+y+1); 1/(y*sqrt(9-y^2)); sqrt(y^2+x^2)', 'y')
many('sqrt(r^2-s^2); s/sqrt(s^2+3)', 's')

sec('roots of other things')
many('sqrt(x); x*sqrt(x+1); 1/(1+sqrt(x)); sqrt(1+sqrt(x)); x/sqrt(2*x+3); 1/(x*sqrt(x+4)); sqrt(x+1)/x; x^2*sqrt(1-x); sqrt((1-x)/x);'
     'sqrt(1+x^3); x^2*sqrt(1+x^3); x^2/sqrt(x^6+4); x/sqrt(x^4+1); x*sqrt(x^4-1); x^3*sqrt(x^4+1); 1/(x*sqrt(x^4-1)); 1/(x*sqrt(x^3+1)); x^5/sqrt(x^3+1);'
     'sqrt(sin(x)); cos(x)*sqrt(sin(x)); cos(x)/sqrt(1+sin(x)^2); sin(x)*sqrt(1+cos(x)^2); sqrt(1+cos(x)); sqrt(1-sin(x)); tan(x)*sqrt(1+tan(x)^2); sec(x)^2/sqrt(tan(x)^2+4);'
     'exp(x)*sqrt(1+exp(2*x)); exp(x)/sqrt(4-exp(2*x)); sqrt(1+exp(x)); sqrt(exp(2*x)-1); 1/sqrt(exp(2*x)+1); 1/(x*sqrt(1+ln(x)^2)); sqrt(ln(x))/x;'
     'asin(x)/sqrt(1-x^2); x*asin(x); x*atan(x)/sqrt(1+x^2); asin(x)^2; ln(x+sqrt(x^2+1)); ln(x)/sqrt(x); x*ln(x^2+1); x^(1/3)*(1+x)')

sec('no elementary formula')
many('sqrt(1+x^4); 1/sqrt(1+x^4); 1/sqrt(1-x^3); sqrt(x^3-x); sin(x)/x; exp(-x^2); exp(x)/x; sin(x^2); 1/ln(x); sqrt(1+cos(x)^2); sqrt(x^2+1)*sin(x);'
     'exp(x)*sqrt(x^2+1); ln(x)*sqrt(x^2+1); x^x; exp(x)/sqrt(1-x^2)')

sec('controls: no root')
many('x^5-3*x+2; (2*x+1)^7; 1/x^3; 1/(x^2-4); 1/(x^2+2*x+5); x/(x^2+1)^2; (x^2+1)/(x^3-x); x^4/(x^2+1); 1/(x^4-1); 1/(x*(x^2+1)); (x+3)/(x^2+6*x+10); 1/(x^3-8); x^3/(x+1);'
     'sin(x)^2; sin(x)^3; cos(x)^4; sin(x)*cos(3*x); tan(x)^2; tan(x)^3; sec(x); csc(x); sec(x)^4; 1/(1+sin(x)); 1/(2+cos(x)); 1/(3+5*cos(x)); sin(x)/(1+cos(x)^2);'
     'x*exp(2*x); x^2*exp(-x); exp(x)*cos(x); exp(x)/(1+exp(x)); 2^x; x*2^x; ln(x); x*ln(x); ln(x)^2; ln(x)/x^2; 1/(x*ln(x)); x*cos(x); x^2*sin(3*x); atan(x); sinh(x); cosh(x)^2; tanh(x); x*sinh(x)')

sec('traps: two part domains, signs, removable singularities')
many('sqrt(x^2-1)/x; sqrt(x^2-1)/x^2; sqrt(x^2-1)/x^3; sqrt(x^2-9)/x^4; 1/(x*sqrt(x^2-1)); 1/(x^3*sqrt(x^2-1)); 1/(x*sqrt(9*x^2-4)); 1/((x^2-1)*sqrt(x^2-4)); x^2/(x^2-9)^(3/2);'
     '1/(x*sqrt(x^2-2*x)); sqrt(x^2-4*x+3); 1/sqrt(x^2-5*x+6); x^2/sqrt(x^2-5*x+6); 1/(x*sqrt(x^2+x)); 1/(x^2*sqrt(x^2+x+1)); sqrt(1/x^2+1); sqrt(1-1/x^2); 1/sqrt(1/x^2+4); x*sqrt(1+1/x^2);'
     'sqrt(x^4+x^2); sqrt(x^4-x^2); 1/sqrt(x^4+4*x^2); sqrt(x^2)/x; x/sqrt(x^2); sqrt(x^2*(x^2+1)); (x^2-9)/sqrt(x^2-9); (x^2-1)/((x-1)*sqrt(x^2+1)); (x-3)/((x-3)*sqrt(x^2-9)); (sqrt(x^2+1)-1)/x; (sqrt(x^2+1)-1)/x^2; (1-sqrt(1-x^2))/x^2; sqrt(x^2-6*x+9)/(x-3);'
     'abs(x)*sqrt(x^2+1); abs(x); sqrt(x^2-9)/(x-3); 1/(x+1)/sqrt(x^2-1); sqrt(-x); 1/(x*sqrt(-x^2+4)); sqrt(-x^2-2*x); sqrt(1-x^2)/(1+x)')

sec('definite: proper')
def dfs(text):
    for l in text.split(';'):
        if l.strip(): f, a, b = l.strip().rsplit(' ', 2); add(f, a, b)
dfs('sqrt(x^2+1) 0 1; sqrt(x^2+9) 0 4; x*sqrt(x^2+1) 0 sqrt(3); x^2*sqrt(x^2+1) -1 1; 1/sqrt(x^2+1) -1 2; x^3/sqrt(x^2+4) 0 2; 1/(x*sqrt(x^2+1)) 1 2; 1/(x^2*sqrt(x^2+4)) 1 3;'
    '1/(x^2+1)^(3/2) 0 1; (x^2+1)^(3/2) 0 1; x^2/(x^2+1)^(3/2) 0 1; sqrt(x^2-9) 3 5; sqrt(x^2-9) -5 -3; sqrt(x^2-9) -5 -4; 1/sqrt(x^2-9) 4 5; 1/sqrt(x^2-9) -5 -4; x^2/sqrt(x^2-9) -6 -5;'
    '1/(x*sqrt(x^2-9)) 4 6; 1/(x*sqrt(x^2-9)) -6 -4; sqrt(x^2-9)/x -5 -3; sqrt(x^2-9)/x 3 6; sqrt(x^2-9)/x^2 -5 -4; 1/(x^2*sqrt(x^2-9)) -5 -4; sqrt(9-x^2) 0 3; sqrt(9-x^2) -3 3; sqrt(9-x^2) -1 2; x*sqrt(9-x^2) 0 3; x^2*sqrt(9-x^2) 0 3; x^2*sqrt(9-x^2) -3 3; (9-x^2)^(3/2) 0 3;'
    '1/sqrt(4-x^2) 0 1; x^2/sqrt(4-x^2) 0 1; sqrt(4-x^2)/x^2 1 2; sqrt(4-x^2)/x 1 2; sqrt(2*x-x^2) 0 2; sqrt(2*x-x^2) 0 1; x*sqrt(2*x-x^2) 0 2; sqrt(3-2*x-x^2) -3 1; sqrt(x^2+2*x+5) -1 1; 1/sqrt(x^2+2*x+5) -3 1; x/sqrt(x^2+2*x+5) -1 1; sqrt(x^2-4*x) -2 0; 1/sqrt(x^2-4*x) -2 -1; 1/((x+2)*sqrt(x^2+1)) 0 1;'
    'sqrt(x^2-2*x+1) 0 3; sqrt(x^2) -1 2; 1/sqrt(x^2-2*x+1) 2 3; x*sqrt(x^2-2*x+1) 0 2; sqrt(4*x^2+1) 0 1; sqrt(2*x^2+3) 0 1; sqrt(x^2/4+1) 0 2; sqrt(1+4*x^2) -1 1; sqrt(a^2-x^2) 0 a; sqrt(x^2+a^2) 0 a; 1/sqrt(x^2+k) 0 1; x*sqrt(x^2+k) 0 1; sqrt(x^2+1) 0 k;'
    'sqrt(1+x^3) 0 2; x^2*sqrt(1+x^3) 0 2; sqrt(1+x^4) 0 1; sqrt(sin(x)) 0 pi; cos(x)*sqrt(sin(x)) 0 pi/2; sqrt(1-sin(x)^2) 0 pi; sqrt(1+cos(x)) 0 pi; sqrt(1+sqrt(x)) 0 1; exp(-x^2) 0 1; sin(x)/x 1 2; sin(x)^2 0 pi; 1/(2+cos(x)) 0 2*pi; 1/(x^2+1) -1 1; x*exp(x) 0 1; ln(x) 1 2; abs(x-1) 0 3; 1/(x^2-4) 0 1')
sec('definite: ends at the edge, improper, divergent, outside the domain')
dfs('1/sqrt(9-x^2) 0 3; 1/sqrt(9-x^2) -3 3; x/sqrt(9-x^2) 0 3; x^2/sqrt(9-x^2) -3 3; x^3/sqrt(9-x^2) 0 3; 1/sqrt(x^2-9) 3 5; 1/sqrt(x^2-9) -5 -3; x/sqrt(x^2-9) -5 -3; 1/(x*sqrt(x^2-9)) 3 6; 1/(x*sqrt(x^2-9)) -6 -3; 1/(x*sqrt(x^2-1)) 1 2; 1/(x*sqrt(x^2-1)) 1 inf; 1/(x*sqrt(x^2-1)) -inf -1;'
    '1/(x*sqrt(x^2-9)) 3 inf; 1/(x^2*sqrt(x^2-9)) 3 inf; 1/(x*sqrt(x^2+1)) 1 inf; 1/(x^2*sqrt(x^2+1)) 1 inf; 1/(x^2+1)^(3/2) 0 inf; 1/(x^2+1)^(3/2) -inf inf; x/(x^2+1)^(3/2) 0 inf; 1/(x^2+4)^(5/2) 0 inf; 1/(x^2-1)^(3/2) 2 inf; 1/(x^2+2*x+5)^(3/2) -inf inf; 1/sqrt(2*x-x^2) 0 2; 1/sqrt(3-2*x-x^2) -3 1; 1/sqrt(x-x^2) 0 1; x/sqrt(x-x^2) 0 1; 1/((1+x)*sqrt(1-x^2)) 0 1; 1/((x^2+1)*sqrt(1-x^2)) -1 1; sqrt((1-x)/(1+x)) -1 1; (sqrt(x^2+1)-1)/x^2 0 1; (1-sqrt(1-x^2))/x^2 0 1;'
    '1/sqrt(x^2+1) 0 inf; 1/sqrt(x^2-9) 5 inf; sqrt(x^2+1) 0 inf; 1/(9-x^2)^(3/2) 0 3; 1/(x*sqrt(x^2+1)) 0 1; 1/(x^2*sqrt(9-x^2)) 0 1; 1/(x^2*sqrt(9-x^2)) -1 1; 1/sqrt(x^2-2*x+1) 0 1; 1/sqrt(x^2) -1 1; x/sqrt(x^2+1) -inf 0; sqrt(x^2-9) 0 5; sqrt(x^2-9) -5 5; 1/sqrt(x^2-9) 0 2; sqrt(9-x^2) 0 4;'
    '1/sqrt(x) 0 1; ln(x) 0 1; 1/x 0 1; 1/x -1 1; 1/x^2 -1 1; 1/x^2 1 inf; exp(-x) 0 inf; exp(-x^2) 0 inf; 1/(x^2+1) -inf inf; x*exp(-x) 0 inf; 1/x^(1/3) 0 1; 1/(x-1)^2 0 2; tan(x) 0 pi/2; 1/(x^2-1) 2 inf; ln(x)/x^2 1 inf; exp(-x)*sin(x) 0 inf')
print('\n'.join(seen))
