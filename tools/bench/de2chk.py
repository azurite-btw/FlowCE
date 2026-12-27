"""de2chk.py [older PC binary]: desolve on 600 second order equations (letters, reducible, numbers): each answer put back into its equation and its values
by finite differences; with an older binary, the numbers-only ones' answers and steps must be the same. WRONG is a bug (25 s)"""
import subprocess,random,re,sys,math,cmath
from concurrent.futures import ThreadPoolExecutor
random.seed(7); R=random.choice; H='host/bin/hostgiac-worktree'
num=[]; Q=[]
def ic(q,der): return f"desolve([{q},y(0)={R([0,1,2,-1])},y'(0)={der}],x,y)"
G=['0','0','x','e^x','sin(x)','e^(-x)','x^2','cos(2x)','1/cos(x)','x*e^x']
for i in range(150):
    q=f"{R([1,1,2])}*y''+{R([-3,-2,-1,0,1,2,3,4])}*y'+{R([-2,-1,1,2,4,5,9])}*y={R(G)}"; num.append(ic(q,R([0,1,3])) if i%3==0 else f"desolve({q},x,y)")
for i in range(200):
    q=R(["y''+{a}^2*y={g}","y''+{a}*y={g}","{a}*y''+{b}*y=0","y''-{a}^2*y={g}","y''+2{a}*y'+{a}^2*y={g}","y''-({a}+{b})*y'+{a}*{b}*y=0","y''+{a}*y'={g}","y''-{a}*y={g}","x^2*y''+x*y'-{a}^2*y=0","x^2*y''+x*y'+{a}*y=0","y''+{n}y={a}","y''+{n}y=sin({a}*x)","y''={a}","y''+{a}*y'+{b}*y=0"])
    q=q.format(a=R('akwmp'),b=R('bqn'),g=R(['0','0','x','e^x','sin(x)']),n=R([1,4,9])); Q.append(ic(q,R([0,1,'v'])) if i%3==0 and 'x^2' not in q else f"desolve({q},x,y)")
for i in range(250):
    k=R([1,2,3,-1,-2]); q=R(["y''={k}*y'^2","y''={k}*y*y'","y*y''={k}*y'^2","y*y''+y'^2=0","y''={k}*y'+x","y''={k}+y'^2","x*y''={k}*y'","x*y''={k}*y'+y'^2","y''={k}*x*y'^2","y''={k}*y^3","y''={k}*y^2*y'","(1+x^2)*y''+2x*y'={k}","y''=y'^3","y''*y'={k}","y''=e^(-y')","y''={k}*y'/y"]).format(k=k)
    Q.append(ic(q,R([1,2])) if i%2 else f"desolve({q},x,y)")
Q=list(dict.fromkeys(Q)); num=list(dict.fromkeys(num))
def run(b,qs,o='-p'):
    def one(q):
        try: return subprocess.run([b,o,'-k','-e',q],capture_output=True,text=True,timeout=10).stdout
        except subprocess.TimeoutExpired: return f'TIMEOUT {o} {q}\n'
    with ThreadPoolExecutor(8) as p: return ''.join(p.map(one,qs))
L=dict(k=.83,a=.71,w=1.27,m=1.9,p=.57,b=1.13,q=.67,n=1.41,v=.9,C1=.8,C2=-.45)
E=dict(sqrt=cmath.sqrt,exp=cmath.exp,ln=cmath.log,sin=cmath.sin,cos=cmath.cos,tan=cmath.tan,atan=cmath.atan,abs=abs,pi=math.pi,e=math.e,asin=cmath.asin,sinh=cmath.sinh,cosh=cmath.cosh,i=1j,sign=lambda t:(t.real>0)-(t.real<0))
py=lambda s:re.sub(r'(?<![\w.])(\d+)([a-z(])',r'\1*\2',s).replace('^','**')
def check(q,ans):
    body=re.match(r'desolve\(\[?(.*?)(?:,y\(0\)=(\S+?),y\'\(0\)=(\S+?)\])?,x,y\)',q); eq=body[1]
    l,r=py(eq).split('='); f=f"({l})-({r})".replace("y''",'Y2').replace("y'",'Y1'); f=re.sub(r'\by\b','Y0',f); C=compile(f,'q','eval'); worst=0; seen=0
    for s in (ans.split(', ') if ans.startswith('y=') else [ans]):
        s=py(s[2:] if s.startswith('y=') else s)
        for sg in (1,-1):
            V={**L,**E,'C1':L['C1']*sg}; Y=lambda x:eval(s,V,{'x':x}); ok=0
            for x in ((.02,.05,.09) if body[2] else (.31,.62,1.07,1.9,3.3)):
                try:
                    h=2e-3; a,b,c,d,g=(complex(Y(x+j*h)) for j in (-2,-1,0,1,2)); y1=(a-8*b+8*d-g)/(12*h); y2=(-a+16*b-30*c+16*d-g)/(12*h*h)
                    if max(abs(t.imag) for t in (a,c,g))>1e-9 or max(abs(c),abs(y1),abs(y2))>1e3: continue
                    e=abs(eval(C,V,dict(Y0=c.real,Y1=y1.real,Y2=y2.real,x=x)))/(1+abs(y2)+abs(y1)+abs(c)); worst=max(worst,e); ok+=1
                except (ValueError,ZeroDivisionError,OverflowError): pass
            seen+=ok
            if body[2] and sg==1:
                try:
                    y0=complex(Y(0)); d0=(Y(1e-4)-Y(-1e-4))/2e-4; worst=max(worst,abs(y0-eval(body[2])),abs(d0-eval(py(body[3]),dict(L)))*1e-1)
                except (ValueError,ZeroDivisionError): return 'no value at 0'
    return 'nothing real' if not seen else 'WRONG %.2g'%worst if worst>1e-4 else ''
A=run(H,num+Q); out=dict(l.split(' -> ',1) for l in A.split('\n') if ' -> ' in l); n=no=0
for q in num+Q:
    a=out.get(q,'?').split('  ~ ')[0].split('  @@')[0].strip()
    if 'could not' in a or 'integrate(' in a or a in ('?','undefined'): no+=1; print('  none:',q) if '-v' in sys.argv else 0; continue
    try: m=check(q,a)
    except Exception as x: m='unread: %r'%x
    n+=1
    if m: print(m,'|',q,'|',a)
s=run(H,num+Q,'-S'); print(*[l for l in (A+s).split('\n') if l.startswith('TIMEOUT')],sep='\n'); print(n,'checked,',no,'without a formula,',s.count('NO STEPS'),'without steps')
if len(sys.argv)>1 and sys.argv[1]!='-v':
    cut=lambda t:re.sub(r', \d+ ms','',t)
    for o in '-p','-S': print(o,'numbers only: the same' if cut(run(sys.argv[1],num,o))==cut(run(H,num,o)) else 'DIFFER')
