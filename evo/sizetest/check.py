#!/usr/bin/env python3
"""check.py <app.evapp>...: runs the size test on an emulated Cortex-M33 as EVOKER's loader does (app_loader.c, run_image), at two
places in the archive, and with one byte damaged at its middle and near its end, which it must report. Needs unicorn (pip)."""
import struct, sys
from unicorn import *; from unicorn.arm_const import *
FLASH, END, RAM, STUB = 0xD00000, 0x1000000, 0x20000000, 0x30000000; FB = 0x60000000
def run(p, gap, base=RAM, api_call=None): # (api_call(u, slot): what answers the calls instead; ../app/screens.py)
    u = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS); u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_M33)
    u.mem_map(FLASH, END - FLASH, UC_PROT_READ | UC_PROT_EXEC); u.mem_map(RAM, 0x80000); u.mem_map(STUB, 0x1000); u.mem_map(FB, 0x26000)
    at = (END - gap - 48 - len(p)) & ~3; assert at >= FLASH, 'does not fit in the archive'
    h = p[596:]; text, data, bss, heap, stack, entry, got, nrel = struct.unpack_from('<8I', h, 8)
    u.mem_write(at, p); T = at + 596 + 64; block = 400000
    ram = list(struct.unpack_from(f'<{data // 4}I', h, 64 + text))
    for (o,) in struct.iter_unpack('<I', h[64 + text + data:64 + text + data + 4 * nrel]):
        v = ram[o // 4]; ram[o // 4] = v - RAM + base if v >= RAM else v - 0x8000000 + T if v >= 0x8000000 else v
    u.mem_write(base, struct.pack(f'<{len(ram)}I', *ram)); api = STUB + 0x800
    u.mem_write(STUB, b'\x70\x47' * 64); u.mem_write(api, struct.pack('<38I', FB if api_call else STUB | 1, *(STUB + 2 * i | 1 for i in range(1, 38))))
    out, clock = [], [0]
    def hook(u, a, n, _):
        i = (a - STUB) // 2
        if api_call and i < 38: return api_call(u, i)
        if i == 3: out.append(bytes(u.mem_read(u.reg_read(UC_ARM_REG_R2), 64)).split(b'\0')[0].decode())
        if i == 14: clock[0] += 1; u.reg_write(UC_ARM_REG_R0, clock[0])
        if i == 38: u.emu_stop()
    u.hook_add(UC_HOOK_CODE, hook, begin=STUB, end=STUB + 128)
    top = base + block; regs = (api, base, base + data + bss, top - stack)
    for r, v in zip((UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_R9, UC_ARM_REG_SP, UC_ARM_REG_LR), (*regs, base + got, top, STUB + 76 | 1)): u.reg_write(r, v)
    u.emu_start(T + entry | 1, STUB + 0x700)
    return out
for f in sys.argv[1:] if __name__ == '__main__' else ():
    p = open(f, 'rb').read(); print(f, len(p), 'bytes'); good = run(p, 0); print('  ' + '\n  '.join(good))
    assert good[-1] == 'ALL PARTS OK' and run(p, 100004)[-1] == 'ALL PARTS OK'
    for k in (len(p) // 4, len(p) - 5000):
        b = bytearray(p); b[k] ^= 4; o = run(bytes(b), 0); assert o[-1] == 'FAILED', o
    print('  moved: OK; damaged: reported')
