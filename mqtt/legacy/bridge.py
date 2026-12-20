"""Forward the ESP32's fixed two-port snapshot to a Mac-local MQTT broker."""
from bisect import bisect_right
from datetime import datetime, timezone
import http.client
import json
import socket
import time

import paho.mqtt.client as mqtt

HOST = "weatherstation.local"
TOPIC = "vutc/weather"
LIMITS = (3, 16, 34, 55, 80, 108, 139, 172, 208, 245, 285, 327)


def read_station(ip):
    conn = http.client.HTTPConnection(ip, timeout=2)
    try:
        conn.request("GET", "/api/wind", headers={"Cache-Control": "no-cache"})
        response = conn.getresponse()
        if response.status != 200:
            raise ValueError("HTTP error")
        return json.loads(response.read(4096))
    finally:
        conn.close()


def raw(port, maximum):
    if not isinstance(port, dict) or port.get("status") != "ok":
        return None
    age, value = port.get("age"), port.get("value")
    if type(age) is int and 0 <= age < 2500 and type(value) is int and 0 <= value <= maximum:
        return value
    return None


def snapshot(data):
    ports = data.get("ports") if isinstance(data, dict) else None
    speed = angle = None
    state = "offline"
    if isinstance(ports, list) and len(ports) == 2:
        speed, angle = raw(ports[0], 450), raw(ports[1], 360)
        state = "online" if None not in (speed, angle) else "partial" if (speed, angle) != (None, None) else "no_data"
    return dict(ts=datetime.now(timezone.utc).isoformat(timespec="milliseconds"),
                status=state, speed_ms=None if speed is None else speed / 10,
                direction_deg=angle, beaufort=None if speed is None else bisect_right(LIMITS, speed))


def main():
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="vutc-weather-bridge")
    client.will_set(TOPIC + "/status", "offline", qos=1, retain=True)
    client.reconnect_delay_set(1, 10)
    client.connect_async("127.0.0.1", 1883, keepalive=15)
    client.loop_start()
    ip = None
    previous = None
    while True:
        start = time.monotonic()
        if client.is_connected():
            try:
                # Re-resolve IPv4 on failure, avoiding an IPv6 mDNS timeout every cycle.
                ip = ip or socket.gethostbyname(HOST)
                data = read_station(ip)
            except (OSError, http.client.HTTPException, ValueError):
                data = None
                ip = None
            message = snapshot(data)
            status = message["status"]
            if status == "offline":
                ip = None
            if status != previous:
                print(message["ts"], status, flush=True)
                previous = status
            # Never replay stale measurements to a new subscriber.
            client.publish(TOPIC + "/status", status, retain=True)
            client.publish(TOPIC + "/wind", json.dumps(message, separators=(",", ":")))
        time.sleep(max(0.25, 1 - (time.monotonic() - start)))


if __name__ == "__main__":
    main()
