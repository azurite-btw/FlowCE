#!/usr/bin/env python3
"""uigal.py <state> <dir> [name part...]: every kind of screen of the interface, one picture each (<dir>/<name>.png, twice the size) and
sheets of nine (<dir>/sheet-N.png), for a look at the layout (about a minute). THEME=<n>: in the n-th theme (1-12). Keys as keys.py"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu')); sys.path.insert(0,os.path.expanduser('~/Projects/flowce-bench'))
import graphtest_core as G
from cemu import Emu,KB
from PIL import Image,ImageDraw
from concurrent.futures import ThreadPoolExecutor
K={'F1':'y=','F2':'window','F3':'zoom','F4':'trace','F5':'graph'}
A='p:analyze((x^2-1)/(x-2)) enter w14'; Q='p:integrate(x*e^x,x) enter w6'; D='F5 6 w1 1 enter 2 enter right up 3 enter 5 enter'
S={ 'home':'','home-typed':'p:(x^2+1)/(x-1)+sqrt(x)','history':'p:1/3+1/6 enter w3 p:solve(x^2-5x+6=0,x) enter w4 p:diff(sin(x)/x,x) enter w4','history-up':'p:1/3+1/6 enter w3 p:solve(x^2-5x+6=0,x) enter w4 p:diff(sin(x)/x,x) enter w4 up up up',
 'ans-frac':'p:1/3+1/6 enter w3','ans-solve':'p:solve(x^2-2x-5=0,x) enter w5','ans-ineq':'p:x^2-4>0 enter w5','ans-system':'p:solve([x+y=3,x-y=1],[x,y]) enter w5','ans-int':'p:integrate(1/(x^2-4),x) enter w6','ans-dec':'p:sqrt(2)+pi enter w3','ans-matrix':'p:[[1,2],[3,4]]^(-1) enter w4','ans-list':'p:seq(k^2,k,1,8) enter w4','ans-long':'p:expand((x+2)^9) enter w4','ans-none':'p:solve(x^2=-1,x) enter w4','ans-error':'p:det([1,2]) enter w3','ans-pw':'p:diff(cases(x^2,x<1,2x-1),x) enter w5','ans-cases':'p:a*x^2>1 enter w4','ans-unevaluated':'p:integrate(cos(e^x),x) enter w9',
 'm-algebra':'F1','m-algebra-sel':'F1 down right','m-algebra-bar':'F1 up','m-algapps':'F1 0','m-calculus':'F2','m-calculus-bar':'F2 up','m-calcapps':'F2 0','m-trig':'F3','m-symbols':'F4','m-more':'F5','m-more-end':'F5 up','m-math':'math',
 'm-themes':'F5 3','m-plots':'F5 4','m-vectors':'F5 5','m-vecforms':'F5 5 0','m-file':'F5 8','m-matrices':'F5 9','m-matsize':'F5 9 1','m-quit':'F5 0','m-catalog':'F5 2 w2','m-catalog-entry':'F5 2 w2 down down enter w1','m-config':'mode','m-clear':'clear clear clear','m-2f1':'2nd F1','m-2f2':'2nd F2','m-2f3':'2nd F3','m-2f4':'2nd F4','m-2f5':'2nd F5','m-af1':'alpha F1','m-af2':'alpha F2','m-af3':'alpha F3','m-af4':'alpha F4','m-af5':'alpha F5','m-vars':'vars','m-prgm':'prgm','m-stat':'stat','m-apps':'apps',
 'f-area':'F2 0 1','f-volume':'F2 0 2','f-shells':'F2 0 3','f-tangent':'F2 0 7','f-value':'F1 8','f-piecewise':'F1 0 1','f-combine':'F1 0 2','f-diffquot':'F1 0 3','f-split':'F5 5 0 1','f-lines':'F5 5 0 2','f-surface':'F5 5 0 7','f-area-filled':'F2 0 1 p:x^2 enter p:x+2 enter',
 'd-empty':'F5 6 w1','d-data':D,'d-xstats':D+' F1 w2','d-ystats':D+' F2 w2','d-fitmenu':D+' F3 w1','d-fit':D+' F3 1 w3','d-edit':D+' F5 w1','d-plot':D+' F4 w5',
 'p-normal':'F5 7 w3','p-f1':'F5 7 w3 F1 w1','p-f2':'F5 7 w3 F2 w1','p-f3':'F5 7 w3 F3 w1','p-f4':'F5 7 w3 F4 w1',
 'g-plot':'p:plot(sin(x)) enter w6','g-f1':'p:plot(x^3-3x) enter w6 F1 w1','g-f2':'p:plot(x^3-3x) enter w6 F2 w1','g-f3':'p:plot(x^3-3x) enter w6 F3 w1','g-f4':'p:plot(x^3-3x) enter w6 F4 w1','g-f5':'p:plot(x^3-3x) enter w6 F5 w1','g-trace':'p:plot(x^3-3x) enter w6 trace w2 right w1','g-region':'p:solve([y>x^2,y<x+2],[x,y]) enter w6','g-field':'p:plotfield(x-y,[x,y]) enter w9',
 's-first':Q+' enter w5','s-second':Q+' enter w5 enter','s-last':Q+' enter w5 enter w1 enter w1','s-all':Q+' enter w5 F5 w2','s-quad':'p:solve(x^2-5x+6=0,x) enter w4 enter w5 enter','s-sys':'p:solve([x+y=3,x-y=1],[x,y]) enter w5 enter w5','s-long':'p:diff((x^2+1)*sin(x)/(x-1),x) enter w6 enter w8 enter enter',
 'a-1':A,'a-2':A+' right','a-3':A+' right right right','a-4':A+' right right right right','a-5':A+' right right right right right right','a-all':A+' F5 w3','a-work':A+' right right right right enter w9 enter','a-work2':A+' right enter w8 enter enter','a-pw':'p:analyze(cases(x^2,x<1,3-x)) enter w12 right right',
 'app-area':'p:area(x^2,x+2) enter w9','de':"p:desolve(y'=2y,x,y) enter w8" }
def go(a):
    n,ks=a
    try:
        e=Emu(image=f'{KB}/emu/states/{sys.argv[1]}.ce'); e.run(800); e.wait_idle(timeout=5000)
        t=int(os.environ.get('THEME','0')); pre=''
        if t: pre='graph 3 w1 '+'down '*((t-1)//2)+'right '*((t-1)%2)+'enter w1 '
        for k in (pre+ks).split():
            if k[0]=='w' and k[1:].isdigit(): e.run(int(k[1:])*1000); continue
            if k.startswith('p:'): e.paste(k[2:].replace('~',' ')); e.run(400); continue
            e.cmd(f'key {K.get(k,k)} 40'); G.settle(e,20000); e.run(300)
        f=f'{O}/{n}.bmp'; e.cmd('screenshot '+f); i=Image.open(f).convert('RGB'); os.remove(f); e.close(); return n,i
    except Exception as x: return n,str(x)
O=os.path.abspath(sys.argv[2]); os.makedirs(O,exist_ok=True); W=[(n,k) for n,k in S.items() if len(sys.argv)<4 or any(p in n for p in sys.argv[3:])]
with ThreadPoolExecutor(12) as p: R=list(p.map(go,W))
for n,i in R:
    if isinstance(i,str): print('failed',n,i[:100])
R=[(n,i) for n,i in R if not isinstance(i,str)]
for n,i in R: i.resize((640,480),0).save(f'{O}/{n}.png')
for s in range(0,len(R),9):
    o=Image.new('RGB',(3*326,3*256),(200,0,0)); d=ImageDraw.Draw(o)
    for j,(n,i) in enumerate(R[s:s+9]): x,y=j%3*326+3,j//3*256; d.text((x,y+1),n,'white'); o.paste(i,(x,y+13))
    o.save(f'{O}/sheet-{s//9:02d}.png')
print(len(R),'screens')
