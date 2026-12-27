"""workcheck.py [seed]: analyze's work for the domain, intercepts, symmetry and asymptotes on 105 functions against f in floats (PC build, ~1 min).
Reported though right: x^x at whole negative numbers, ln(ln(x)) far away, zeros close to a log's edge (ZERO), functions with no work (empty)"""
import subprocess,re,sys,random,os,math
from concurrent.futures import ThreadPoolExecutor
H=os.path.expanduser('~/Projects/flowce-bench/host/bin/hostgiac-worktree'); random.seed(int(sys.argv[1]) if len(sys.argv)>1 else 1); R=random.randint
B=['x^3-3x','ln(x)','x*ln(x)','sqrt(x)','sqrt(x^2-1)','atan(x)','tan(x)','x+1/x','x^(1/3)','ln(x^2+1)','(x^2+3)/(x-1)','exp(x)/x','2^x-x','1/x','sqrt(9-x^2)','1/sqrt(x-2)','ln(x)/(x-3)','sqrt(x)/(x-4)','ln((x-1)/(x+2))','asin(x-1)','sqrt(ln(x))','1/(exp(x)-1)','x/sqrt(x^2-4)','ln(ln(x))','abs(x)/x','1/sin(x)','sqrt(cos(x))','x*sin(x)','exp(1/x)','exp(-1/x)','x^x','1/x-1/(x-2)','(x^3-8)/(x-2)','sqrt(x-1)+sqrt(5-x)','1/(1+1/x)']
for _ in range(70):
    a,b,c,d,e=[R(-5,5) for _ in range(5)]
    B.append(random.choice(['(%d*x+%d)/(x^2+%d*x+%d)','(x^2+%d*x+%d)/(%d*x+%d)','ln(x^2+%d*x+%d)+%d*x+%d','sqrt(%d*x+%d)/(x+%d)+%d','(x^2+%d*x+%d)/(x^2+%d*x+%d)','x^3+%d*x^2+%d*x+%d-%d','ln(%d*x+%d)/(x+%d)+%d'])%(a,b,c,d))
E=dict(exp=math.exp,sqrt=math.sqrt,ln=math.log,atan=math.atan,asin=math.asin,sin=math.sin,cos=math.cos,tan=math.tan,pi=math.pi,e=math.e,abs=abs,oo=1e99,surd=lambda a,b:math.copysign(abs(a)**(1/b),a))
def py(s): return re.sub(r'(\d)(?=[a-z(])',r'\1*',s).replace('^','**').replace('exp*(','exp(')
def F(f):
    c=py(f)
    if f=='x^(1/3)': return lambda t:math.copysign(abs(t)**(1/3),t)
    def g(t):
        y=eval(c,E,{'x':t})
        if isinstance(y,complex): raise ValueError
        return y
    return g
def ok(g,t):
    try: g(t); return True
    except (ValueError,ZeroDivisionError): return False
    except OverflowError: return True
def run(a):
    f,w=a; en=dict(os.environ); base=subprocess.run([H,'-A','-e',f],env=en,capture_output=True,text=True,timeout=60)
    r=subprocess.run([H,'-A','-e',f],env=dict(en,WORK=w),capture_output=True,text=True,timeout=60)
    return f,w,r.returncode,r.stdout.split('\n')[len(base.stdout.split('\n'))-1:]
bad=n=0
W=('Domain','Intercepts','Symmetry','Asymptotes')
def rep(*a):
    global bad; bad+=1; print(*a)
with ThreadPoolExecutor(6) as p:
  for f,w,rc,o in p.map(run,[(f,w) for f in dict.fromkeys(B) for w in W]):
    if rc: rep('CRASH',f,w,rc); continue
    g=F(f); T='\n'.join(o)
    if len(o)<3: print('empty',f,w); continue
    if w=='Domain' and 'k*' not in T and 'Looked' not in T and 'period' not in T: # the last step's set
        m=[l.strip() for l in o if re.match(r'    (So:  )?(\(|\[|x!=|~)',l) and 'Factored' not in l][-1].replace('So:  ','')
        def inside(t):
            if m in('~all real numbers','~always true'): return True
            if 'x!=' in m: return all(abs(eval(py(q[3:]),E)-t)>1e-9 for q in m.split('|'))
            for iv in m.split('|'):
                a,b=[eval(py(q),E) for q in re.match(r'.(.*),(.*).$',iv).groups()]
                if a<t<b or(t==a and iv[0]=='[')or(t==b and iv[-1]==']'): return True
            return False
        for _ in range(60):
            t=random.uniform(-9,9); n+=1
            if ok(g,t)!=inside(t): rep('DOMAIN',f,m,t); break
        for t in range(-6,7):
            n+=1
            if ok(g,t)!=inside(t): rep('DOMAIN',f,m,t); break
    if w=='Intercepts':
        for t in re.findall(r'So:  f\(0\)=(.*)',T):
            n+=1
            if not ok(g,0): rep('F0dom',f,t); continue
            if abs(eval(py(t),E)-g(0))>1e-6*(1+abs(g(0))): rep('F0',f,t,g(0))
        if ok(g,0)!=('So:  f(0)' in T): rep('F0?',f)
        for l in re.findall(r'So:  (x=.*)',T):
            for q in l.split('|'):
                t=eval(py(q[2:]),E); n+=1
                if not(ok(g,t+1e-9) and abs(g(t+1e-9))<1e-3 or ok(g,t-1e-9) and abs(g(t-1e-9))<2e-3): rep('ZERO',f,q)
    if w=='Asymptotes':
        for at,l,r,_ in re.findall(r'^    x=(.*)\t(.*)\t(.*)\t~(.*)$',T,re.M):
            c=eval(py(at),E)
            for s,d in((l,-1),(r,1)):
                n+=1
                def v(h):
                    try: return g(c+d*h)
                    except OverflowError: return 1e300
                    except Exception: return None
                y,z=v(1e-3),v(1e-5)
                if s=='~no values': good=z is None
                elif z is None: good=False
                elif 'oo' in s: good=(z-y<0)==(s[0]=='-') if abs(z)<1e200 else (z<0)==(s[0]=='-')
                else: good=abs(z-eval(py(s),E))<0.15
                if not good: rep('SIDE',f,at,s,d,y,z)
        for L,s in re.findall(r'limit\(f\(x\),x,(-?oo)\)=(.*)',T):
            n+=1
            try: z=g(-1e6 if L[0]=='-' else 1e6)
            except (OverflowError,ValueError): continue
            if 'oo' in s: good=(z<0)==(s[0]=='-') and abs(z)>3
            else: good=s!='undef' and abs(z-eval(py(s),E))<1e-1
            if not good: rep('FAR',f,L,s,z)
    if w=='Symmetry':
        n+=1
        k='even' if 'even' in T else 'odd' if 'odd' in T else 'neither'
        q=[(g(t),g(-t)) for t in(.7,1.9,3.3,4.6,6.1) if ok(g,t) and ok(g,-t)]
        e=q and all(abs(a-b)<1e-6*(1+abs(a)) for a,b in q); d=q and all(abs(a+b)<1e-6*(1+abs(a)) for a,b in q)
        if k!=('even' if e else 'odd' if d else 'neither'): rep('SYM',f,k,q[:2])
        if k=='neither' and 'without' not in T and not re.search(r'f\(-?[\d.]+\)=',T): rep('SYM no numbers',f)
print(len(B),'functions',n,'comparisons',bad,'bad')
