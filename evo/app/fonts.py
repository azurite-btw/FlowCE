#!/usr/bin/env python3
"""fonts.py: ui_fontdata.c here, the Evo's letters, from the CE's (src/ui_fontdata.c, its glyphs' codes and order): math a little bolder with its strokes on whole
pixels, the interface's text a pixel larger. From the repository's root; needs Pillow and FreeType."""
import ctypes as C, re, sys
sys.path.insert(0, 'tools/fonts'); import hint as H; M = H.M
UP = {9: 10, 10: 11, 12: 13}; WEIGHT = 500
H.FT.FT_Set_Var_Design_Coordinates.argtypes = [C.c_void_p, C.c_uint, C.c_void_p]
for n in ('mu', 'mi'): assert not H.FT.FT_Set_Var_Design_Coordinates(H.face(H.TEXT[n]), 1, (C.c_long * 1)(WEIGHT << 16))
s = open('src/ui_fontdata.c').read()
for kind, sizes in (('tr', UP), ('tb', UP), ('mu', (10, 12, 14, 17, 20, 28)), ('mi', (10, 12, 14, 17, 20, 28))):
    for size in sizes:
        name = f'ui_{kind}{size}'; text = kind[0] == 't'
        bm = re.search(r'static const unsigned char %s_bits\[\d+\] = \{\n(.*?)\n\};' % name, s, re.S); gm = re.search(r'static const ui_glyph %s_glyphs\[\d+\] = \{\n(.*?)\n\};' % name, s, re.S)
        ix = re.search(r'const ui_face %s = \{.*?(\w+_index)\};' % name, s).group(1); codes = [int(x) for x in re.search(r'%s\[\d+\] = \{(.*?)\};' % ix, s, re.S).group(1).split(',') if x.strip()]
        old = [int(x) for x in bm.group(1).split(',') if x.strip()]; bits, gl = [], []
        for n, g in enumerate(re.findall(r'\{([^{}]*)\}', gm.group(1))):
            off, adv, w, h, ox, oy = map(int, g.split(',')); code = codes.index(n); ch = chr(code) if code < 0x80 else M.EXTRA[code - 0x80]
            path = H.TEXT[kind] if H.has(H.TEXT[kind], ch) else 'STIXTwoMath.ttf' if kind == 'mu' else 0
            if ch in M.EXTRA and (text and ch in 'θμσλπ≈' or ch in 'λ∫∑∏∘'): path = 0 # (as hint.py: a sign of its own)
            if size in (17, 20) and ch in '=+<>−±×≤≥≠≈': path = 0 # (hinted, their strokes were 1 px)
            data = old[off:off + (w * h + 3) // 4]
            if path:
                a, ox, oy, w, h, pix = H.glyph(path, UP.get(size, size) if text else size, ch, text) if size < 17 else H.raster(path, size, ch, H.NORMAL)
                if text and ch in 'ij' and max(pix[:w]) < 2: # (a dot of two faint rows: one full row)
                    pix = pix[w:]; h -= 1; oy += 1; pix[:w] = [3 * (p > 0) for p in pix[:w]]
                if text and ch in '.:;' and w == 1 and size > 9: ox = 1; a = 3 # (as in the larger sizes)
                if text and ch in ')]}_': a = max(a, ox + w + 1) # (they touched what came after)
                adv = a if text else adv; data = M.encode(pix)
            gl.append('{%d,%d,%d,%d,%d,%d}' % (len(bits), adv, w, h, ox, oy)); bits += data
        rows = lambda c, n: '\n'.join('  ' + ','.join(map(str, c[i:i + n])) + ',' for i in range(0, len(c), n))
        s = s[:gm.start()] + 'static const ui_glyph %s_glyphs[%d] = {\n%s\n};' % (name, len(gl), rows(gl, 6)) + s[gm.end():]
        s = s[:bm.start()] + 'static const unsigned char %s_bits[%d] = {\n%s\n};' % (name, len(bits), rows(bits, 24)) + s[bm.end():]
open('evo/app/ui_fontdata.c', 'w').write(s.replace('// Do not edit.', '// The Evo\'s letters: evo/app/fonts.py. Do not edit.', 1))
