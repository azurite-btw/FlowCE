#!/usr/bin/env python3
"""Add the large operators of STIX Two Math to the upright math faces (ui_mu*) of src/ui_fontdata.c, in place:
the integral sign, sum and product (the font's display forms, by glyph number), and the ring of f∘g.

The other glyphs stay byte for byte as generated. Run hint.py after it.
  python3 tools/fonts/add_operators.py
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mkfonts as M
import hint

if __name__ == '__main__':
    P = os.path.join(M.ROOT, 'src', 'ui_fontdata.c')
    s = open(P).read()
    # glyph number, size in ems of the font's own (the integral a little shorter than in print: the screen has 240 rows), room at each side
    NEW = [('∫', 1699, 0.75, 0), ('∑', 1647, 1, 0), ('∏', 1641, 0.9, 0), ('∘', 1655, 1, 0.08)]
    N = 0x80 + len(M.EXTRA)

    def table(name, kind):
        m = re.search(r'(static const \w+(?: \w+)? %s_%s)\[\d+\] = \{\n(.*?)\n\};' % (name, kind), s, re.S)
        return m, m.group(1)

    def put(m, head, n, cells, per):
        rows = ['  ' + ','.join(cells[i:i + per]) + ',' for i in range(0, len(cells), per)]
        return s[:m.start()] + '%s[%d] = {\n%s\n};' % (head, n, '\n'.join(rows)) + s[m.end():]

    first = 0x80 + M.EXTRA.index('∫')
    if first < int(re.search(r'ui_mu34_index\[(\d+)\]', s).group(1)): sys.exit('they are there already')
    for name in ['ui_mu%d' % size for size in M.MATH_SIZES if 'ui_mu%d_glyphs' % size in s]:
        size = int(name[5:])
        m, head = table(name, 'bits')
        bits = re.findall(r'\d+', m.group(2))
        new = []
        for ch, gid, em, side in NEW:
            adv, ox, oy, w, h, pix = hint.raster('STIXTwoMath.ttf', size * em, gid, hint.NORMAL, hint.crisp if size < 17 else M.shade)
            pad = round(size * side)
            new.append('{%d,%d,%d,%d,%d,%d,%d}' % (0x80 + M.EXTRA.index(ch), len(bits), adv + 2 * pad, w, h, ox + pad, oy))
            bits += [str(b) for b in M.encode(pix)]
        assert len(bits) < 65536
        s = put(m, head, len(bits), bits, 24)
        m, head = table(name, 'glyphs')
        glyphs = re.findall(r'\{[^{}]*\}', m.group(2)) + new
        s = put(m, head, len(glyphs), glyphs, 6)
        s = re.sub(r'(const ui_face %s = \{\d+,\d+,\d+,)\d+' % name, lambda k: k.group(1) + str(len(glyphs)), s)
        count = len(glyphs)
    for name in re.findall(r'(ui_\w+)_index\[\d+\]', s): # every index as long
        m, head = table(name, 'index')
        idx = re.findall(r'\d+', m.group(2))
        assert len(idx) == first, name
        idx += [str(count - len(NEW) + k) if name.startswith('ui_mu') else '255' for k in range(len(NEW))]
        s = put(m, head, N, idx, 24)
    open(P, 'w').write(s)
