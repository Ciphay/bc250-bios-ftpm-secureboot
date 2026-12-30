import sys,struct,hashlib
R=sys.argv[1]+'/'; sys.path[:0]=[R+'bios',R+'tcg']
import volume as V, patch as A
from uuid import UUID
B0=0x9e02000; F0=0xe02000; O=0xae0000
d=open(R+'build/stage4.rom','rb').read()
L=lambda p:open(R+p,'rb').read()
def te(p):
    k=struct.unpack_from('<I',p,60)[0]; assert p[k:k+4]==b'PE\0\0'; m,n=struct.unpack_from('<HH',p,k+4); so=struct.unpack_from('<H',p,k+20)[0]
    o=k+24; ep,bc=struct.unpack_from('<II',p,o+16); ib=struct.unpack_from('<I',p,o+28)[0]; dd=o+96; st=o+so
    assert m==0x14c and struct.unpack_from('<II',p,o+32)==(32,32)
    return struct.pack('<HHBBHIIQ',0x5a56,m,n,p[o+68],st,ep,bc,ib)+p[dd+40:dd+48]+p[dd+48:dd+56]+p[st:]
def move(t,new):
    t=bytearray(t); st=struct.unpack_from('<H',t,6)[0]; ib=struct.unpack_from('<Q',t,16)[0]; rv,rs=struct.unpack_from('<II',t,24)
    nb=new-st+40; dl=nb-ib; o=rv-st+40; stop=o+rs; k=0; assert rs
    while o<stop:
        pg,z=struct.unpack_from('<II',t,o); assert z>=8
        for i in range((z-8)//2):
            e=struct.unpack_from('<H',t,o+8+2*i)[0]
            if e>>12==0: continue
            assert e>>12==3; q=pg+(e&0xfff)-st+40; struct.pack_into('<I',t,q,struct.unpack_from('<I',t,q)[0]+dl&0xffffffff); k+=1
        o+=z
    struct.pack_into('<Q',t,16,nb); return bytes(t),k
def pad(n):
    assert n>=24; f=bytearray(b'\xff'*16+b'\0\xaa\xf0\0'+n.to_bytes(3,'little')+b'\xf8'+b'\xff'*(n-24)); h=bytearray(f[:24]); h[17]=h[23]=0; f[16]=-sum(h)&255; return bytes(f)
v=d[F0:]; fs,_=V.files(v); (p0,z0,_,_),=[f for f in fs if f[3]==0xf0]; old=v[p0:p0+z0]; assert z0==1073096
import uuid
def ffs(guid,kind,ss):
    b=b''
    for t,c in ss: b+=b'\0'*(-len(b)%4)+V.section(t,c)
    f=bytearray(uuid.UUID(guid).bytes_le+b'\0\0'+bytes([kind])+b'\0'+b'\0\0\0\xf8'+b); V.seal_file(f); return bytes(f)
nm=lambda s:(0x15,s.encode('utf-16le')+b'\0\0')
VAR2=uuid.UUID('2ab86ef5-ecb5-4134-b556-3854ca1fe1b4').bytes_le
pei=[('ChavePei',ffs('6d1f3a52-8c47-4e0b-9b36-bc250f7a0002',6,[(0x1b,b'\x02'+VAR2+b'\x08'),(0x12,te(L('tcg/gate-pei.efi'))),nm('ChavePei')]))]+[(n,L('tcg/parts/'+n+'.ffs')) for n in A.PEI]
dxe=[('ChaveDxe',ffs('6d1f3a52-8c47-4e0b-9b36-bc250f7a0003',7,[(0x13,b'\x02'+uuid.UUID('a0bc6e92-db71-4eb9-8788-1a36e2705163').bytes_le+b'\x08'),(0x10,L('tcg/gate-dxe.efi')),nm('ChaveDxe')]))]+[(n,L('tcg/parts/'+n+'.ffs')) for n in A.DXE]+[('MedeDxe',ffs('6d1f3a52-8c47-4e0b-9b36-bc250f7a0004',7,[(0x13,b'\x02'+uuid.UUID('94ab2f58-1438-4ef1-9152-18941a3a0e68').bytes_le+b'\x02'+uuid.UUID('8c4c9a41-bf56-4627-9e0a-c8386d66115c').bytes_le+b'\x03\x08'),(0x10,L('tcg/measure-dxe.efi')),nm('MedeDxe')])),('TabelaDxe',ffs('6d1f3a52-8c47-4e0b-9b36-bc250f7a0005',7,[(0x13,b'\x02'+uuid.UUID('6d1f3a52-8c47-4e0b-9b36-bc250f7a0001').bytes_le+b'\x08'),(0x10,L('tcg/table-dxe.efi')),nm('TabelaDxe')]))]
p=p0; new=b''
for n,f in pei:
    new+=b'\xff'*(-len(new)%8); ss=A.sections(f); i,=[i for i,s in enumerate(ss) if s[0]==0x12]; k=f.find(ss[i][2]); end=B0+p0+len(new)+k; assert end%4==0
    c,q=move(ss[i][2],end); ss[i]=(0x12,b'',c); f=A.rebuild(f,ss); assert f[k:k+len(c)]==c; print('PEI',n,hex(end),'addresses fixed',q); new+=f
new+=b'\xff'*(-len(new)%8); rest=z0-len(new); new+=pad(rest); assert len(new)==z0
u=[i for i in range(24,z0) if old[i]!=255]; assert not u or min(u)>z0-rest+24; new=bytearray(new)
for i in u: new[i]=old[i]
v=v[:p0]+bytes(new)+v[p0+z0:]; V.files(v)
r=d[:F0]+v; V.files(r[0xe00000:])
x=V.open_volume(r,O)[5]; (q,h,w),=V.inner(x)
for n,f in dxe: w=V.insert_file(w,f)
r=V.close_volume(r,O,V.swap(x,q,h,w)); assert len(r)==1<<24
open(R+'build/stage6.rom','wb').write(r); print('bytes kept at the end of the padding',len(u),'| free in the boot part',rest,'| main volume grew',hex(len(w)-len(V.inner(x).__next__()[2])))
print(hashlib.sha256(r).hexdigest())
