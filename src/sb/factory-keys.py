import sys,struct,uuid,os,subprocess,tempfile
sys.path.insert(0,'sb'); import keys as C
d='sb/keys-factory/'; ms='sb/ms/Microsoft-'; C.OWN=uuid.UUID('6d1f3a52-8c47-4e0b-9b36-bc250f7a0030').bytes_le
if not os.path.exists(d+'PK.der'):
    with tempfile.TemporaryDirectory(dir='/dev/shm') as t: subprocess.run(['openssl','req','-new','-x509','-newkey','rsa:2048','-sha256','-nodes','-days','7300','-subj','/CN=BC-250 Platform Key/','-keyout',t+'/k','-outform','DER','-out',d+'PK.der'],check=True,capture_output=True)
L={'PK':[(d+'PK.der',0)],'KEK':[(ms+'Corporation-KEK-2K-CA-2023.der',1),(ms+'Corporation-KEK-CA-2011.der',1)],
'db':[('sb/ms/Windows-UEFI-CA-2023.der',1),(ms+'UEFI-CA-2023.der',1),(ms+'Option-ROM-UEFI-CA-2023.der',1),(ms+'Windows-Production-PCA-2011.der',1),(ms+'Corporation-UEFI-CA-2011.der',1)]}
for n,c in L.items():
    b=C.key_file(c); open(d+n+'.bin','wb').write(b); print(n,len(b),'bytes',len(c),'certificates')
b=open('sb/keys-4700s/dbx.bin','rb').read(); open(d+'dbx.bin','wb').write(b); print('dbx',len(b))
