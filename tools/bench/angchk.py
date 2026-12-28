# random products of sin, cos, tan of two or three angles: the antiderivative's slope against the integrand, and the steps' split against it
import random,subprocess,math,re,os,sys
random.seed(int(sys.argv[1])); B=os.path.expanduser('~/Projects/flowce-bench/'); Q=[]
ang=lambda: (lambda n,b: f"{'' if n==1 else n}x{b}")(random.choice([1,1,2,3,4,5]),random.choice(['','','+1','-2','+pi/3']))
while len(Q)<150:
    if random.random()<.3: a,b=random.sample([-5,-3,-2,2,3,'0',5],2); q=f"1/((cos(x)-({a}))*(cos(x)-({b})))"
    else:
        fs=[random.choice(['sin','cos','tan','sec','csc','cot'])+f"({ang()})"+random.choice(['']*5+['^2','^2','^3','^4']) for _ in range(random.choice([2,2,3]))]; q='*'.join(fs)
    Q.append(q)
S={k:getattr(math,k) for k in ('sin','cos','tan','sqrt','exp')}; S.update(ln=math.log,pi=math.pi,abs=abs,atan=math.atan,sec=lambda u:1/math.cos(u),csc=lambda u:1/math.sin(u),cot=lambda u:1/math.tan(u),asin=math.asin,sign=lambda u:(u>0)-(u<0))
P=lambda s: re.sub(r'(\d)(?=[a-z(])',r'\1*',s).replace('^','**')
f=f"{B}tmp/ang{sys.argv[1]}.txt"; ok=bad=no=slow=0
from concurrent.futures import ThreadPoolExecutor
def run(q):
    try: return subprocess.run([B+'host/bin/hostgiac-worktree','-p','-k','-e',f'integrate({q},x)'],capture_output=True,text=True,timeout=8).stdout
    except subprocess.TimeoutExpired: return None
with ThreadPoolExecutor(3) as p: R=list(p.map(run,Q))
for q,o in zip(Q,R):
    if o is None: slow+=1; print('slow',q); continue
    a=o.strip().split(' -> ')[-1].split('  ~')[0]
    if 'integrate' in a or not a: no+=1; print('none',q,a[:80]); continue
    e=n=0
    for i in range(12):
        x=.123+.417*i; h=1e-5
        try: F=eval(P(q),{**S,'x':x}); d=(eval(P(a),{**S,'x':x+h})-eval(P(a),{**S,'x':x-h}))/2/h
        except Exception as z: continue
        if abs(F)>50: continue
        n+=1; e+=abs(F-d)>1e-3*(1+abs(F))
    if n<4: no+=1; print('unread',q,a[:120])
    elif e: bad+=1; print('WRONG',q,a[:200])
    else: ok+=1
# the sum shown by the first step ("Split into single angles: f=(sum)")
def steps(q):
    try: return subprocess.run([B+'host/bin/hostgiac-worktree','-S','-k','-e',f'integrate({q},x)'],capture_output=True,text=True,timeout=8).stdout
    except subprocess.TimeoutExpired: return ''
with ThreadPoolExecutor(3) as p: T=list(p.map(steps,Q))
sp=sw=ns=0
for q,o in zip(Q,T):
    ns+='NO STEPS' in o
    m=re.search(r'Split into single angles:  .*?=\((.*)\)$',o,re.M)
    if not m: continue
    n=e=0
    for i in range(12):
        x=.123+.417*i
        try: F=eval(P(q),{**S,'x':x}); d=eval(P(m[1]),{**S,'x':x})
        except Exception: continue
        if abs(F)>50: continue
        n+=1; e+=abs(F-d)>1e-3*(1+abs(F))
    if e or n<4: sw+=1; print('SPLIT WRONG',q,m[1][:200])
    else: sp+=1
print(sp,'splits right',sw,'wrong;',ns,'without steps')
print(ok,'right',bad,'wrong',no,'none',slow,'slow')
