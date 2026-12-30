import lzma,struct,uuid
LZ=uuid.UUID('ee4e5898-3914-4259-9d6e-dc7bd79403cf').bytes_le
al=lambda x,a:(x+a-1)&~(a-1)
def sum16(b): return sum(struct.unpack(f'<{len(b)//2}H',b))&0xffff
def size(b,o):
    z=int.from_bytes(b[o:o+3],'little')
    return (struct.unpack_from('<I',b,o+4)[0],8) if z==0xffffff else (z,4)
def files(v):
    n,hl,ext=struct.unpack_from('<Q',v,32)[0],*struct.unpack_from('<H2xH',v,48)
    assert v[40:44]==b'_FVH' and n==len(v) and sum16(v[:hl])==0
    p=al(ext+struct.unpack_from('<I',v,ext+16)[0],8) if ext else hl
    r=[]
    while p+24<=n and v[p:p+24]!=b'\xff'*24:
        assert not v[p+19]&1; z=int.from_bytes(v[p+20:p+23],'little'); assert z>=24 and p+z<=n
        h=bytearray(v[p:p+24]); h[17]=h[23]=0; assert sum(h)&255==0,hex(p)
        assert (sum(v[p+24:p+z])+v[p+17])&255==0 if v[p+19]&0x40 else v[p+17]==0xaa,hex(p)
        r.append((p,z,uuid.UUID(bytes_le=bytes(v[p:p+16])),v[p+18])); p=al(p+z,8)
    assert set(v[p:])<={255}
    return r,min(p,n)
def seal_file(f):
    f[20:23]=len(f).to_bytes(3,'little'); f[16]=f[17]=0; e=f[23]; f[23]=0
    f[16]=-sum(f[:24])&255
    f[17]=-sum(f[24:])&255 if f[19]&0x40 else 0xaa
    f[23]=e
def section(t,d):
    assert len(d)+4<0xffffff
    return (len(d)+4).to_bytes(3,'little')+bytes([t])+d
def module(guid,name,efi,depex):
    b=b''
    for t,d in((0x13,depex),(0x10,efi),(0x15,name.encode('utf-16le')+b'\0\0'),(0x14,b'\0\0'+'1.0'.encode('utf-16le')+b'\0\0')):
        b+=b'\0'*(-len(b)%4)+section(t,d)
    f=bytearray(uuid.UUID(guid).bytes_le+b'\0\0\x07\0'+b'\0\0\0\xf8'+b); seal_file(f); return bytes(f)
def grow(v,n):
    v=bytearray(v+b'\xff'*n); hl=struct.unpack_from('<H',v,48)[0]
    q,t=struct.unpack_from('<II',v,56); assert struct.unpack_from('<Q',v,64)[0]==0 and q*t==len(v)-n and n%t==0
    struct.pack_into('<Q',v,32,len(v)); struct.pack_into('<I',v,56,q+n//t)
    struct.pack_into('<H',v,50,0); struct.pack_into('<H',v,50,-sum16(bytes(v[:hl]))&0xffff); return bytes(v)
def insert_file(v,f):
    fs,p=files(v); g=uuid.UUID(bytes_le=f[:16]); assert g not in [x[2] for x in fs]
    missing=p+len(f)+24-len(v)
    if missing>0: v=grow(v,al(missing,0x10000))
    v=bytearray(v); v[p:p+len(f)]=f; assert len(files(bytes(v))[0])==len(fs)+1; return bytes(v)
def open_volume(d,o):
    n=struct.unpack_from('<Q',d,o+32)[0]; v=d[o:o+n]; fs,_=files(v)
    p,z,_,_=[f for f in fs if f[3]==0xb][0]; s,h=size(v,p+24)
    assert v[p+27]==2 and v[p+24+h:p+40+h]==LZ
    do=struct.unpack_from('<H',v,p+40+h)[0]; c=v[p+24+do:p+24+s]
    return v,p,z,do,c,lzma.LZMADecompressor(lzma.FORMAT_ALONE).decompress(c)
def pack_lzma(x,props):
    dict_len=struct.unpack_from('<I',props,1)[0]; pb,r=divmod(props[0],45); lp,lc=divmod(r,9)
    c=lzma.compress(x,lzma.FORMAT_ALONE,filters=[dict(id=lzma.FILTER_LZMA1,preset=9|lzma.PRESET_EXTREME,dict_size=dict_len,lc=lc,lp=lp,pb=pb)])
    assert c[:5]==props[:5]; return c[:5]+struct.pack('<Q',len(x))+c[13:]
def close_volume(d,o,x):
    v,p,z,do,c,_=open_volume(d,o); fs,_=files(v); assert fs[-1][0]==p
    n=pack_lzma(x,c[:13]); f=bytearray(v[p:p+24+do]+n); _,h=size(v,p+24)
    if h==4: f[24:27]=(do+len(n)).to_bytes(3,'little')
    else: struct.pack_into('<I',f,28,do+len(n))
    seal_file(f); assert p+len(f)<=len(v)
    r=v[:p]+bytes(f); r+=b'\xff'*(len(v)-len(r)); files(r)
    return d[:o]+r+d[o+len(v):]
def inner(x):
    p=0
    while p+4<=len(x):
        z,h=size(x,p); assert z>=4
        if x[p+3]==0x17: yield p,h,x[p+h:p+z]
        p=al(p+z,4)
def swap(x,p,h,v):
    z,_=size(x,p); end=al(p+z,4); assert not x[end:] or len(v)+h==z
    if h==4: c=(len(v)+4).to_bytes(3,'little')+b'\x17'
    else: c=b'\xff\xff\xff\x17'+struct.pack('<I',len(v)+8)
    return x[:p]+c+v+x[p+z:]
def sections(b):
    p=0; r=[]
    while p+4<=len(b):
        z,h=size(b,p); assert z>=4 and p+z<=len(b); r.append((b[p+3],bytes(b[p+h:p+z]))); p=al(p+z,4)
    return r
def open_sections(f):
    r=[]
    for t,c in sections(f[24:]):
        if t==2 and c[:16]==LZ: r+=sections(lzma.decompress(c[struct.unpack_from('<H',c,16)[0]-4:],lzma.FORMAT_ALONE))
        else: r.append((t,c))
    return r
def rebuild(f,efi=None,depex=None):
    ss=open_sections(f); b=b''; assert [t for t,_ in ss].count(0x10)==1
    if depex is not None and not any(t in(0x13,0x1c) for t,_ in ss): ss.insert(0,(0x13,b''))
    for t,c in ss:
        if t==0x10 and efi is not None: c=efi
        if t in(0x13,0x1c) and depex is not None: c=depex
        b+=b'\0'*(-len(b)%4)+section(t,c)
    n=bytearray(f[:24]+b); seal_file(n); return bytes(n)
def replace_file(v,guid,new):
    fs,end=files(v); i=[k for k,x in enumerate(fs) if str(x[2])==guid]; assert len(i)==1
    p,z,_,_=fs[i[0]]; hl=fs[0][0]; r=bytearray(v[:hl])
    for k,(a,b,_,_) in enumerate(fs):
        r+=b'\xff'*(al(len(r),8)-len(r)); r+=new if k==i[0] else v[a:a+b]
    if len(r)>len(v): v=grow(v,al(len(r)-len(v),0x10000))
    r[:hl]=v[:hl]; r+=b'\xff'*(len(v)-len(r)); files(bytes(r)); return bytes(r)
