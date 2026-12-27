#!/usr/bin/env python3
"""Self-test of check.py's verdicts: right answers in several forms, and broken ones."""
from check import judge
R2 = 'integrate(sqrt(x^2+9),x)'; A2 = 'x*sqrt(x^2+9)/2+9*ln(x+sqrt(x^2+9))/2'
N9 = 'integrate(1/sqrt(x^2-9),x)'; XN = 'integrate(1/(x*sqrt(x^2-9)),x)'
CASES = [  # integral, answer, class, tag that begins the note
    (R2, A2, 'correct', ''), (R2, A2 + '+7', 'correct', ''), (R2, 'x*sqrt(x^2+9)/2+9/2*asinh(x/3)', 'correct', ''),
    (R2, '-1/2*(-x*sqrt(x^2+9))-9/2*ln(sqrt(x^2+9)-x)', 'correct', ''),
    (R2, A2.replace('+9*', '-9*'), 'wrong', ''), (R2, A2.replace('9*ln', '3*ln'), 'wrong', ''),
    (R2, 'x*sqrt(x^2+9)/2', 'wrong', ''), (R2, '-(' + A2 + ')', 'wrong', ''), (R2, A2 + '+x/1000', 'wrong', ''),
    (N9, 'ln(abs(x+sqrt(x^2-9)))', 'correct', ''), (N9, 'ln(x+sqrt(x^2-9))', 'correct', 'complex'),
    (N9, 'acosh(x/3)', 'wrong', ''),                      # right for x>3 only
    (XN, 'atan(sqrt(x^2-9)/3)/3', 'correct', ''), (XN, 'acos(3/x)/3', 'wrong', ''),  # sign for x<-3
    (XN, 'acos(3/abs(x))/3', 'correct', ''),
    ('integrate(sqrt(x^2-2*x+1),x)', 'x^2/2-x', 'wrong', ''), ('integrate(sqrt(x^2-2*x+1),x)', '(x-1)*abs(x-1)/2', 'correct', ''),
    ('integrate(1/(2+cos(x)),x)', '2/sqrt(3)*atan(tan(x/2)/sqrt(3))', 'correct', 'jump'),
    ('integrate(x^5-3*x+2,x)', 'x^6/6-3*x^2/2+2*x+x/1000', 'wrong', ''),  # small beside x^5 except near 0
    ('integrate(sqrt((x-1)/(x+1)),x)', 'sign(x)*sqrt(x^2-1)-sign(x)*ln(abs(x+sqrt(x^2-1)))', 'correct', ''),
    ('integrate(sqrt(x^2-2*x+1),x)', '(x-1)*abs(x-1)/2+sign(x-1)', 'correct', 'jump'),
    ('integrate(sqrt(x^2-2*x+1),x)', 'sign(x+1)*(x-1)^2/2', 'wrong', ''),
    ('integrate(1/sqrt(exp(2*x)+1),x)', 'ln(sqrt(exp(2*x)+1)-1)/2-ln(sqrt(exp(2*x)+1)+1)/2', 'correct', ''),  # round-off at x=-12
    ('integrate(1/x,x)', 'ln(abs(x))', 'correct', ''), ('integrate(1/x,x)', 'ln(x)', 'correct', 'complex'),
    ('integrate(sqrt(a*x^2+k),x)', 'x*sqrt(a*x^2+k)/2-k*ln(abs(sqrt(a*x^2+k)-sqrt(a)*x))/(2*sqrt(a))', 'correct', 'neg-param'),
    ('integrate(sqrt(a*x^2+k),x)', 'x*sqrt(a*x^2+k)/2', 'wrong', ''),
    ('integrate(sqrt(1+x^3),x)', '2/5*x*sqrt(x^3+1)+integrate(3/5/sqrt(x^3+1),x)', 'unevaluated', ''),
    ('integrate(sqrt(1+x^3),x)', '2/5*x*sqrt(x^3+1)+integrate(3/4/sqrt(x^3+1),x)', 'wrong', ''),
    ('integrate(x^2*exp(3x),x)', '(9x^2-6x+2)*exp(3*x)/27', 'correct', ''),
    ('integrate(1/sqrt(9-x^2),x,0,3)', 'pi/2', 'correct', ''), ('integrate(1/sqrt(9-x^2),x,0,3)', '-pi/2', 'wrong', ''),
    ('integrate(1/sqrt(9-x^2),x,0,3)', '1.5707963', 'decimal', ''), ('integrate(1/sqrt(9-x^2),x,0,3)', '1.58', 'wrong', ''),
    ('integrate(sqrt(x^2-9),x,-5,-3)', '10-9*ln(3)/2', 'correct', ''), ('integrate(sqrt(x^2-9),x,-5,-3)', '9*ln(3)/2-10', 'wrong', ''),
    ('integrate(abs(x-1),x,0,3)', '5/2', 'correct', ''), ('integrate(1/(1+x^2)^(3/2),x,-inf,inf)', '2', 'correct', ''),
    ('integrate(exp(-x^2),x,0,inf)', 'sqrt(pi)/2', 'correct', ''), ('integrate(1/x,x,0,1)', '+infinity', 'correct', 'divergent'),
    ('integrate(1/x,x,0,1)', '-infinity', 'wrong', 'divergent'), ('integrate(1/x^2,x,-1,1)', '-2', 'wrong', 'divergent'),
    ('integrate(1/x,x,-1,1)', '0', 'wrong', 'divergent'), ('integrate(1/x,x,-1,1)', 'undef', 'correct', 'divergent'),
    ('integrate(1/sqrt(x),x,1,inf)', '3', 'wrong', 'divergent'), ('integrate(1/sqrt(x),x,0,1)', 'undef', 'error', ''),
    ('integrate(2*sin(exp(2*x))*exp(2*x),x)', '-cos(exp(2*x))', 'correct', ''), ('integrate(sqrt(y^2+x^2),y)', 'y*sqrt(x^2+y^2)/2+x^2*ln(y+sqrt(x^2+y^2))/2', 'correct', ''),
    ('integrate(x,x)', '[0,x]', 'error', ''), ('integrate(x,x)', 'undef', 'error', ''), ('integrate(x,x)', 'foo(x)', 'unverified', ''),
]
if __name__ == '__main__':
    bad = 0
    for q, ans, want, tag in CASES:
        got, note = judge(q, ans)
        if got != want or (tag not in note.split() if tag else any(t in note for t in ('jump', 'complex', 'neg-param'))):
            bad += 1; print(f'FAILED {q} | {ans}: wanted {want} {tag}, got {got} {note}')
    print(f'{len(CASES) - bad}/{len(CASES)} passed'); raise SystemExit(bool(bad))
