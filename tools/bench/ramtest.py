"""ramtest.py <state>: the integer routines of src/ramcode.c against the boot code's own, 1,000 inputs each, registers kept included (40 s)"""
import os,random,sys; sys.path.insert(0,os.path.expanduser('~/Projects/flowce/tools/emu'))
from cemu import Emu,KB,map_symbol
st=sys.argv[1]; mf=f'{KB}/emu/states/{st}.map'; F=map_symbol('__frameset0',mapfile=mf)
H,IN,OUT,V=0xD5A000,0xD5A200,0xD5C000,0xD5A1F0; p3=lambda n:bytes([n&255,n>>8&255,n>>16&255]); random.seed(5)
E=[0,1,2,5,7,127,128,255,256,32767,32768,65535,65536,0x7FFFFF,0x800000,0xFFFFFF,0xFFFFFE,0xFF8000,0x00FF00]
R=lambda:random.choice(E) if random.random()<.4 else random.getrandbits(random.choice([4,8,12,16,20,24]))
def run(e,fn,I):
    o=[]
    for k in range(0,len(I),340):
        J=I[k:k+340]; b=b''.join(p3(h)+p3(c)+bytes([a]) for h,c,a in J)
        for i in range(0,len(b),700): e.poke(IN+i,b[i:i+700])
        c=b'\xF5\xC5\xD5\xE5\xDD\xE5\xFD\xE5\xDD\x21'+p3(IN)+b'\xFD\x21'+p3(OUT); L=H+len(c)
        c+=b'\xDD\x27\x00\xDD\x07\x03\xDD\x7E\x06\x11'+p3(0x923456)+b'\x37\xCD'+p3(fn)+b'\xFD\x2F\x00\xFD\x0F\x03\xFD\x1F\x06\xF5\xE1\xFD\x2F\x09\xED\x32\x07\xED\x33\x0C\x2A'+p3(V)+b'\x2B\x22'+p3(V)+b'\x11\0\0\0\xB7\xED\x52\xC2'+p3(L)
        c+=b'\x2A'+p3(V+3)+b'\x22'+p3(F)+b'\x3A'+p3(V+6)+b'\x32'+p3(F+3)+b'\x3E\x5A\x32'+p3(V+7)+b'\xFD\xE1\xDD\xE1\xE1\xD1\xC1\xF1\xC3'+p3(F)
        e.poke(H,c); e.poke(V,p3(len(J))+bytes(e.peek(F,4))+b'\0'); e.poke(F,b'\xC3'+p3(H))
        for _ in range(200):
            e.run(20)
            if e.peek(V+7,1)[0]==0x5A: break
        else: e.key('right'); e.run(500); assert e.peek(V+7,1)[0]==0x5A,'not run'
        q=e.peek(OUT,12*len(J)); u=lambda i:int.from_bytes(q[i:i+3],'little')
        o+=[(u(i),u(i+3),u(i+6),q[i+10],q[i+9]) for i in range(0,len(q),12)]
    return o
e=Emu(image=f'{KB}/emu/states/{st}.ce'); e.run(800); e.wait_idle(timeout=5000); bad=0
for n,rom,ok in (('__iand',0x134,0),('__imulu',0x158,0),('__bshl',0x100,1),('__bshru',0x104,1),('__ishru',0x184,2),('__sdivs',0x208,3),('__sdivu',0x20C,3),('__sremu',0x23C,3),('__idivs',0x13C,4)):
    I=[]
    while len(I)<1000:
        h,c,a=R(),R(),random.getrandbits(8)
        if ok==1: c=random.randrange(256)<<16|random.randrange(12)<<8|c&255 # (b: the count)
        if ok==2: c=c&0xFFFF00|random.randrange(26)
        if ok==3 and not c&0xFFFF or ok==4 and not c: continue
        I.append((h,c,a))
    f=map_symbol(n,mapfile=mf); A,B=run(e,rom,I),run(e,f,I); w=[]
    for i,x,y in zip(I,A,B):
        if ok==1: x,y=x[:4],y[:4] # (their flags are nobody's)
        if ok==3: x,y=[(t[0]&0xFFFF,t[1]&0xFFFF)+t[2:4] for t in (x,y)] # (the boot code changes bc's high byte and the carry)
        if x!=y: w.append((i,x,y))
    bad+=len(w); print(f'{n:9} {f:06X} {len(I)-len(w)} of {len(I)} the same',*[tuple(hex(v) for v in t) for t in (w[0] if w else ())])
e.close(); sys.exit(bad>0)
