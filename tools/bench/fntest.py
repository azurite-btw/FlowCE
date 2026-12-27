"""fntest.py <a> <b> [part of a line...]: lines that are a menu function (solve(...,x), shown without its name): left, right and DEL from every place
of the caret, on both builds. From the start of the argument left goes before the name since the function's name is hidden (not between name and bracket)"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu')); import graphtest_core as G
from cemu import Emu,KB,map_symbol
from concurrent.futures import ThreadPoolExecutor
L=['solve(x^2-5x+6=0,x)','factor(x^(2)-4)','expand((x+1)*(x-2))','partfrac((x+1)/(x^(2)-4))','simplify(sqrt(x+1)*sin(x))','solve(3b+2=11,b)','factor()','solve(,x)','solve([x+y=1,x-y=3],[x,y])','2*factor(12)+1','subst(x^(2)+1,x=2)','solve([,],[x,y])','analyze(x^(3)-x)','gcd(12,18)','gcd(,)','ifactor(84)','det([[1,2],[3,4]])','implicitdiff(x*y=1,x,y)','irem(17,5)+1','fsolve(cos(x)=1,x=0..20)','tangent(x^(2),1/2)','laplace(8,)']
if len(sys.argv)>3: L=[s for s in L if any(a in s for a in sys.argv[3:])]
u24=lambda b:b[0]|b[1]<<8|b[2]<<16
def run(a):
    st,s=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800+int(os.environ.get('SHIFT','0'))); e.wait_idle(timeout=5000)
    y=lambda n:map_symbol(n,mapfile=e.mapfile); el=y('__ZL9Edit_Line') or y('_Edit_Line'); ln=y('_Line'); ll=y('_Last_Line'); cu=y('_Cursor')
    from cemu import line_record; size,col=line_record(e.mapfile)
    def text(): return e.peek(u24(e.peek(el,3)),90).split(b'\0')[0].decode()
    def caret(): return u24(e.peek(cu,3))+u24(e.peek(u24(e.peek(ln,3))+u24(e.peek(ll,3))*size+col,3))
    def key(k): e.cmd(f'key {k} 30'); G.settle(e,4000)
    def put(i): e.poke(e_cu,bytes([i,0,0])) # (the lines are under 38 characters: Cursor.x is the caret)
    e_cu=cu; R={}
    for i in range(len(s)+1):
        for k in 'left','right','del':
            e.paste(s); put(i); key(k); R[i,k]=(text(),caret())
            if text(): key('clear')
    e.close(); return s,R
J=[(st,s) for s in L for st in sys.argv[1:3]]
if __name__=='__main__':
    with ThreadPoolExecutor(8) as p: R=list(p.map(run,J))
    for (s,a),(_,b) in zip(R[::2],R[1::2]): print('%-30s'%s,len(a),'keys; differ:',[(k,a[k],b[k]) for k in a if a[k]!=b[k]])
