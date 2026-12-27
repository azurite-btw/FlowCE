"""fncomma.py <state>: keys that must not turn a line shown by its function's name (focus.cc FNS) back into the typed call:
the comma, ) and DEL, in every function; and 2nd clear, which drops the function and keeps its expression. Prints the wrong ones: the line expected, or the name gone from the status bar"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu')); import graphtest_core as G, re
from cemu import Emu,KB,map_symbol,line_record
from concurrent.futures import ThreadPoolExecutor
C='comma'
T=[ # the line, the caret, keys, the line after them (None: any), its caret (None: any)
 ('subst(x^2,x=)',9,[C],'subst(x^2,x=)',12), ('subst(x^2,x=)',9,['right'],'subst(x^2,x=)',12), ('subst(x^2,x=)',12,['left'],'subst(x^2,x=)',9), ('subst(x^2,x=)',12,['del'],'subst(x^2,x=)',9),
 ('subst(x*y,x=2)',13,[C],'subst(x*y,x=2,)',14), ('subst(x*y,x=2)',13,[C,'del'],'subst(x*y,x=2)',13), ('subst(x*y,x=2)',13,['right'],'subst(x*y,x=2)',14),
 ('subst(1/(x),x=2)',10,[C],'subst(1/(x),x=2)',14), ('subst(sin(x),x=)',11,[C],'subst(sin(x),x=)',15), ('subst(log(8),x=2)',11,[C],None,None), ('subst(,x=)',6,['del'],'',0),
 # (in a longer line: no name in the status bar)
 ('5+subst(x^2,x=)',11,[C],'5+subst(x^2,x=)',14,0), ('subst(x^2,x=3)+1',9,[C],'subst(x^2,x=3)+1',12,0), ('2*subst(sqrt(x),x=)+1',14,[C],'2*subst(sqrt(x),x=)+1',18,0), ('subst(x^2,x=)+1',12,['left'],'subst(x^2,x=)+1',9,0),
 ('5+subst(x*y,x=2)',15,[C],'5+subst(x*y,x=2,)',16,0), ('5+subst(x*y,x=2,)',16,['del'],'5+subst(x*y,x=2)',15,0),
 # (a function of one argument, a comma in it: out of it)
 ('sin(x)',5,[C],'sin(x),',7,0), ('gcd(sqrt(8),)',10,[C],'gcd(sqrt(8),)',12), ('solve(sin(x),x)',11,[C],'solve([sin(x),],[x,y])',14), ('iquorem(abs(x),3)',13,[C],None,15),
 ('solve(x^2=4,x)',11,[C],'solve([x^2=4,],[x,y])',13), ('solve(x^2=4,x)',11,[C,'del'],'solve(x^2=4,x)',11), ('solve(x^2=4,x)',13,[C],'solve([x^2=4,],[x,y])',13),
 ('solve([x=1,y=2],[x,y])',14,[C],'solve([x=1,y=2,],[x,y,z])',15), ('solve([x=1,y=2],[x,y])',14,[C,'del'],'solve([x=1,y=2],[x,y])',14),
 ('solve([x=1,y=2,z=3],[x,y,z])',18,[C],'solve([x=1,y=2,z=3,],[x,y,z,t])',19), ('solve([a=1,],[a,b])',10,[C],'solve([a=1,],[a,b])',11),
 ('solve([x=1,y=2],[x,y])',14,['('],None,None), ('solve([x=1,y=2],[x,y])',14,[')'],'solve([x=1,y=2],[x,y])',14),
 ('solve(1/(x),x)',10,[')'],None,None), ('factor(1/(x))',11,[')'],'factor(1/(x))',12), ('factor(x)',8,[')'],'factor(x)',8),
 ('implicitdiff(x*y=1,x,y)',18,[C],'implicitdiff(x*y=1,x,y)',22), ('implicitdiff(x*y=1,x,y)',22,[C],'implicitdiff(x*y=1,x,y)',22)]
src=open(os.path.expanduser('~/Projects/flowce/src/focus.cc'),encoding='latin-1').read()
for f in re.findall(r'\{"(\w+)\(", "',src[src.index('FNS[] = {'):src.index('static bool fn_view(')]):
    if f not in('solve','subst','implicitdiff'):
        c=re.search(r'\{"%s\(", "[^"]*", 0, [12]'%f,src); s=f+('(8,3,5)' if c and c[0][-1]=='2' else '(8,3)' if c else '(8)')
        T+=[(s,len(s)-1,[C],s[:-1]+',)',len(s)),(s,len(s)-1,[C,'del'],s,len(s)-1)]
        if c: T.append((s,len(s)-1,['del','del','del'],None,None)) # (a value short)
D=['2nd','clear'] # (the function goes, its expression stays)
for f,w in re.findall(r'\{"(\w+)\(", "[^\n]*?(, 1)?\},',src[src.index('FNS[] = {'):src.index('static bool fn_view(')]):
    if f not in('solve','subst'): T+=[(f+'(8+x,3)',len(f)+2,D,'8+x' if w or re.search(r'\{"%s\(", "[^"]*", "'%f,src) else '8+x,3',1,0)] if re.search(r'\{"%s\(", "[^"]*", (0|"[^"]*"), [12]'%f,src) else [(f+'(8+x)',len(f)+4,D,'8+x',3,0)]
T+=[('solve(x^2=4,x)',11,D,'x^2=4',5,0),('solve([x+y=3,x-y=1],[x,y])',12,D,'x+y=3,x-y=1',5,0),('solve([,],[x,y])',7,D,'',0,0),('subst(x^2,x=3)',9,D,'x^2',3,0),('subst(x^2,x=)',12,D,'x^2',3,0),
 ('factor(sin(x))',12,D,'sin(x)',5,0),('invf(x^2,x>=0)',14,D,'x^2',3,0),('analyze(x^2)',12,D,'x^2',3,0),('5+factor(x)',10,D,'',0,0),('x^2+1',3,D,'',0,0),('factor()',7,D,'',0,0)]
u24=lambda b:b[0]|b[1]<<8|b[2]<<16
KEY={'(':'(' ,')':')'}
def run(part):
    out=[]; e=Emu(image=f'{KB}/emu/states/{sys.argv[1]}.ce'); e.run(800+int(os.environ.get('SHIFT','0'))); e.wait_idle(timeout=5000)
    y=lambda n:map_symbol(n,mapfile=e.mapfile); el=y('__ZL9Edit_Line') or y('_Edit_Line'); ln=y('_Line'); ll=y('_Last_Line'); cu=y('_Cursor'); lab=y('__ZL6fn_lab') or y('_fn_lab')
    size,col=line_record(e.mapfile)
    for s,p,K,want,at,*nm in part:
        for t in range(3): # (a press the emulator's clock lost or doubled: again)
            e.paste(s); e.poke(cu,bytes([p,0,0]))
            for k in K: e.cmd(f'key {G.N.get(k,k)} 30'); G.settle(e,4000)
            r=e.peek(u24(e.peek(el,3)),90).split(b'\0')[0].decode(); q=u24(e.peek(cu,3))+u24(e.peek(u24(e.peek(ln,3))+u24(e.peek(ll,3))*size+col,3))
            name=e.peek(lab,1)[0]; ok=(want in (None,r)) and at in (None,q) and (bool(name) if not nm else not name) or r==want==''
            for _ in range(3):
                if e.peek(u24(e.peek(el,3)),1)!=b'\0': e.cmd('key clear 30'); G.settle(e,4000)
            if ok: break
        if not ok: out.append((s,p,K,'->',r,q,'' if name else 'NO NAME','wanted',want,at))
    e.close(); return out
with ThreadPoolExecutor(16) as p: R=sum(p.map(run,[T[i::16] for i in range(16)]),[])
print(len(T),'cases,',len(R),'wrong'); [print(*r) for r in R]
