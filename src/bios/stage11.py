import sys,struct,hashlib,os
R=sys.argv[1]+'/'; sys.path[:0]=[R+'bios']; os.chdir(R)
import volume as V
O=0xae0000; L=lambda p:open(R+p,'rb').read(); d=L('build/stage8.rom')
DATA_GUID='fe612b72-203c-47b1-8560-a66d946eb371'
def drop_iommu(s):
    s=bytearray(s); u=lambda f,o:struct.unpack_from(f,s,o); base,=u('<I',0x30); o,=u('<I',0x2c); n,=u('<I',o); k2=0
    for k in range(n):
        p,=u('<I',o+4+4*k); m,=u('<I',p+28); l=list(u('<%dI'%m,p+32))
        f=[c for c in l if u('<I',base+c+12)[0] in(0x37,0x71) and u('<H',base+c+22)[0]==k and u('<H',p+8)[0]==1]
        if not f: continue
        k2+=len(f); l=[c for c in l if c not in f]; struct.pack_into('<I',s,p+28,len(l)); struct.pack_into('<%dI'%m,s,p+32,*l,*[0]*len(f))
    assert k2==2; return bytes(s)
x=V.open_volume(d,O)[5]; (q,h,w),=V.inner(x)
f=[w[p:p+z] for p,z,u,_ in V.files(w)[0] if str(u)==DATA_GUID][0]; b=b''; k=0
for t,c in V.open_sections(f):
    i=c.find(b'$SPF')
    if i>=0: c=c[:i]+drop_iommu(c[i:]); k+=1
    b+=b'\0'*(-len(b)%4)+V.section(t,c)
assert k==1; n=bytearray(f[:24]+b); V.seal_file(n); w=V.replace_file(w,DATA_GUID,bytes(n))
w=V.insert_file(w,V.module('6d1f3a52-8c47-4e0b-9b36-bc250f7a0029','MenuFtpm',L('tcg/built/menu-ftpm.efi'),bytes.fromhex('0272c19fefb2a19346b3276d32fc41604208')))
r=V.close_volume(d,O,V.swap(x,q,h,w)); assert len(r)==1<<24
open(R+'build/stage11.rom','wb').write(r); print(hashlib.sha256(r).hexdigest())
