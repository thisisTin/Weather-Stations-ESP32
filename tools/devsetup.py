import hashlib, os, secrets, getpass, subprocess, tempfile
from pathlib import Path
base=Path(__file__).resolve().parents[1]
target=base/'include/dev_identity.h'
os.umask(0o077)
if target.exists(): raise SystemExit("Already provisioned")
secret=getpass.getpass('Developer password: ').encode()
assert 8<=len(secret)<=64
salt=secrets.token_bytes(16)
iterations=30000
digest=hashlib.pbkdf2_hmac("sha256",secret,salt,iterations)
def bytearray_decl(name,data):
    return 'static const unsigned char '+name+'[]={'+','.join(map(str,data))+'};\n'
with tempfile.TemporaryDirectory() as folder:
    key=Path(folder)/'key.pem'
    cert=base/'weatherstation-dev.crt'
    subprocess.run(['/usr/local/opt/openssl/bin/openssl','req','-new','-x509','-nodes','-newkey','ec','-pkeyopt','ec_paramgen_curve:P-256','-keyout',key,'-out',cert,'-days','365','-sha256','-subj','/CN=weatherstation.local','-addext','subjectAltName=DNS:weatherstation.local,IP:192.168.1.224','-addext','basicConstraints=critical,CA:FALSE','-addext','keyUsage=critical,digitalSignature','-addext','extendedKeyUsage=serverAuth'],check=True)
    with target.open('x') as h:
        h.write('#pragma once\n'+bytearray_decl('devSalt',salt)+bytearray_decl('devVerifier',digest))
        h.write('static constexpr int devRounds='+str(iterations)+';\n')
        for name,source in [('devCert',cert),('devKey',key)]:
            h.write('static const char '+name+'[]=R"PEM('+source.read_text()+')PEM";\n')
