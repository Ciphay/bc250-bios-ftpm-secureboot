import sys,struct,re,uuid,json
R=sys.argv[1]+'/'; sys.path.insert(0,R+'bios'); import volume as V
GATE=uuid.UUID('6d1f3a52-8c47-4e0b-9b36-bc250f7a0001').bytes_le
PEI=['TcgPlatformSetupPeiPolicy','AmiPspFtpmPei','AmdPspFtpmPei','TrEEPei','AmiTpm20PlatformPei']
DXE=['TcgPlatformSetupPolicy','AmiPspFtpmDxe','AmdPspFtpmDxe','Tcg2Dxe','Tpm20PlatformDxe']
N={194:102,261:314,363:312}
i4=lambda x:struct.pack('<I',x)
def sections(f):
    o=24; r=[]
    while o+4<=len(f):
        s,h=V.size(f,o)
        if s<h: break
        r.append((f[o+3],f[o:o+h],f[o+h:o+s])); o+=(s+3)&~3
    return r
def patch_code(c,te,log):
    c=bytearray(c)
    def swap(pad,fn):
        for m in list(re.finditer(pad,bytes(c),re.S)):
            n=fn(m)
            if n is not None: assert len(n)==len(m[0]); c[m.start():m.end()]=n; log.append((hex(m.start()),m[0].hex(),n.hex()))
    if te:
        def f(m):
            t=struct.unpack('<I',m[1])[0]
            if t==195: return m[0][:5]+{0x18:b'\xb0\x01\x90',0x50:b'\x31\xc0\x90'}[m[2][2]]
            if t in N: return b'\x68'+i4(N[t])+m[2]
        swap(rb'\x68(....)(\xff\x50[\x18\x50])',f)
    else:
        def f(m):
            t=struct.unpack('<I',m[1])[0]
            if t==195: assert m[2]==b'\xff\x50\x30'; return m[0][:5]+b'\xb0\x01\x90'
            if t in N: return b'\xb9'+i4(N[t])+m[2]
        swap(rb'\xb9(....)(\xff\x50[\x20\x30])',f)
        swap(rb'\xbf\x04\x01\0\0(\x48\x8b\xcf\xff\x50\x20)',lambda m:b'\xbf'+i4(337)+m[1])
        swap(rb'\xba\x0a\0\0\0(\x4c\x8d\x4c\x24.)\x44\x8d\x42\xfe',lambda m:b'\xba\0\0\0\0'+m[1]+b'\x44\x8d\x42\x08')
        if b'TPM2\x34\0\0\0\x03' in c:
            swap(rb'\xb9\x70\x01\0\0\xff\x50\x28(\x48\x8d\x0d....\x8d\x7e\x05\x48\x3b\xc8)\x74',lambda m:m[0][:5]+b'\x0f\x1f\0'+m[1]+b'\xeb')
            swap(rb'(TPM2\x34\0\0\0\x03\0)\0\0\0\0\0\0',lambda m:m[1]+b'ALASKA')
    swap(rb'[\x68\xb9]\x00\x0e\x27\x07',lambda m:m[0][:1]+i4(10000000))
    a,b='Setup\0'.encode('utf-16le'),'TpmBc\0'.encode('utf-16le')
    p=c.find(a)
    while p>=0:
        if c[p-1]==0 and 32<c[p-2]<127: log.append(('kept',hex(p)))
        else: c[p:p+12]=b; log.append(('name',hex(p)))
        p=c.find(a,p+2)
    return bytes(c)
def add_dependency(d):
    assert d[-1]==8; return b'\x02'+GATE+d[:-1]+b'\x03\x08'
def rebuild(f,ss):
    b=b''
    for t,h,d in ss: b+=b'\0'*(-len(b)%4)+V.section(t,d)
    n=bytearray(f[:24]+b); V.seal_file(n); return bytes(n)
def find_modules():
    d=open(R+'build/donor.rom','rb').read(); r={}
    (_,_,v),=V.inner(V.open_volume(d,0xae0000)[5])
    for v in(v,d[0xe02000:0x1000000]):
        for p,z,g,t in V.files(v)[0]:
            f=v[p:p+z]
            if t not in(6,7): continue
            for y,h,c in sections(f):
                if y==0x15: r[c.decode('utf-16le').strip('\0')]=(f,p,t)
    return r
if __name__=='__main__':
    X=find_modules(); rel={}
    for n in PEI+DXE:
        f,p,t=X[n]; log=[]; ss=[]; ds=0
        for y,h,c in sections(f):
            if y in(0x10,0x12): c=patch_code(c,y==0x12,log)
            if y in(0x13,0x1b): c=add_dependency(c); ds+=1
            ss.append((y,h,c))
        assert ds==1,n
        if n in PEI:
            k=f.find([c for y,h,c in sections(f) if y==0x12][0]); c=[c for y,h,c in sections(f) if y==0x12][0]; st=struct.unpack_from('<H',c,6)[0]; ib=struct.unpack_from('<Q',c,16)[0]
            log.append(('TE address',hex(0x9e02000+p+k),'base+stripped-40',hex(ib+st-40),'mod64',(0x9e02000+p+k)%64,[hex(y) for y,_,_ in ss]))
        g=rebuild(f,ss); open(R+'tcg/parts/'+n+'.ffs','wb').write(g); print(n,len(f),'->',len(g)); [print('    ',l) for l in log]
