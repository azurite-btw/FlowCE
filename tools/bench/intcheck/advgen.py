import random
random.seed(77); r=random.randint; O=[]
def P(d,v='x'): return '+'.join([f'({r(-4,4)})*({v})^{i}' if i else f'({r(-4,4)})' for i in range(d)]+[f'({r(1,3)})*({v})^{d}' if d else f'({r(1,3)})'])
for _ in range(90): O.append(f'integrate(diff(({P(r(0,2))})*sqrt({P(r(3,5))}),x),x)')
for t in ('sin(x)','cos(x)','sin(2x)'):
    for _ in range(25): O.append(f'integrate(diff(({P(r(0,2),t)})*sqrt({r(2,5)}+({P(r(1,2),t)})^2),x),x)')
for _ in range(50): O.append(f'integrate(diff(({P(r(1,2))})*{random.choice(["tan(x)","1/sin(x)","1/cos(x)","tan(x)^2","ln(cos(x))","ln(sin(x))"])},x),x)')
for k in range(4):
    for f in ("tan(x)^2","1/cos(x)^2","sin(x)/cos(x)^2","sin(x)/cos(x)^3","sin(x)^2","cos(x)^3"): O.append(f'integrate(x^{k}*{f},x)')
for _ in range(40): O.append(f'integrate(diff(ln({P(1)}+sqrt({P(4)})),x),x)')
open('adv.txt','w').write('\n'.join(dict.fromkeys(O))+'\n')
