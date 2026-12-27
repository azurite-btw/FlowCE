#!/usr/bin/env python3
"""labels.py [old ui_fontdata.c]: the menus' labels (src/focus_menu.cc) and their widths in ui_tr10, those wider than a cell of a
3-column card (97 px) first: run it after the fonts change (with a file: the widths before too)"""
import os,re,sys
R=os.path.expanduser('~/Projects/flowce/src/')
def adv(f,n): # each character's advance: the face's index gives its glyph
    s=open(f).read(); g=re.findall(r'\{\d+,(\d+),',re.search(r'ui_glyph %s_glyphs\[\d+\] = \{(.*?)\n?\};'%n,s,re.S).group(1))
    x=re.search(r'ui_face %s = \{[^}]*,(\w+)\}'%n,s).group(1); x=[int(v) for v in re.findall(r'\d+',re.search(r'%s\[\d*\] = \{(.*?)\};'%x,s,re.S).group(1))]
    return {chr(c):int(g[k]) for c,k in enumerate(x) if c<128 and k<len(g)}
F=[adv(f,'ui_tr10') for f in [R+'ui_fontdata.c']+sys.argv[1:]]
s=open(R+'focus_menu.cc').read(); L=[]
for m in re.finditer(r'static const fm_item (\w+)\[\] = \{(.*?)\n\};',s,re.S):
    for t in re.findall(r'^\s*\{.*?,.*?,.*?, *"([^"]+)"',m.group(2),re.M): L.append(([sum(a.get(c,5) for c in t) for a in F],m.group(1),t))
for w,m,t in sorted(L,reverse=True)[:24]: print(*w,m,t)
