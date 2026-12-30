import sys,hashlib; sys.path.insert(0,sys.argv[1]+'/bios')
from volume import *
R=sys.argv[1]+'/'; O=0xae0000
d=open(R+'build/stage2.rom','rb').read()
x=open_volume(d,O)[5]; (q,h,v),=inner(x); v=bytearray(v)
G=uuid.UUID('4759e93e-8f44-448f-88a1-bd97fc47bea5')
(p,z,g,t),=[f for f in files(bytes(v))[0] if f[2]==G]
m=bytes.fromhex('c78424b80000000c000000c78424bc00000004000000'); f=v[p:p+z]
assert f.count(m)==1; i=f.find(m)+18; assert f[i]==4; f[i]=0
e=f[23]; seal_file(f); assert f[23]==e; v[p:p+z]=f
r=close_volume(d,O,swap(x,q,h,bytes(v))); open(R+'build/stage4.rom','wb').write(r)
print('module',g,'type',hex(t),'byte',hex(i),'4 -> 0',hashlib.sha256(r).hexdigest())
