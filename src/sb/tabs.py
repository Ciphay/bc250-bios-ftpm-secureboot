import sys
G=bytes.fromhex('4a10597b0dc0584187fff04d6396a915')
def tabs(b):
    b=bytearray(b); i=b.find(G)
    l=[int.from_bytes(b[i+32*k+16:i+32*k+18],'little') if b[i+32*k:i+32*k+16]==G else 0 for k in range(6)]
    assert l==[0x28e8,0x2712,0x2713,0x2715,0x28e9,0] and not any(b[i+160:i+192])
    b[i+160:i+178]=G+(0x2714).to_bytes(2,'little'); return bytes(b)
if __name__=='__main__': open(sys.argv[2],'wb').write(tabs(open(sys.argv[1],'rb').read()))
