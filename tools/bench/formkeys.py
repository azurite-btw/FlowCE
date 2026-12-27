#!/usr/bin/env python3
"""formkeys.py <state>...: keys pressed while the forms of an answer are looked for (its hint "F4 forms", console_forms_warm in main.cc):
7 8 typed at 14 moments after the answer; the lines where a key was lost, and the longest wait from the 7 to its screen; then when the hint came (1 min for two)"""
import sys,os; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu')); sys.path.insert(0,os.path.expanduser('~/Projects/flowce-bench'))
import graphtest_core as G
from cemu import Emu,KB,map_symbol,line_record
from concurrent.futures import ThreadPoolExecutor
P=['x^2-4','sin(x)^4*cos(x)^3','(x^5+3x^2+1)/(x^2-4)','sqrt(8)+1/3','(2x+3)^6*(x-1)','ln(x^2*y)+ln(3x)']
W=[200,350,420,500,600,700,850,1000,1300,1700,2200,3000,4000,6000]
def go(a):
    st,p=a; e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000); lost=[]; mx=0
    u=lambda ad:(lambda b:b[0]|b[1]<<8|b[2]<<16)(e.peek(ad,3))
    y=lambda n:map_symbol(n,mapfile=e.mapfile); ed=y('__ZL9Edit_Line') or y('_Edit_Line')
    for w in W:
        e.paste(p); e.run(400); e.cmd('key enter 40'); e.wait_idle(); e.run(w)
        h=e.hash(); e.cmd('key 7 60'); t=60
        while e.hash()==h and t<6000: e.run(10); t+=10
        mx=max(mx,t); e.run(120); e.cmd('key 8 60'); G.settle(e,8000); e.run(300)
        s=bytes(e.peek(u(ed),8)).split(b'\0')[0].decode('latin1')
        if s!='78': lost.append((w,s))
        e.cmd('key clear 40'); G.settle(e,8000)
    e.paste(p); e.run(400); e.cmd('key enter 40'); e.wait_idle(); h=e.hash(); last=0
    for t in range(50,9000,50):
        e.run(50); n=e.hash()
        if n!=h: h=n; last=t
    e.close(); return f'{st:5} {p:24} lost {lost}  longest wait {mx} ms  last change {last} ms after the answer'
with ThreadPoolExecutor(12) as x:
    for r in x.map(go,[(s,p) for s in sys.argv[1:] for p in P]): print(r)
