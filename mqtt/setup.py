"""Install only the direct broker using the current Wi-Fi address and existing identity."""
import os
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys
import time

root = Path(__file__).resolve().parent
base = Path.home() / 'Library/Application Support/VUTC-Weatherstation'
agent = Path.home() / 'Library/LaunchAgents/local.vutc.weather.broker.plist'
domain = f'gui/{os.getuid()}'
label = 'local.vutc.weather.broker'
subprocess.run([sys.executable, str(root/'provision.py')],check=True)
monitor = base/'broker.py'
certificate = root.parent/'weatherstation-dev.crt'
shutil.copy2(root/'broker.py', monitor)
if certificate.exists():
    shutil.copy2(certificate, base/certificate.name)
service = dict(Label=label, ProgramArguments=[sys.executable, '-I', '-B', str(monitor)],
               KeepAlive=True, RunAtLoad=True, ThrottleInterval=10,
               StandardOutPath=str(base/'broker.log'),
               StandardErrorPath=str(base/'broker.log'))
agent.parent.mkdir(parents=True,exist_ok=True)
new_plist = plistlib.dumps(service)
old_plist = agent.read_bytes() if agent.exists() else None
loaded = subprocess.run(['launchctl','print',domain+'/'+label],capture_output=True).returncode==0
if loaded and old_plist==new_plist:
    subprocess.run(['launchctl','kickstart','-k',domain+'/'+label],check=True)
    sys.exit(0)
if loaded:
    subprocess.run(['launchctl','bootout',domain+'/'+label],check=True)
    for _ in range(30):
        if subprocess.run(['launchctl','print',domain+'/'+label],capture_output=True).returncode:
            break
        time.sleep(0.2)
try:
    agent.write_bytes(new_plist)
    subprocess.run(['launchctl','bootstrap',domain,str(agent)],check=True)
except Exception:
    if old_plist:
        agent.write_bytes(old_plist)
        if loaded:
            subprocess.run(['launchctl','bootstrap',domain,str(agent)],check=True)
    raise
