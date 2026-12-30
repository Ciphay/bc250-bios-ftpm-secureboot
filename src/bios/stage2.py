import sys,hashlib; sys.path.insert(0,sys.argv[1]+'/bios')
from volume import *
R=sys.argv[1]+'/'; O=0xae0000
d=open(R+'build/stage1.rom','rb').read()
x=open_volume(d,O)[5]; (q,h,v),=inner(x); v=bytearray(v)
m=bytes.fromhex('0a8246020f0f380539051100'); i=v.find(m); assert i>0 and v.count(m)==1
p,z,g,t=[f for f in files(bytes(v))[0] if f[0]<=i<f[0]+f[1]][0]
f=v[p:p+z]; f[i-p+2]=0x47; e=f[23]; seal_file(f); assert f[23]==e; v[p:p+z]=f
w=insert_file(bytes(v),module('7f0d5a16-52c4-4b0e-9a3f-bc2500f79602','Ftpm',open(R+'efi/ftpm-module-flashed.efi','rb').read(),b'\x06\x08'))
assert len(w)==len(v),'volume grew'
r=close_volume(d,O,swap(x,q,h,w)); open(R+'build/stage2.rom','wb').write(r)
print('PSP screen in module',g,'inner',hex(len(v)),'->',hex(len(w)))
