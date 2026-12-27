"""refcache.py: what a script saw on the reference build, kept in ref/<state>/ and made again when the state, the script or the problems change"""
import sys,os,pickle,hashlib
def cached(st,key,f):
    d=f'ref/{st}'
    if not os.path.isdir(d): return f() # (dev: always run)
    h=hashlib.md5((open(sys.argv[0]).read()+repr(key)+os.environ.get('SHIFT','0')).encode()).hexdigest()[:12]
    p=f'{d}/{os.path.basename(sys.argv[0])[:-3]}-{h}.pkl'
    if os.path.exists(p) and os.path.getmtime(p)>os.path.getmtime(f'emu/states/{st}.ce'): return pickle.load(open(p,'rb'))
    r=f(); pickle.dump(r,open(p+'~','wb')); os.replace(p+'~',p); return r
