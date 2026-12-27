#!/usr/bin/env python3
"""genstates.py <state>: from a state at the console, the states <state>-h-<set> (quit, the TI home screen; FlowCE is APPS 2) for genbench's sets"""
import sys,shutil
from genbench import *
def mk(n):
    st=sys.argv[1]; e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(6000)
    for l in S[n]: e.type(l); e.cmd('key enter 30'); poll(e); e.run(300)
    e.run(300); e.save(f'{KB}/emu/states/{st}-c-{n}.ce'); e.cmd('key 2nd 60'); e.run(150); e.cmd('key mode 60'); e.run(4000); e.key('clear')
    e.save(f'{KB}/emu/states/{st}-h-{n}.ce'); e.close()
    for x in 'hc': shutil.copy(f'{KB}/emu/states/{st}.map',f'{KB}/emu/states/{st}-{x}-{n}.map')
with ThreadPoolExecutor(6) as p: list(p.map(mk,S))
