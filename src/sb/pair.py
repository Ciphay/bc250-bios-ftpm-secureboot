import uuid,struct
import volume as V
def G(k): return uuid.UUID('6d1f3a52-8c47-4e0b-9b36-bc250f7a%04x'%k)
VAR='1807040d-5934-41a2-a088-8e0f777f71ab'; SEC='f80697e9-7fd6-4665-8646-88e33ef71dfc'; SMM='447a1b58-8f3e-4658-abaa-9e7b2280b90a'; MEASURE='6d1f3a52-8c47-4e0b-9b36-bc250f7a0004'; ORDER_FILE='fc510ee7-ffdc-11d4-bd41-0080c73c8881'
P=b'\2'; E=b'\3'; END=b'\x08'; NEVER=b'\7\x08'
def file_of(v,g):
    r=[v[p:p+z] for p,z,h,t in V.files(v)[0] if str(h)==g]; assert len(r)==1,g; return r[0]
def cond(f,k):
    d=[c for t,c in V.sections(f[24:]) if t in(0x13,0x1c)]; assert len(d)==1; d=d[0]; i=0
    while d[i]!=8: i+=17 if d[i]<3 else 1
    return d[:i]+P+G(k).bytes_le+E+END
def set_guid(f,g): f=bytearray(f); f[:16]=g.bytes_le; V.seal_file(f); return bytes(f)
def pair(v,parts,selector):
    read_file=lambda n:open(n,'rb').read(); var,sec,smm=file_of(v,VAR),file_of(v,SEC),file_of(v,SMM); o=file_of(v,ORDER_FILE); assert o.count(uuid.UUID(VAR).bytes_le)==1 and uuid.UUID(SEC).bytes_le not in o and uuid.UUID(SMM).bytes_le not in o
    vn,sn,mn=(read_file(f'{parts}/{n}-4700S.efi') for n in('NvramDxe','SecurityStubDxe','NvramSmm'))
    v=V.insert_file(v,set_guid(V.rebuild(var,None,NEVER),G(0x20))); v=V.insert_file(v,set_guid(V.rebuild(var,vn,NEVER),G(0x21)))
    v=V.insert_file(v,set_guid(V.rebuild(sec,sn,cond(sec,0x11)),G(0x22))); v=V.insert_file(v,set_guid(V.rebuild(smm,mn,cond(smm,0x11)),G(0x23)))
    v=V.replace_file(v,SEC,V.rebuild(sec,None,cond(sec,0x10))); v=V.replace_file(v,SMM,V.rebuild(smm,None,cond(smm,0x10)))
    measure=file_of(v,MEASURE); v=V.replace_file(v,MEASURE,V.rebuild(measure,None,cond(measure,0x10)))
    return V.replace_file(v,VAR,V.rebuild(var,read_file(selector)))
