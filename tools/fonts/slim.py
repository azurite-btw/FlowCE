#!/usr/bin/env python3
"""slim.py: the last step on src/ui_fontdata.c (after add_operators.py and hint.py), what the app does not need:
the 24 px faces (level 2 of ui_math.cc draws at 20 px) and each glyph's code (the index tables find it): 10 KB."""
import os, re
P = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'src', 'ui_fontdata.')
s = open(P + 'c').read()
for f in ('ui_mu24', 'ui_mi24'):
    s, n = re.subn(r'static const unsigned char %s_bits.*?\nconst ui_face %s = [^\n]*\n\n?' % (f, f), '', s, flags=re.S)
    assert n == 1, f
s, n = re.subn(r'\{\d+,(\d+,\d+,\d+,\d+,-?\d+,-?\d+)\}', r'{\1}', s)
assert n, 'the codes are gone already'
open(P + 'c', 'w').write(s)
h = open(P + 'h').read()
open(P + 'h', 'w').write(re.sub(r'extern const ui_face ui_m[ui]24;\n', '', h))
print(n, 'glyphs')
