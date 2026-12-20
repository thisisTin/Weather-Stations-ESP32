"""Per-user installation, without changing existing Homebrew services."""
from pathlib import Path
import os, plistlib, shutil, subprocess, sys

root = Path(__file__).resolve().parent
home = Path.home()
run = home / "Library/Application Support/VUTC-Weatherstation"
agents = home / "Library/LaunchAgents"
run.mkdir(parents=True, exist_ok=True)
agents.mkdir(parents=True, exist_ok=True)
for name in ["bridge.py", "mosquitto.conf"]:
    shutil.copy2(root/name, run/name)
domain = f"gui/{os.getuid()}"
jobs = {"broker": ["/usr/local/sbin/mosquitto", "-c", str(run/"mosquitto.conf")],
        "bridge": [sys.executable, "-u", str(run/"bridge.py")]}
for name, args in jobs.items():
    label = f"local.vutc.weather.{name}"
    path = agents / (label+".plist")
    if path.exists() and plistlib.loads(path.read_bytes()).get("Label") != label:
        raise RuntimeError(str(path))
    config = dict(Label=label, ProgramArguments=args, RunAtLoad=True, KeepAlive=True,
                  ThrottleInterval=10, StandardErrorPath=str(run/(name+".log")))
    if subprocess.run(["launchctl","print", f"{domain}/{label}"],capture_output=True).returncode == 0:
        subprocess.run(["launchctl", "bootout", f"{domain}/{label}"], check=True)
    path.write_bytes(plistlib.dumps(config))
    subprocess.run(["launchctl", "bootstrap", domain, str(path)],check=True)
    print("Started",label)
