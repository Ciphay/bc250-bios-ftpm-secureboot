import struct,uuid
X=uuid.UUID('a5c059a1-94e4-4aa7-87b5-ab155c2bf072').bytes_le; P7=uuid.UUID('4aafd29d-68df-49ee-8aa9-347d375665a7').bytes_le
OWN=uuid.UUID('6b0f7d52-93c1-4e0a-a7d4-2f5b8c3e9a71').bytes_le; MS=uuid.UUID('77fa9abd-0359-4d32-bd60-28f4e78f784b').bytes_le
def sig_list(der,owner): return X+struct.pack('<III',28+16+len(der),0,16+len(der))+owner+der
def key_file(certs,t=(2026,12,30)): return struct.pack('<HBBBBBBIhBB',*t,0,0,0,0,0,0,0,0)+struct.pack('<IHH',24,0x200,0xef1)+P7+b''.join(sig_list(open(f,'rb').read(),MS if m else OWN) for f,m in certs)
