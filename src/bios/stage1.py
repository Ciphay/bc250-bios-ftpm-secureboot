import struct,sys,os,hashlib
root=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
base=bytearray(open(root+'/build/base.rom','rb').read())
donor=open(root+'/build/donor.rom','rb').read()
D=0x8e0000; NV=0x9e0000; TA=0xa00000
def fletch(b):
    c0=c1=0xffff
    w=struct.unpack(f'<{len(b)//2}H',b)
    for i in range(0,len(w),359):
        for x in w[i:i+359]: c0+=x; c1+=c0
        c0=(c0&0xffff)+(c0>>16); c1=(c1&0xffff)+(c1>>16)
    c0=(c0&0xffff)+(c0>>16); c1=(c1&0xffff)+(c1>>16)
    return (c1<<16)|c0
def entries(d):
    for i in range(struct.unpack_from('<I',d,D+8)[0]):
        yield struct.unpack_from('<BBHIQ',d,D+16+i*16)
ta=[(s,a&0xffffff) for t,_,_,s,a in entries(donor) if t==0x0c]
assert len(ta)==1
size,addr=ta[0]; blob=donor[addr:addr+size]
assert set(base[NV:TA+size])=={255}, 'target area is not free'
assert not any(t in (4,0x0c) for t,*_ in entries(base))
new=bytearray(base)
new[TA:TA+size]=blob
n=struct.unpack_from('<I',new,D+8)[0]
for t,sz,a in ((0x04,0x20000,NV),(0x0c,size,TA)):
    assert set(new[D+16+n*16:D+32+n*16])=={255}
    struct.pack_into('<BBHIQ',new,D+16+n*16,t,0,0,sz,0xff000000+a); n+=1
struct.pack_into('<I',new,D+8,n)
struct.pack_into('<I',new,D+4,fletch(bytes(new[D+8:D+16+n*16])))
assert len(new)==len(base)
open(root+'/build/stage1.rom','wb').write(new)
diff=[i for i in range(0,len(base),4096) if base[i:i+4096]!=new[i:i+4096]]
print('entries',n,'checksum',hex(struct.unpack_from('<I',new,D+4)[0]))
print('4K sectors changed',len(diff),[hex(x) for x in diff[:3]],'...',hex(diff[-1]))
assert diff[0]==D and all(TA<=x<TA+size for x in diff[1:])
assert new[D+0x400:D+0x1000]==base[D+0x400:D+0x1000], 'bootloader changed'
