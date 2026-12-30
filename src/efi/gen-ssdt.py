import struct, sys

def pkg(op, body):
    n = len(body)
    if n + 1 < 0x40:
        return op + bytes([n + 1]) + body
    n += 2
    assert n < 0x1000
    return op + bytes([0x40 | (n & 15), n >> 4]) + body

def buf(b):
    return pkg(b'\x11', b'\x0a' + bytes([len(b)]) + b)

def name(n, v):
    return b'\x08' + n + v

guid = struct.pack('<IHH', 0x6bbf6cab, 0x5463, 0x4714) + bytes.fromhex('b7cdf0203c0368d4')
crs = b'\x86\x09\x00\x01' + b'BASE' + struct.pack('<I', 0x40) + b'\x79\x00'
eq = lambda a, b: b'\x93' + a + b
ret = lambda v: b'\xa4' + v
arg0, arg2, zero, one = b'\x68', b'\x6a', b'\x00', b'\x01'
BEGN, L0 = b'BEGN', b'\x60'
region = b'\x5b\x80' + b'REGS' + b'\x00' + b'\x0cINIC' + b'\x0a\x04' + pkg(b'\x5b\x81', b'REGS' + b'\x03' + BEGN + b'\x20')
wait = b'\x70' + zero + L0 + pkg(b'\xa2', b'\x90' + BEGN + b'\x95' + L0 + b'\x0b' + struct.pack('<H', 2000) + b'\x5b\x22\x0a\x05' + b'\x75' + L0)
start = pkg(b'\xa0', eq(arg0, buf(guid)) + pkg(b'\xa0', eq(arg2, zero) + ret(buf(b'\x03'))) + wait + ret(zero))
dsm = pkg(b'\x14', b'_DSM' + b'\x0c' + start + ret(buf(b'\x00')))
dev = pkg(b'\x5b\x82', b'FTPM' + name(b'_HID', b'\x0dMSFT0101\x00') + name(b'_CRS', buf(crs)) + region + dsm)
body = pkg(b'\x10', b'\\_SB_' + dev)
t = struct.pack('<4sIBB6s8sI4sI', b'SSDT', 36 + len(body), 2, 0, b'BC250 ', b'FTPMDEV ', 2, b'BCFT', 1) + body
if len(sys.argv) > 1:
    a = bytearray(t.replace(b'BASE', struct.pack('<I', 0xfdd10500)).replace(b'INIC', struct.pack('<I', 0xfdd1051c)).replace(b'FTPM\x08', b'FTP2\x08'))
    a[9] = -sum(a) & 255
    open(sys.argv[1], 'wb').write(a)
print('#define SSDT_BASE %d' % t.index(b'BASE'))
print('#define SSDT_START %d' % t.index(b'INIC'))
print('static UINT8 ssdt[] = {%s};' % ','.join(map(str, t)))
