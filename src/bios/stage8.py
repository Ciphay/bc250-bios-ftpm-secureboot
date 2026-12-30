import sys,struct,hashlib,uuid,os
R=sys.argv[1]+'/'; sys.path[:0]=[R+'bios',R+'tcg',R+'sb']; os.chdir(R)
import volume as V, item, pair
L=lambda p:open(R+p,'rb').read(); O=0xae0000
d=L('build/stage6.rom')
assert L('sb/parts/NvramDxe-4700S.efi')[0x7b8:0x7c1]==bytes.fromhex('48817c2440d3010000')
sb=L('sb/built/sbdxe.efi'); assert sb[0x12f0]==0 and sb[0x12f2]==0
dx=bytes.fromhex(L('sb/built/sbdxe.depex').decode())[:17]; assert dx==b'\2'+uuid.UUID('13a3f0f6-264a-3ef0-f2e0-dec512342f34').bytes_le
x=V.open_volume(d,O)[5]; (q,h,w),=V.inner(x); before=len(w)
w=item.apply(w); w=pair.pair(w,R+'sb/parts',R+'sb/built/selector.efi')
g=lambda k:'6d1f3a52-8c47-4e0b-9b36-bc250f7a%04x'%k
w=V.insert_file(w,V.module(g(0x24),'MenuSb',L('sb/built/menu.efi'),bytes.fromhex('0272c19fefb2a19346b3276d32fc41604208')))
w=V.insert_file(w,V.module(g(0x25),'SecureBootDXE',sb,dx+b'\2'+uuid.UUID(g(0x11)).bytes_le+b'\3\x08'))
w=V.insert_file(w,V.module(g(0x26),'VideoSec',L('sb/built/video.efi'),b'\2'+uuid.UUID('94ab2f58-1438-4ef1-9152-18941a3a0e68').bytes_le+b'\2'+uuid.UUID(g(0x11)).bytes_le+b'\3\x08'))
def freeform(n,c):
    b=bytearray(uuid.UUID(n).bytes_le+b'\0\0\x02\0'+b'\0\0\0\xf8'+V.section(0x19,c)); V.seal_file(b); return bytes(b)
w=V.insert_file(w,V.module(g(0x27),'PadraoDxe',L('sb/built/defaults.efi'),b'\2'+uuid.UUID('6441f818-6362-4e44-b570-7dba31dd2453').bytes_le+b'\x08'))
for n,k in(('PK','cc0f8a3f-3dea-4376-9679-5426ba0a907e'),('KEK','9fe7de69-0aea-470a-b50a-139813649189'),('db','fbf95065-427f-47b3-8077-d13c60710998'),('dbx','9d7a05e9-f740-44c3-858b-75586a8f9c8e')): w=V.insert_file(w,freeform(k,L(f'sb/keys-factory/{n}.bin')))
r=V.close_volume(d,O,V.swap(x,q,h,w)); assert len(r)==1<<24
v=r[O:O+struct.unpack_from('<Q',r,O+32)[0]]; fs,_=V.files(v); p,z,_,_=[f for f in fs if f[3]==0xb][0]
open(R+'build/stage8.rom','wb').write(r); print('unpacked volume',hex(before),'->',hex(len(w)),'| free after compression',len(v)-p-z,'bytes'); print(hashlib.sha256(r).hexdigest())
