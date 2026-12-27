"""reader/script.py <state>...: a saved session that holds a script (made by KhiCAS): loaded, a line added, saved again; the script must still be there"""
import sys,os,subprocess,glob,struct; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB
from PIL import Image
SC=b'def zz(x):\n  return x+4711\n'; W4=lambda n:struct.pack('>I',n); W2=lambda n:struct.pack('>H',n)
def line(t,ty): return W2(len(t))+W2(0)+bytes([ty,1])+t
st=b'python_compat(0);angle_radian(1);with_sqrt(1);autosimplify(1);'
S=b'XCAS\0'+W4(len(st))+st+W4(len(SC))+SC+line(b'7*8',0)+line(b'56',1)+line(b'',0)+W2(0)
d=f'{KB}/tmp/script'; os.makedirs(d,exist_ok=True); open(f'{d}/s.bin','wb').write(S)
cb=glob.glob(f'{KB}/nightly/CEdev/bin/convbin')[0]; r=subprocess.run([cb,'-j','bin','-k','8xv','-i',f'{d}/s.bin','-o',f'{d}/session.8xv','-n','session'],capture_output=True,text=True); assert not r.returncode,r.stdout
def ram(e): return b''.join(e.peek(a,4096) for a in range(0xD1A000,0xD40000,4096))
bad=0
for s in sys.argv[1:]:
    e=Emu(image=f'{KB}/emu/states/{s}.ce',shotdir=d); e.run(800); e.wait_idle(timeout=5000)
    e.cmd('key 2nd 60'); e.run(150); e.cmd('key mode 60'); e.run(4000); e.key('clear')
    e.send(f'{d}/session.8xv'); e.run(2000); e.key('apps'); e.run(1000); e.cmd('key 2 60'); e.run(3000); e.wait_idle(timeout=8000)
    e.paste('2+3'); e.key('enter'); e.wait_idle(timeout=8000); e.run(500); e.key('up'); e.key('up'); e.run(500); p=e.shot(f'{s}',1); e.key('clear')
    e.cmd('key 2nd 60'); e.run(150); e.cmd('key mode 60'); e.run(4000); m=ram(e); i=[k for k in range(len(m)) if m.startswith(SC,k) and m[k-4:k]!=b'' and int.from_bytes(m[k-4:k],'big') in (len(SC),len(SC)+1)]
    ok=[k for k in i if b'2+3' in m[k:k+200]]; print(s,'script kept' if ok else 'SCRIPT LOST',len(i)); bad|=not ok; e.close()
sys.exit(bad)
