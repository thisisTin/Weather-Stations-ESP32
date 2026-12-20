"""Create private MQTT credentials, locally only, with OpenSSL 3."""
from pathlib import Path
import os, re, secrets, subprocess
from ipaddress import IPv4Address
os.umask(0o077)
base = Path.home() / "Library/Application Support/VUTC-Weatherstation"
tls = base / 'tls'
tls.mkdir(mode=0o700, exist_ok=True)
header = Path(__file__).resolve().parents[1] / 'include/mqtt_identity.h'
broker = subprocess.check_output(['scutil','--get','LocalHostName'],text=True).strip()+'.local'
assert re.fullmatch(r'[A-Za-z0-9-]+\.local',broker)
ip = IPv4Address(subprocess.check_output(['ipconfig','getifaddr','en0'],text=True).strip())
def ssl(*args):
    subprocess.run(['/usr/local/opt/openssl/bin/openssl',*args],cwd=tls,check=True)
def key(name):
    ssl('genpkey','-algorithm','EC','-pkeyopt','ec_paramgen_curve:P-256','-out',name+'.key')
def issue(name,cn,usage):
    key(name)
    ssl('req','-new','-key',name+'.key','-subj','/CN='+cn,'-out',name+'.csr')
    ext='basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature\nextendedKeyUsage='+usage+'\n'
    if name=='broker':
        ext+='subjectAltName=DNS:'+broker+',IP:'+str(ip)+'\n'
    (tls/(name+'.ext')).write_text(ext)
    ssl('x509','-req','-in',name+'.csr','-CA','ca.pem','-CAkey','ca.key','-CAcreateserial',
        '-days','1095','-sha256','-extfile',name+'.ext','-out',name+'.pem')
if not (tls/'ca.key').exists():
    key('ca')
    ssl('req','-x509','-key','ca.key','-subj','/CN=VUTC Local MQTT CA','-days','3650','-sha256',
        '-addext','basicConstraints=critical,CA:TRUE','-addext','keyUsage=critical,keyCertSign,cRLSign','-out','ca.pem')
    issue('broker',broker,'serverAuth')
    issue('station','vutc-esp32s3','clientAuth')
ssl('verify','-CAfile','ca.pem','-verify_hostname',broker,'-purpose','sslserver','broker.pem')
ssl('verify','-CAfile','ca.pem','-purpose','sslclient','station.pem')
token=tls/'discovery.key'
if not token.exists():
    with token.open('x') as f:
        f.write(secrets.token_hex(24))
secret=token.read_text().strip()
if not re.fullmatch('[0-9a-f]{48}',secret):
    raise ValueError('Invalid broker discovery token')
with header.open('w') as out:
    out.write('#define BROKER_DISCOVERY_KEY "'+secret+'"\n')
    out.write('#pragma once\nstatic const char brokerName[]="'+broker+'";\n')
    for field,fn in [('mqttCA','ca.pem'),('mqttCert','station.pem'),('mqttKey','station.key')]:
        out.write('static const char '+field+'[]=R"PEM('+(tls/fn).read_text()+')PEM";\n')
(tls/'station.acl').write_text('user vutc-esp32s3\ntopic write vutc/weather/wind\ntopic write vutc/weather/status\n')
conf = f"""per_listener_settings true
persistence false
connection_messages false
log_type error
log_type warning
listener 1883 127.0.0.1
allow_anonymous true

listener 8883 {ip}
allow_anonymous false
cafile {tls}/ca.pem
certfile {tls}/broker.pem
keyfile {tls}/broker.key
tls_version tlsv1.2
require_certificate true
use_identity_as_username true
acl_file {tls}/station.acl
"""
target = base / 'direct.conf'
target.write_text(conf)
subprocess.run(['/usr/local/sbin/mosquitto','--test-config','-c',str(target)],check=True)
print('Prepared',broker,ip)
