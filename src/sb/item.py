import struct,uuid,sys
import volume as V, tabs
OWN=uuid.UUID('6b0f7d52-93c1-4e0a-a7d4-2f5b8c3e9a71').bytes_le
SIO=bytes.fromhex('55c81b947ebfcb4f882f7aead15c9d47')
TSE='b1da0adf-4f77-4070-a88e-bffe1c60529a'; DATA_GUID='fe612b72-203c-47b1-8560-a66d946eb371'; SETUP='899407d7-99fe-43d8-9a21-79ec328cac21'
def patch_tse(b):
    return tabs.tabs(bytes(b))
def fix_screens(b):
    b=bytearray(b); assert b.count(SIO)==1; i=b.find(SIO); assert b[i-17:i-15]==b'\x0f\x21' and b[i-4:i]==b'\1\0\0\0'; b[i:i+16]=OWN
    a='SIO Configuration'.encode('utf-16le'); n='Secure Boot'.ljust(17).encode('utf-16le'); assert b.count(a)==1; b=b.replace(a,n); return bytes(b)
def fix_setup_data(s):
    s=bytearray(s); base,=struct.unpack_from('<I',s,0x30); o,=struct.unpack_from('<I',s,0x2c); n,=struct.unpack_from('<I',s,o)
    pg=[struct.unpack_from('<I',s,o+4+4*k)[0] for k in range(n)]
    find_page=lambda f:[k for k,p in enumerate(pg) if struct.unpack_from('<HH',s,p+8)==(1,f)][0]
    a,z=find_page(0x2712),find_page(0x2714)
    assert z==0x23
    entries_of=lambda k:list(struct.unpack_from('<%dI'%struct.unpack_from('<I',s,pg[k]+28)[0],s,pg[k]+32))
    la,lz=entries_of(a),entries_of(z); sio=[c for c in la if struct.unpack_from('<I',s,base+c+12)[0]==0x17]; assert len(sio)==1; sio=sio[0]; r=base+sio
    assert struct.unpack_from('<H',s,r+22)[0]==a and struct.unpack_from('<ii',s,r+48)==(-4,-1)
    struct.pack_into('<H',s,r+22,z); struct.pack_into('<ii',s,r+48,0,0)
    la.remove(sio); struct.pack_into('<I',s,pg[a]+28,len(la)); struct.pack_into('<%dI'%(len(la)+1),s,pg[a]+32,*la,0)
    blank=[c for c in lz if struct.unpack_from('<H',s,base+c+20)[0]==8][-1]
    s+=b'\0'*(-len(s)%8); new=len(s); lz+=[blank,sio]; s+=s[pg[z]:pg[z]+28]+struct.pack('<%dI'%(len(lz)+1),len(lz),*lz)
    struct.pack_into('<I',s,o+4+4*z,new)
    g,=struct.unpack_from('<I',s,0x40); t,=struct.unpack_from('<I',s,0x38); assert s[g+0x48:g+0x58]==SIO and s[g+0x58:g+0x5c]==b'\x99\0\0\0' and s[t+8:t+16]==bytes.fromhex('e401000099000000')
    s[g+0x48:g+0x5c]=OWN+b'\2\0\0\0'; s[t+12:t+16]=b'\2\0\0\0'; return bytes(s)
def file_of(v,g): return [v[p:p+z] for p,z,h,t in V.files(v)[0] if str(h)==g][0]
def pe(f): return [c for t,c in V.open_sections(f) if t==0x10][0]
def apply(v):
    v=V.replace_file(v,TSE,V.rebuild(file_of(v,TSE),patch_tse(pe(file_of(v,TSE))))); v=V.replace_file(v,SETUP,V.rebuild(file_of(v,SETUP),fix_screens(pe(file_of(v,SETUP)))))
    f=file_of(v,DATA_GUID); ss=V.open_sections(f); b=b''; k=0
    for t,c in ss:
        i=c.find(b'$SPF')
        if i>=0: c=c[:i]+fix_setup_data(c[i:]); k+=1
        b+=b'\0'*(-len(b)%4)+V.section(t,c)
    assert k==1; n=bytearray(f[:24]+b); V.seal_file(n); return V.replace_file(v,DATA_GUID,bytes(n))
