"""Read optional diagnostics from this ESP32-S3 when it is powered ONLY via USB."""
import time
import serial
from serial.tools.list_ports import comports
def board():
    ports = [p.device for p in comports() if (p.vid,p.pid,p.serial_number)==(0x303a,0x1001,"84:C7:BB:7B:3B:A0")]
    if len(ports)!=1:
        raise SystemExit("Chưa tìm thấy bo ESP32-S3 của trạm qua USB JTAG.")
    return ports[0]
if __name__ == "__main__":
    with serial.Serial(board(),115200,timeout=1) as ser:
        deadline = time.monotonic()+36  # Allow a full cycle of three Wi-Fi attempts.
        while time.monotonic()<deadline:
            line = ser.readline().decode('utf-8','replace').strip()
            if line.startswith('Weatherstation'):
                print(line,flush=True)
                if 'WiFi=3 ' in line and 'IP=0.0.0.0' not in line:
                    break
        else:
            raise SystemExit("Chưa nhận được IP từ bo qua USB.")
