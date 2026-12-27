"""graphtest.py shots <state> <dir>: graph scenes, a screen after every key, given time to settle. graphtest.py taps <state>...: n quick taps in trace must end as n slow ones; ms for one tap."""
import sys,os; sys.path.insert(0, os.path.expanduser('~/Projects/flowce/tools/emu'))
from concurrent.futures import ThreadPoolExecutor
from cemu import Emu, KB
N={'x_var':'xton','f1':'y=','f2':'window','f3':'zoom','f4':'trace','f5':'graph'}
E={'sin':'sin x_var )','inv':'1 / x_var','tan':'tan x_var )','sq':'x_var ^ 2 right - 3','ln':'ln x_var )','sys':'x_var ^ 2 right + y'}
K='f1 right right left right up down right + right - left f1 left up + right f1 right 2nd right right right f1 right clear'
def start(st,x):
    e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000)
    for k in x.split()+['f5','enter']: e.cmd(f'key {N.get(k,k)} 30'); e.run(400)
    e.run(6000); return e # (past the battery read, 0.1 s deaf, a few s after the graph opens)
def settle(e,most=9000):
    h=e.hash(); q=t=last=0
    while t<most and q<1500:
        e.run(20); t+=20; g=e.hash()
        if g!=h: h=g; q=0; last=t
        else: q+=20
    return h,last
