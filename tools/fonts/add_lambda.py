#!/usr/bin/env python3
"""Add λ to the upright math faces (ui_mu*) of src/ui_fontdata.c, in place: the eigenvalues' cards.

From STIX Two Math, with mkfonts.py's own functions; the other glyphs stay byte for byte as generated.
  python3 tools/fonts/add_lambda.py
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mkfonts as M

P = os.path.join(M.ROOT, 'src', 'ui_fontdata.c')
CODE = 0x80 + M.EXTRA.index('λ')
s = open(P).read()

def table(name, kind):
    m = re.search(r'(static const \w+(?: \w+)? %s_%s)\[\d+\] = \{\n(.*?)\n\};' % (name, kind), s, re.S)
    return m, m.group(1)

def put(m, head, n, cells, per):
    rows = ['  ' + ','.join(cells[i:i + per]) + ',' for i in range(0, len(cells), per)]
    return s[:m.start()] + '%s[%d] = {\n%s\n};' % (head, n, '\n'.join(rows)) + s[m.end():]

if re.findall(r'\d+', table('ui_mu34', 'index')[0].group(2))[CODE] != '255': sys.exit('λ is there already')
for size in M.MATH_SIZES:
    name = 'ui_mu%d' % size
    m, head = table(name, 'bits')
    bits = re.findall(r'\d+', m.group(2))
    adv, ox, oy, w, h, pix = M.raster(M.font('STIXTwoText-Italic-VF.ttf', size, 400), 'λ')
    at = len(bits)
    bits += [str(b) for b in M.encode(pix)]
    assert len(bits) < 65536
    s = put(m, head, len(bits), bits, 24)
    m, head = table(name, 'glyphs')
    glyphs = re.findall(r'\{[^{}]*\}', m.group(2)) + ['{%d,%d,%d,%d,%d,%d,%d}' % (CODE, at, adv, w, h, ox, oy)]
    s = put(m, head, len(glyphs), glyphs, 6)
    s = re.sub(r'(const ui_face %s = \{\d+,\d+,\d+,)\d+' % name, lambda k: k.group(1) + str(len(glyphs)), s)
m, head = table('ui_mu34', 'index') # (the sizes share it)
idx = re.findall(r'\d+', m.group(2))
idx[CODE] = str(len(glyphs) - 1)
s = put(m, head, len(idx), idx, 24)
open(P, 'w').write(s)
