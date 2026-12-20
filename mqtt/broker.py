"""Run one Mosquitto instance. Rebind only the TLS listener after Wi-Fi changes."""
import ipaddress
import http.client
import time
import os
from pathlib import Path
import re
import signal
import socket
import ssl
import subprocess
import tempfile
import threading

BASE = Path.home() / 'Library/Application Support/VUTC-Weatherstation'
BROKER = '/usr/local/sbin/mosquitto'
CONFIG = BASE / 'mosquitto.conf'
HOST = 'weatherstation.local'
STOP = threading.Event()
INTERVAL = 15


def wifi():
    def read(option, *args):
        return subprocess.check_output(['/usr/sbin/ipconfig', option, 'en0', *args],
                                       text=True, stderr=subprocess.DEVNULL).strip()
    try:
        return ipaddress.IPv4Interface(read('getifaddr') + '/' + read('getoption', 'subnet_mask'))
    except (ValueError, subprocess.CalledProcessError):
        return None


def station_present(interface, announce=False):
    """Only accept an address change on the same LAN as our HTTPS station."""
    try:
        context = ssl.create_default_context(cafile=str(BASE / 'weatherstation-dev.crt'))
        for info in socket.getaddrinfo(HOST, 443, socket.AF_INET, socket.SOCK_STREAM):
            address = info[4]
            if ipaddress.IPv4Address(address[0]) not in interface.network:
                continue
            with socket.create_connection(address, 4, (str(interface.ip), 0)) as sock:
                with context.wrap_socket(sock, server_hostname=HOST) as tls:
                    if announce:
                        token = (BASE/'tls/discovery.key').read_text().strip()
                        request = (f'POST /broker HTTP/1.1\r\nHost: {HOST}\r\n'
                                   f'Authorization: Bearer {token}\r\nContent-Length: 0\r\n'
                                   'Connection: close\r\n\r\n')
                        tls.sendall(request.encode('ascii'))
                        with http.client.HTTPResponse(tls) as response:
                            response.begin()
                            return response.status == 200 and response.read(32) == b'connected'
                    return True
    except (OSError, ssl.CertificateError, http.client.HTTPException):
        pass
    return False


def render(template, address):
    local, marker, tls = template.partition('listener 8883 ')
    if not marker or 'listener 1883 127.0.0.1\n' not in local:
        raise ValueError('Unexpected broker configuration')
    if address is None:
        return local
    return local + marker + str(ipaddress.IPv4Address(address)) + '\n' + tls.split('\n', 1)[1]


def install(content):
    with tempfile.NamedTemporaryFile(mode='w', dir=BASE, delete=False) as f:
        f.write(content)
    try:
        subprocess.run([BROKER, '--test-config', '-c', f.name], check=True)
        os.replace(f.name, CONFIG)
    finally:
        Path(f.name).unlink(missing_ok=True)


def run():
    template = (BASE / 'direct.conf').read_text()
    approved = ipaddress.IPv4Address(re.search(r'^listener 8883 (\S+)$', template, re.M)[1])
    process = None
    next_announcement = 0
    try:
        while not STOP.is_set():
            interface = wifi()
            if interface and interface.ip != approved and station_present(interface):
                approved = interface.ip
            address = approved if interface and interface.ip == approved else None
            content = render(template, address)
            changed = not CONFIG.exists() or CONFIG.read_text() != content
            if changed:
                install(content)
            if process is not None and process.poll() is not None:
                raise SystemExit(process.returncode or 1)
            if changed and process is not None:
                process.terminate()
                process.wait(timeout=6)
                process = None
            if process is None and not STOP.is_set():
                print('Broker Wi-Fi:', address or 'local only', flush=True)
                process = subprocess.Popen([BROKER, '-c', str(CONFIG)])
                next_announcement = 0
            if address and time.monotonic() >= next_announcement:
                # Re-announce after an ESP restart even when the Mac IP is unchanged.
                connected = station_present(interface, announce=True)
                next_announcement = time.monotonic() + (45 if connected else 10)
            STOP.wait(INTERVAL)
    finally:
        if process is not None and process.poll() is None:
            process.terminate()
            process.wait(timeout=6)


if __name__ == '__main__':
    signal.signal(signal.SIGTERM, lambda *_: STOP.set())
    signal.signal(signal.SIGINT, lambda *_: STOP.set())
    run()
