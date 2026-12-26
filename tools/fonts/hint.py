#!/usr/bin/env python3
"""Draw the small faces of src/ui_fontdata.c again with their strokes on whole pixels (FreeType's hinter), in place.

mkfonts.py scales the outlines only: a thin stroke that falls between two rows came out as two gray ones.
Each glyph keeps its code, its font and (nearly) its advance.
  python3 tools/fonts/hint.py
"""
import ctypes as C, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mkfonts as M

FT = C.CDLL('libfreetype.so.6')
LIB = C.c_void_p(); assert not FT.FT_Init_FreeType(C.byref(LIB))
FT.FT_Get_Char_Index.argtypes = [C.c_void_p, C.c_ulong]
FT.FT_Load_Glyph.argtypes = [C.c_void_p, C.c_uint, C.c_int32]
FT.FT_Set_Char_Size.argtypes = [C.c_void_p, C.c_long, C.c_long, C.c_uint, C.c_uint]
at = lambda p, o, t: t.from_address(p + o).value
LIGHT, NORMAL = 0x4 | 0x20 | 1 << 16, 0x4 | 0x20 # drawn, with the autohinter: rows only, both ways
faces = {}

def face(path):
    if path not in faces:
        f = C.c_void_p(); assert not FT.FT_New_Face(LIB, os.path.join(M.SRC, path).encode(), C.c_long(0), C.byref(f)); faces[path] = f
    return faces[path]

def has(path, ch): return FT.FT_Get_Char_Index(face(path), ord(ch)) != 0

def raster(path, size, ch, mode, shade=M.shade):
    """(adv, ox, oy, w, h, pixels) as mkfonts.raster; ch: a character or a glyph's number"""
    f = face(path); FT.FT_Set_Char_Size(f, 0, round(size * 64), 72, 72)
    assert not FT.FT_Load_Glyph(f, ch if isinstance(ch, int) else FT.FT_Get_Char_Index(f, ord(ch)), mode)
    s = at(f.value, 152, C.c_void_p) # (the glyph slot: its bitmap and advance, 64-bit layout)
    rows, width, pitch, buf = at(s, 152, C.c_uint), at(s, 156, C.c_uint), at(s, 160, C.c_int), at(s, 168, C.c_void_p)
    left, top, adv = at(s, 192, C.c_int), at(s, 196, C.c_int), (at(s, 128, C.c_long) + 32) >> 6
    px = [[shade(C.c_ubyte.from_address(buf + y * pitch + x).value) for x in range(width)] for y in range(rows)] if buf else []
    P = [(x, y) for y in range(rows) for x in range(width) if px and px[y][x]]
    if not P: return adv, 0, 0, 0, 0, []
    a, b, c, d = min(x for x, _ in P), min(y for _, y in P), max(x for x, _ in P) + 1, max(y for _, y in P) + 1
    return adv, left + a, b - top, c - a, d - b, [px[y][x] for y in range(b, d) for x in range(a, c)]

def crisp(v): # a firmer step from gray to ink than mkfonts.shade: a small glyph has few full pixels
    a = v / 255.0
    if a < 0.22: return 0
    a = a ** 0.7
    return 1 if a < 0.5 else (2 if a < 0.74 else 3)

def glyph(path, size, ch, text):
    """hinted both ways, at the advance of the unhinted letter; in the interface's text each letter with 1 px after it"""
    g = raster(path, size, ch, NORMAL, crisp)
    adv = raster(path, size, ch, LIGHT)[0]
    if text and g[3] and ch.isalnum(): g = (0, 0) + g[2:]; adv = 2 + max(x for y in range(-g[2]) for x in range(g[3]) if g[5][y * g[3] + x] > 1) # (not a q's foot or a faint edge)
    if text and ch == '.' and max(g[5]) < 2: g = (g[0], 0, -1, 1, 1, [3]) # (two faint pixels: 1.6 read as 16)
    if text and g[3] and ch in '·.,;:': adv = max(adv, g[1] + g[3] + 1)
    return (adv,) + g[1:]

TEXT = {'tr': 'AtkinsonHyperlegible-Regular.ttf', 'tb': 'AtkinsonHyperlegible-Bold.ttf', 'mu': 'STIXTwoText-VF.ttf', 'mi': 'STIXTwoText-Italic-VF.ttf'}

def main():
    P = os.path.join(M.ROOT, 'src', 'ui_fontdata.c')
    s = open(P).read()
    for kind, sizes in (('tr', (9, 10, 12)), ('tb', (9, 10, 12)), ('mu', (10, 12, 14)), ('mi', (10, 12, 14))):
        for size in sizes:
            name = 'ui_%s%d' % (kind, size)
            bm = re.search(r'static const unsigned char %s_bits\[\d+\] = \{\n(.*?)\n\};' % name, s, re.S)
            gm = re.search(r'static const ui_glyph %s_glyphs\[\d+\] = \{\n(.*?)\n\};' % name, s, re.S)
            old = [int(x) for x in re.findall(r'\d+', bm.group(1))]
            bits, gl = [], []
            for g in re.findall(r'\{([^{}]*)\}', gm.group(1)):
                code, off, adv, w, h, ox, oy = map(int, g.split(','))
                ch = chr(code) if code < 0x80 else M.EXTRA[code - 0x80]
                path = TEXT[kind] if has(TEXT[kind], ch) else 'STIXTwoMath.ttf' if kind == 'mu' else 0
                if ch in M.EXTRA and (kind[0] == 't' and ch in 'θμσλπ≈' or ch in 'λ∫∑∏∘'): path = 0 # (another font's, a sign of its own size; ≈ became a = )
                data = old[off:off + (w * h + 3) // 4]
                if path:
                    a, ox, oy, w, h, pix = glyph(path, size, ch, kind[0] == 't')
                    adv = a if kind[0] == 't' else adv
                    data = M.encode(pix)
                gl.append('{%d,%d,%d,%d,%d,%d,%d}' % (code, len(bits), adv, w, h, ox, oy))
                bits += data
            rows = lambda c, n: '\n'.join('  ' + ','.join(map(str, c[i:i + n])) + ',' for i in range(0, len(c), n))
            s = s[:gm.start()] + 'static const ui_glyph %s_glyphs[%d] = {\n%s\n};' % (name, len(gl), rows(gl, 6)) + s[gm.end():]
            s = s[:bm.start()] + 'static const unsigned char %s_bits[%d] = {\n%s\n};' % (name, len(bits), rows(bits, 24)) + s[bm.end():]
    open(P, 'w').write(s)

if __name__ == '__main__': main()
