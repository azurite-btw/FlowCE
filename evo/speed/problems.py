"""problems.py <flowce-bench folder> <problems.h>: the speed test's problems with the PC build's answers."""
import os, subprocess, sys
P = ['1/2+1/3', 'solve(x^2=8,x)', 'diff(x^9*sin(x),x)', 'factor(x^8-1)', 'integrate(x^2*exp(x),x)', 'integrate(1/(x^2+9),x)',
     'limit(sin(x)/x,x,0)', 'integrate(1/(x^4+1),x,0,inf)', 'tan(x)=x+sin(x)']
c = lambda s: '"' + s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n') + '"'
o = 'struct problem { const char *in, *out; };\nstatic const problem problems[] = {\n'
for p in P:
    r = subprocess.run([sys.argv[1] + '/host/bin/hostgiac-worktree', '-p', '-k', '-e', p], capture_output=True, text=True, check=True).stdout
    assert r.startswith(p + ' -> '), r
    o += f'  {{{c(p)}, {c(r[len(p) + 4:-1])}}},\n'
o += '};\n'
if not os.path.exists(sys.argv[2]) or open(sys.argv[2]).read() != o: open(sys.argv[2], 'w').write(o)
