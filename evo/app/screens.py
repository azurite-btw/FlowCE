#!/usr/bin/env python3
"""screens.py <folder> <key>...: FlowCE for the Evo on an emulated Cortex-M33, its loader and calls imitated (sizetest/check.py): the keys
are pressed one after another, each once the screen has rested, and `=name` saves the screen as <folder>/name.png. Keys: 0-9 . , ( ) + - * / ^ x
and the names of evo_api.h in lower case (enter, clear, 2nd, sin, frac, f1...), `'text` typed letter by letter; `stop:50` holds clear 50 looks into the next calculation, `offin:50` presses 2nd ON there, `hold:right:1000` holds a key 1000 ms, `wait:120000` presses none that long, `off` is 2nd ON.
`start` starts FlowCE again with the files it wrote (`file:NAME=path` first: with that file; `start full`: no room for more; `start hold:del:500`: DEL held).
Prints what is left when the app ends by itself. Needs unicorn (pip)."""
import re, struct, sys, zlib
from pathlib import Path
H = Path(__file__).resolve().parent; sys.path.insert(0, str(H.parent / 'sizetest'))
import check; from unicorn.arm_const import *
K = {n.lower(): int(v) for n, v in re.findall(r'\bK_(\w+)\s*(?:=\s*)?(\d+)', (H.parent / 'rEVOluTIon/api/evo_api.h').read_text())}
K |= {str(d): K[f'd{d}'] for d in range(10)} | dict(zip('.,()+-*/^x', (K[n] for n in 'dot comma lparen rparen add sub mul div pow xt'.split())))
L = dict(zip('abcdefghijklmnopqrstuvwyz', 'math frac prgm pow sin cos tan div square comma lparen rparen mul log 7 8 9 sub ln 4 5 6 add 1 2'.split()))
def png(u, f):
    b = struct.unpack('<76800H', u.mem_read(check.FB, 153600)); rows = b''.join(b'\0' + b''.join(bytes(((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31)) for v in b[y * 320:y * 320 + 320]) for y in range(240))
    c = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    f.write_bytes(b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>IIBBBBB', 320, 240, 8, 2, 0, 0, 0)) + c(b'IDAT', zlib.compress(rows)) + c(b'IEND', b''))
class done(Exception): pass
paste = None # (compare_ce.py's: `p:text` on the line at once)
def play(p, out, keys, gap=0, base=check.RAM, files=None): # (files: the archive's, kept for the next start)
    files = {} if files is None else files
    keys = [k for w in keys for k in ([x for c in w[1:] for x in (['alpha', L[c]] if c.isalpha() and c != 'x' else [c])] if w[0] == "'" and len(w) > 1 else [w])]; s = dict(ms=1000, rest=0, stop=0, off=False, held=0, until=0); said = []
    if keys and keys[0][:5] == 'hold:': _, k, ms = keys.pop(0).split(':'); s['held'], s['until'] = K[k], s['ms'] + int(ms)
    def call(u, i):
        r = lambda n: u.reg_read((UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)[n]); v = 0
        if i == 3: said.append(bytes(u.mem_read(r(2), 64)).split(b'\0')[0].decode())
        elif i == 6: v = K['enter'] # (wait_key: only the last message)
        elif i == 7:
            if s.pop('slept', 0): s['rest'] += 1
            elif 'offin' in s: s['offin'] -= 1; s['off'] = s['off'] or s['offin'] < 0 # (it calculates: no wait between two looks)
            while keys and s['rest'] > 40 and s['ms'] >= s['until']: # (the CE's idle work runs meanwhile)
                k = keys.pop(0)
                if k[0] == '=': png(u, out / f'{k[1:]}.png'); continue
                if k[:2] == 'p:': paste(u, k[2:].replace('~', ' ')); continue
                if k[:5] == 'stop:': s['stop'] = int(k[5:]); continue
                if k[:5] == 'wait:': s['until'] = s['ms'] + int(k[5:]); break
                if k[:6] == 'offin:': s['offin'] = int(k[6:]); continue
                if k[:5] == 'hold:': _, k, ms = k.split(':'); s['held'], s['until'] = K[k], s['ms'] + int(ms)
                s['rest'] = 0; v = K['clear' if k == 'off' else k]; s['off'] = k == 'off'; break
            if s['off']: v = K['clear'] # (2nd ON: clear without end)
            if not keys and s['rest'] > 40 and s['ms'] >= s['until']: raise done
        elif i == DELAY: s['ms'] += r(0); s['slept'] = 1
        elif i in (FIND, WRITE, NEXT):
            c = struct.unpack('<I', u.mem_read(r(0), 4))[0] if i == NEXT else 0; l = sorted(set(files) - {'full'})[c:c + 1] * (i == NEXT) # (its cursor: how many so far)
            if l: u.mem_write(r(0), struct.pack('<I', c + 1)); u.mem_write(r(1), l[0].encode() + b'\0')
            n = (l or [''])[0] if i == NEXT else bytes(u.mem_read(r(0), 9)).split(b'\0')[0].decode().upper()
            if i == WRITE:
                v = 0xFFFFFFFE if 'full' in files else 0
                if not v: files[n] = bytes(u.mem_read(r(1), r(2))); said.append(f'{n} written, {r(2)} bytes')
            elif n in files:
                try: u.mem_map(0x70000000, 0x1000000)
                except Exception: pass
                v = 0x70000000 + 0x8000 * sorted(files).index(n); u.mem_write(v, files[n])
            at = r(2 if i == NEXT else 1)
            if i != WRITE and at: u.mem_write(at, struct.pack('<I', len(files.get(n, b''))))
        elif i == TICKS: s['ms'] += .05; v = s['ms']
        elif i == DOWN and r(0) == K['clear'] and s['stop']: s['stop'] -= 1; v = not s['stop']
        elif i == DOWN and r(0) == s['held']: v = s['ms'] < s['until']
        u.reg_write(UC_ARM_REG_R0, int(v))
    try: check.run(p, gap, base, call)
    except done: return said, True
    return said, False
offs = {n: int(o) // 4 for n, o in re.findall(r'\(\*(\w+)\)\([^;]*;\s*/\*\s*(\d+)', (H.parent / 'rEVOluTIon/api/evo_api.h').read_text())}
TICKS, DELAY, DOWN, FIND, WRITE, NEXT = (offs[n] for n in 'ticks delay_ms key_down file_find file_write file_next'.split())
if __name__ == '__main__':
    out = Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
    files = {}
    for w in ' '.join(sys.argv[2:]).split(' start '):
        if w[:5] == 'full ': files['full'] = w = w[5:]
        while w[:5] == 'file:': a, w = w.split(' ', 1); n, a = a[5:].split('='); files[n] = Path(a).read_bytes()
        said, alive = play((H / 'out/flowce.evapp').read_bytes(), out, w.split(), files=files); print('running' if alive else 'ended', said)
