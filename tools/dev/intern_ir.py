#!/usr/bin/env python3
"""intern_ir.py <in.ll> <out.ll>: the C++ functions and variables of the linked program (LLVM text) made private to it. The link has every
caller, but the compiler does not know: with it, it drops parameters nobody uses, results nobody reads and the code behind settings that
never change. C names stay: the runtime, the toolchain's assembly and calls the compiler makes itself (memcpy) use them; so do new and delete.
Second names (a constructor's C1 for its C2) are private too: or the function goes on under that one, unknown to tools/dev/hot.txt."""
import re, sys
text = open(sys.argv[1]).read().split('\n')
keep = set(re.findall(r'_(_Z\w+)', '\n'.join(l for l in text if l.startswith('module asm') or ' asm ' in l))) # (named in assembly)
FN = re.compile(r'define (?:(?:linkonce_odr|weak_odr|linkonce|weak|hidden|dso_local) )+(.*?@"?(_Z[\w.$]+)"?\(.*)$')
VAR = re.compile(r'(@"?(_Z[\w.$]+)"? = )(?:(?:linkonce_odr|weak_odr|linkonce|weak|hidden|dso_local) )+((?:(?:local_)?unnamed_addr )?(?:global|constant|alias) .*)$')
keep |= set(re.findall(r'@"?(_Z(?:n[wa]|d[la])\w*)', '\n'.join(l for l in text if l.startswith('define ')))) # (operator new, delete)
f = v = 0
for i, l in enumerate(text):
    if (m := FN.match(l)) and m[2] not in keep: text[i] = 'define internal ' + re.sub(r' comdat(\(\$[^)]*\))?', '', m[1]); f += 1
    elif (m := VAR.match(l)) and m[2] not in keep: text[i] = m[1] + 'internal ' + re.sub(r', comdat(\(\$[^)]*\))?', '', m[3]); v += 1
assert f and v, 'nothing found: has the form of the LLVM text changed?'
open(sys.argv[2], 'w').write('\n'.join(text))
print(f'[intern] {f} functions and {v} variables private, {len(keep)} left as they are')
