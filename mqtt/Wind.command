#!/bin/zsh
printf '\033]0;VUTC · MQTT · Trạm gió\007'
echo 'Trạm gió VUTC   |   127.0.0.1:1883   |   vutc/weather/wind'
echo 'speed_ms = m/s  ·  direction_deg = độ  ·  beaufort = cấp gió  ·  ts = UTC'
echo 'Ctrl+C để dừng xem. Trạm và MQTT vẫn chạy.'
exec /usr/local/bin/mosquitto_sub -h 127.0.0.1 -p 1883 -t vutc/weather/wind
