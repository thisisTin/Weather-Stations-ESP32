# Nhận số đo gió qua MQTT trên Mac

ESP32 gửi trực tiếp qua MQTT với xác thực bằng chứng chỉ hai chiều đến cổng 8883 của máy Mac chạy Mosquitto. [Trang web](http://weatherstation.local/) và [API](http://weatherstation.local/api/wind) chạy độc lập. Không cần mở trang hoặc chạy bộ chuyển HTTP để nhận dữ liệu.

## Xem số đo

- Bấm đúp `Wind.command` để xem liên tục trong Terminal. Dừng xem bằng Ctrl+C.
- Trong MQTT Explorer, chọn **VUTC Weatherstation** và nhấn **Connect**. Nếu cần tạo lại, dùng MQTT TCP, host `127.0.0.1`, port `1883`, tắt TLS, không nhập tài khoản và đăng ký `vutc/weather/#`.
- Cổng 1883 chỉ dành cho ứng dụng trên Mac, có quyền đọc và gửi. Cổng 8883 gắn với địa chỉ Wi-Fi của Mac, yêu cầu chứng chỉ của trạm và chỉ cho phép trạm ghi hai chủ đề bên dưới.

```sh
/usr/local/bin/mosquitto_sub -h 127.0.0.1 -p 1883 -t 'vutc/weather/#' -v
```

## Nội dung

`vutc/weather/wind` chứa một bản tin JSON mỗi lần đọc. Bản tin không được lưu lại ở broker. Đây là ảnh chụp hai giá trị gần nhất, hai UART đọc lệch nhau khoảng 500 ms.

| Trường | Ý nghĩa |
|---|---|
| ts | Giờ UTC của ESP32 khi gửi, null khi chưa đồng bộ NTP |
| source | esp32-s3 |
| uptime_ms | Số mili giây kể từ khi khởi động, quay vòng sau khoảng 49,7 ngày |
| speed_ms | Tốc độ nhóm 1 theo m/s |
| direction_deg | Hướng gió nhóm 2 theo độ |
| beaufort | Cấp 0–12 quy đổi từ tốc độ tức thời |
| status | online = đủ hai kênh, partial = một kênh, no_data = thiếu cả hai |

Số đo thiếu, quá hạn từ 2,5 giây hoặc ngoài dải có giá trị `null`. Giá trị 0 hợp lệ. Chủ đề `vutc/weather/status` lưu trạng thái gần nhất, có thông báo mất kết nối nếu ESP32 mất kết nối đột ngột (offline). Khi sử dụng số đo, kiểm tra cả tuổi bản tin và trạng thái. Không dùng lại dữ liệu cũ khi luồng dừng.

## Vận hành

Mosquitto tự chạy khi đăng nhập Mac. Giữ Mac thức và trên cùng mạng với ESP32. Nếu Mac ngủ, trạm vẫn đo nhưng không gửi bù. Xem trạng thái MQTT cuối trang web hoặc trường `mqtt` trong API. Kiểm tra trạng thái và độ mới của bản tin trước khi dùng dữ liệu.

Cấu hình và nhật ký nằm trong `~/Library/Application Support/VUTC-Weatherstation/`. Chứng chỉ trạm và broker có hạn 1.095 ngày từ khi tạo. Không chia sẻ thư mục tls, tệp `include/mqtt_identity.h` hoặc firmware. Không chạy lại bộ chuyển cũ trong `legacy/`.

Cứ 15 giây, `broker.py` kiểm tra IP Wi-Fi của Mac trên `en0`. Nếu IP thay đổi, Mac tìm `weatherstation.local` trong cùng mạng và xác minh trạm qua HTTPS bằng `weatherstation-dev.crt`. Sau khi xác minh, Mosquitto tự khởi động lại với IP mới. Trong lúc chờ, chỉ có cổng nội bộ 1883. Ứng dụng đọc số đo cần tự kết nối lại và đăng ký lại hai chủ đề khi broker khởi động lại.

Ở khu B, ESP32 có thể không tìm thấy tên Mac dù Mac tìm thấy trạm. Dịch vụ trên Mac báo địa chỉ qua HTTPS đến `/broker` trên trạm. Trạm xác thực bằng khóa riêng cho chức năng này, chỉ nhận IP của kết nối trong mạng nội bộ và vẫn kiểm tra chứng chỉ MQTT theo tên máy. Số đo đi trực tiếp qua MQTT. Sau khi khởi động, trạm có thể cần khoảng một phút để nhận IP của broker và kết nối lại.

Nếu cài trạm mới, tạo chứng chỉ web trước khi chạy `python3 mqtt/setup.py`, sau đó biên dịch và nạp bo theo [hướng dẫn cài đặt](../docs/MAINTENANCE.md). Nếu chỉ viết phần mềm nhận dữ liệu, bỏ qua bước này. Tệp `tls/discovery.key` và `include/mqtt_identity.h` chỉ lưu cục bộ. Nếu tạo lại khóa, cần biên dịch và nạp lại firmware.

Nếu Mac không tìm thấy trạm theo tên `.local`, chứng chỉ web đã thay đổi, hoặc cần cài lại dịch vụ trên mạng tin cậy, chạy lệnh sau trong thư mục dự án. Lệnh đặt IP Wi-Fi hiện tại làm địa chỉ ban đầu. Giữ nguyên tên máy để chứng chỉ MQTT khớp với tên trong firmware.

```sh
python3 mqtt/setup.py
```

Để dừng broker, dùng `launchctl bootout "gui/$(id -u)/local.vutc.weather.broker"`. Để bật lại, dùng lệnh cài trên.
