"""Install only the direct broker using the current Wi-Fi address and existing identity."""
import os
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys

root = Path(__file__).resolve().parent
base = Path.home() / 'Library/Application Support/VUTC-Weatherstation'
agent = Path.home() / 'Library/LaunchAgents/local.vutc.weather.broker.plist'
domain = f'gui/{os.getuid()}'
label = 'local.vutc.weather.broker'
subprocess.run([sys.executable, str(root/'provision.py')],check=True)
config = base/'mosquitto.conf'
shutil.copy2(base/'direct.conf',config)
service = dict(Label=label, ProgramArguments=['/usr/local/sbin/mosquitto','-c',str(config)],
               KeepAlive=True, RunAtLoad=True, ThrottleInterval=10,
               StandardErrorPath=str(base/'broker.log'))
agent.parent.mkdir(parents=True,exist_ok=True)
agent.write_bytes(plistlib.dumps(service))
if subprocess.run(['launchctl','print',domain+'/'+label],capture_output=True).returncode==0:
    subprocess.run(['launchctl','kickstart','-k',domain+'/'+label],check=True)
else:
    subprocess.run(['launchctl','bootstrap',domain,str(agent)],check=True)
