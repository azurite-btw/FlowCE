#!/usr/bin/env python3
"""notlinked.py [min lines]: functions of src/ (not giac) with no symbol in the last p0000 and p1111 builds: dropped by the link, or inlined (static ones mostly)"""
import re,sys
least=int(sys.argv[1]) if len(sys.argv)>1 else 5; sys.argv=['x']; src=open('unused.py').read(); exec(src[:src.index('tot = 0; gone')])
s=' '.join(n for p in ('0000','1111') for n in re.findall(r'^(\S+) = ',open(os.path.expanduser(f'~/Projects/flowce-bench/out/en-steps-p{p}-v15-nightly/DEMO.map')).read(),re.M))
for f in fs:
    t=rd(f);b=blank(t);r=[]
    for a,e,br in tops(b):
        if not br: continue
        h=re.sub(r'__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)','',b[a:br]); m=re.match(r'\s*[^=(]*?\b([\w:~]+)\s*\(',h)
        if not m or m[1] in KW: continue
        n=m[1].split('::')[-1]; ln=t[a:e].count('\n')
        if f'{len(n)}{n}' not in s and not re.search(r'(^| )_%s(\.| |$)'%re.escape(n),s) and ln>=least: r.append(f"{n}{'(s)' if 'static' in h else ''}:{ln}")
    if r: print(f,' '.join(r))
