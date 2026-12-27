#!/usr/bin/env python3
"""titles.py: the steps' titles (src/steps.cc) wider than the long page's 274 px in ui_tb12, exit code 1 if any: run it after adding one"""
import os,re,sys
R=os.path.expanduser('~/Projects/flowce/src/')
def adv(f,n): # each character's advance: the face's index gives its glyph
    s=open(f).read(); g=re.findall(r'\{\d+,(\d+),',re.search(r'ui_glyph %s_glyphs\[\d+\] = \{(.*?)\n?\};'%n,s,re.S).group(1))
    x=re.search(r'ui_face %s = \{[^}]*,(\w+)\}'%n,s).group(1); x=[int(v) for v in re.findall(r'\d+',re.search(r'%s\[\d*\] = \{(.*?)\};'%x,s,re.S).group(1))]
    return {chr(c):int(g[k]) for c,k in enumerate(x) if c<128 and k<len(g)}
A=adv(R+'ui_fontdata.c','ui_tb12')
T=re.findall(r'^  \{S[TP]\("((?:[^"\\]|\\.)*)"\)',open(R+'steps.cc').read(),re.M); assert len(T)>400
L=sorted(((sum(A.get(c,7) for c in t),t) for t in set(T)),reverse=True)
bad=[x for x in L if x[0]>274]
print(len(T),'titles'); [print(*x) for x in bad or L[:3]]; sys.exit(bool(bad))
