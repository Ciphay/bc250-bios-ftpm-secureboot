import sys,struct,uuid
SCREEN_GUID=uuid.UUID('6d1f3a52-8c47-4e0b-9b36-bc250f7a002a'); DATA_GUID=uuid.UUID('6d1f3a52-8c47-4e0b-9b36-bc250f7a002b'); CLASS_GUID=uuid.UUID('93039971-8545-4b04-b45e-32eb8326040e')
texts=['English']
def t(s): texts.append(s); return len(texts)
H=lambda *a:struct.pack('<%dH'%len(a),*a)
def op(o,c,opens=0): return bytes([o,len(c)+2|opens<<7])+c
END=b'\x29\x02'; V=t(''); v={}
def title(s): return op(2,H(t(s) if s else V,V,)+b'\0',1)+END
def line(name,s,help_text=''): v[name]=t(' '); return op(3,H(t(s),t(help_text) if help_text else V,v[name]))
def choice(q,offset,s,help_text,ops):
    b=op(5,H(t(s),t(help_text),q,1,offset)+b'\x14\x10\0\1\0',1)
    for name,value,default in ops: b+=op(9,H(t(name))+bytes([0x30 if default else 0,0,value]))
    return b+END
def action(q,s,help_text): return op(0xf,H(t(s),t(help_text),q,0,0xffff)+b'\x14'+H(1))
name=t('AMD fTPM configuration'); help_text=t('AMD fTPM Settings'); v['found']=t(' ')
f=op(1,H(1,name),1)
f+=title('AMD fTPM Settings')+title('')+op(2,H(v['found'],V)+b'\0',1)+END
f+=line('vendor','Vendor')+line('version','Firmware Version')+line('active','Active PCR banks')+line('available','Available PCR banks')+title('')
f+=choice(0x100,0,'AMD fTPM switch','Enables or disables the TPM 2.0 inside the processor. When disabled, the operating system will not show a Security Device. Takes effect after restart.',[('AMD CPU fTPM',0,1),('AMD CPU fTPM Disabled',1,0)])
f+=choice(0x101,1,'Erase fTPM NV for factory reset','When New CPU is installed, Select "Enabled" to reset fTPM, if you have BitLocker or encryption-enabled system, the system will not boot without a recovery key. Select "Disabled" to keep previous fTPM record and continue system boot.',[('Disabled',0,0),('Enabled',1,1)])
f+=title('')+action(0x102,'TPM Clear','Clears the TPM now. All keys stored in the TPM will be lost, including access to data encrypted by these keys.')+END
body=b'\x0e\xa7'+SCREEN_GUID.bytes_le+H(name,help_text)+b'\1'+CLASS_GUID.bytes_le+op(0x5c,H(0,0))+op(0x5c,H(0,1))+op(0x24,DATA_GUID.bytes_le+H(1,2)+b'FtpmSetup\0')+f+END
pf=struct.pack('<I',len(body)+4|2<<24)+body; lg=b'en-US\0'; hz=46+len(lg)
sb=b''.join(b'\x14'+s.encode('utf-16le')+b'\0\0' for s in texts)+b'\0'
ps=struct.pack('<II',hz,hz)+b'\0'*32+H(1)+lg+sb; ps=struct.pack('<I',len(ps)+4|4<<24)+ps
blob=pf+ps+struct.pack('<I',4|0xdf<<24); blob=SCREEN_GUID.bytes_le+struct.pack('<I',len(blob)+20)+blob
open(sys.argv[1],'w').write('static UINT8 packages[] = {'+','.join(map(str,blob))+'};\n'+''.join(f'#define T_{k.upper()} {n}\n' for k,n in v.items()))
print('packages',len(blob),'texts',len(texts),v)
