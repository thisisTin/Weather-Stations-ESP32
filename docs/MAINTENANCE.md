# Trạm gió VUTC · ESP32-S3 N16R8

[Mở trang trạm gió](http://weatherstation.local/) trên cùng mạng Wi-Fi. Địa chỉ IP do DHCP cấp có thể thay đổi khi chuyển khu. Ưu tiên dùng tên `weatherstation.local`. Trang được lưu trong firmware, chạy trên ESP32 và không cần có máy tính cắm USB. Web và [API chỉ đọc](http://weatherstation.local/api/wind) chạy HTTP nội bộ, không có mật khẩu truy cập. Không mở cổng ra Internet.

**Sân thực hành điều khiển phương tiện bay không người lái VUTC**

ESP32 gửi dữ liệu trực tiếp tới Mosquitto qua MQTT có mã hóa. Xem [cấu hình và cách nhận](../mqtt/README.md). Không đưa `include/mqtt_identity.h` vào kho mã nguồn. Khi cần tạo lại tệp này trên Mac đang giữ chứng chỉ, chạy `python3 mqtt/provision.py` trước khi biên dịch.

## Chuẩn bị khi lấy mã về máy mới

Nếu chỉ nhận số đo, xem [README](../README.md). Các bước sau dành cho việc biên dịch firmware trên máy mới.

1. Cài PlatformIO Core và Python 3. Các công cụ cấp chứng chỉ đang dùng OpenSSL và Mosquitto từ Homebrew tại `/usr/local` trên Mac Intel. Kiểm tra đường dẫn và giao diện Wi-Fi `en0` nếu đổi máy.
2. Chạy `cp include/secrets.example.h include/secrets.h` và điền Wi-Fi vào bản sao. Đặt các tên mạng 2,4 GHz trong `WIFI_SSIDS` theo thứ tự muốn thử, dùng chung `WIFI_PASS`. Bo thử từng mạng trong 10 giây, giữ mạng đã kết nối và thử lại mạng đó trước khi chuyển mạng nếu mất kết nối. Dùng `tools/usb_status.py` để xem tên mạng và IP thực tế qua USB.
3. Chạy `python3 tools/devsetup.py` một lần để đặt mật khẩu Developer và tạo `include/dev_identity.h` cùng chứng chỉ web `weatherstation-dev.crt`. Giữ các tệp nhận dạng trên máy, không đưa vào Git.
4. Trên máy chạy broker, chạy `python3 mqtt/setup.py` sau khi có chứng chỉ web. Lệnh tạo `include/mqtt_identity.h`, cài dịch vụ và sao chép chứng chỉ để Mac xác minh trạm. Nếu chỉ cần biên dịch thử trên máy mới, `python3 mqtt/provision.py` tạo bộ nhận dạng riêng. Khi triển khai, phải dùng firmware khớp với broker thực tế.
5. Biên dịch theo mục Dự án và công cụ bên dưới. Chỉ nạp khi cần thay đổi firmware trên bo.

## Web và khu vực Developer

Trang chính dùng HTTP. API công khai chỉ trả `ip`, `rssi`, `uptime`, `mqtt` và hai trường `ports[i].value`. Giá trị tốc độ theo 0,1 m/s, hướng theo độ. Trạng thái và khung Modbus chỉ có trên API riêng sau đăng nhập.

Nút **Developer** mở [trang kỹ thuật HTTPS](https://weatherstation.local/dev). Tệp `weatherstation-dev.crt` là chứng chỉ công khai tự ký của trạm. Xác minh đúng chứng chỉ trước khi nhập mật khẩu. Không chia sẻ `include/dev_identity.h` vì tệp này chứa khóa riêng và dữ liệu xác minh mật khẩu. Phiên chỉ ở trong bộ nhớ, hết hạn sau 15 phút hoặc khi bấm **Lock**. Sau 5 lần sai liên tiếp, trạm tạm dừng đăng nhập trong 60 giây. Tệp chứng chỉ có hiệu lực 365 ngày.

**Connection history** cho biết số lần mất Wi-Fi và MQTT từ khi khởi động. **Last reason code** là mã ngắt Wi-Fi gần nhất của Espressif. Khi lỗi web xảy ra, so sánh thời gian hoạt động và các bộ đếm với trạng thái từng UART. Trình duyệt báo đang thử lại sau một lần thất bại, sau hai lần liên tục mới báo mất kết nối. Lúc thiếu bản tin, trang bỏ số đo cũ.

Màn hình chính hiển thị riêng trạng thái UART1 và UART2 dựa trên phản hồi hợp lệ gần nhất. Mũi tên chỉ chiều gió thổi tới. Số độ và dòng “Gió từ” chỉ hướng gió đến. Khi tốc độ bằng 0, màn hình ẩn mũi tên và chỉ hiển thị góc cánh đo. Dùng nút **Toàn màn hình** trên TV hoặc PC nếu trình duyệt hỗ trợ.

## Kiểm tra hai cảm biến

1. Rút USB khỏi ESP32 và tháo bộ USB–RS485. Ngắt nguồn trước khi đổi dây. Dùng nguồn 5 V đã đo từ buck cho chân 5V của bo khi chạy độc lập. Tuyệt đối không đưa 24 V vào bo hoặc module TTL. Không dùng đồng thời USB và nguồn ngoài cho bo.
2. Đấu theo bảng dưới. Chân DE và /RE của từng module nối chung với GPIO tương ứng. Bật nguồn ngoài, mở trang và kiểm tra từng nhóm. Mọi trình duyệt đều dùng cùng thứ tự cố định, kể cả khi chỉ một cảm biến phản hồi.
3. Đăng nhập **Developer** và xem **RS485 connections & Modbus RTU diagnostics** để đối chiếu RX, bộ đếm hợp lệ và CRC. Dấu gạch ngang báo thiếu dữ liệu hoặc giá trị ngoài dải. 0° là hướng Bắc, 0,0 m/s là một số đo hợp lệ.

| Nhóm | Cảm biến | ESP TX → DI | ESP RX ← RO | DE + /RE |
|---|---|---:|---:|---:|
| 1 · UART1 | RK100-02 · Tốc độ | 17 | 18 | 4 |
| 2 · UART2 | RK110-02 · Hướng | 15 | 16 | 5 |

Trang quy đổi tốc độ hiện tại sang [cấp Beaufort 0–12](https://repository.library.noaa.gov/view/noaa/56110/noaa_56110_DS1.pdf#page=51) để tham khảo. Trạm chưa tính [tốc độ trung bình 10 phút](https://www.met.ie/forecasts/marine-inland-lakes/beaufort-scale). Khi tốc độ thiếu hoặc ngoài dải, cấp gió cũng để trống. API giữ nguyên giá trị thô, `ports[0].value` theo đơn vị 0,1 m/s và `ports[1].value` theo độ.

**Giới hạn phần cứng** — MAX485ESA dùng nguồn định mức 4,75–5,25 V. 3,3 V nằm ngoài dải bảo đảm. Nếu dùng bản 5 V, cần hạ mức RO về 3,3 V trước RX và kiểm tra các đường kéo lên. Không chuyển VCC lên 5 V khi RO còn nối thẳng GPIO. Có thể dùng module MAX3485 phù hợp 3,3 V.

## Giao thức

Cả hai bus dùng Modbus RTU, 9600 8N1, ID 1, FC03, địa chỉ 0, một thanh ghi. Truy vấn `01 03 00 00 00 01 84 0A` mỗi giây trên từng bus, lệch nhau 500 ms. Không ghi cấu hình cảm biến. Hạn phản hồi 350 ms. Khung trả về phải đúng địa chỉ, độ dài, mã hàm và CRC. Ví dụ `01 03 02 00 B4 B8 33` trả 180° với RK110-02 hoặc 18,0 m/s với RK100-02. Hai cảm biến có cùng giao thức và không tự khai báo model trong khung này.

- [RK110-02 V5.0, trang 6](https://img.yfisher.com/m6041/1760062537513-rk110-02-wind-direction-sensor-user-manual-v50.pdf#page=6)
- [RK100-02 V5.0, trang 6](https://img.yfisher.com/m6041/1760062533478-rk100-02-wind-speed-sensor-user-manual-v50.pdf#page=6)
- [Nguồn cho ESP32-S3-DevKitC-1](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp-dev-kits-en-master-esp32s3.pdf#page=14)
- [MAX485ESA+](https://www.digikey.com/en/products/detail/analog-devices-inc-maxim-integrated/MAX485ESA/1495323)

## Dự án và công cụ

Mở `Weatherstation.code-workspace` trong Antigravity IDE. Bấm **⌘⇧B** để build. Từ **Terminal → Run Task** chọn tác vụ tên Weatherstation để nạp, xem IP qua USB hoặc kiểm tra web. Các tác vụ gọi PlatformIO Core của máy trực tiếp. Nạp và đọc IP qua USB chỉ khi đã ngắt hoàn toàn nguồn ngoài. Công cụ nạp kiểm tra đúng số sê-ri USB của bo hiện tại.

- `src/main.cpp` quản lý 2 UART và Wi-Fi, mDNS, HTTP.
- `include/modbus.h` cài đặt yêu cầu và kiểm tra khung. `include/dashboard.h` chứa trang web.
- `include/secrets.h` chứa Wi-Fi cục bộ. Sao chép từ `include/secrets.example.h` khi cài mới. Không chia sẻ file này, thư mục .pio hoặc firmware chứa thông tin đăng nhập.
- `platformio.ini` chọn Arduino ESP32 và Espressif32 6.12.0, flash 16 MB, PSRAM octal 8 MB.

Từ thư mục dự án trên macOS có thể dùng:

```sh
~/.platformio/penv/bin/pio run
~/.platformio/penv/bin/python tools/upload.py
~/.platformio/penv/bin/python tools/usb_status.py
```

Chạy kiểm thử trên máy, không cần cắm bo:

```sh
mkdir -p .pio
clang++ -std=c++11 -Wall -Wextra -Iinclude test/host/protocol.cpp -o .pio/protocol && .pio/protocol
clang++ -std=c++11 -Iinclude test/host/wind_payload.cpp -o .pio/wind_payload && .pio/wind_payload
node test/host/dashboard.cjs
```

Antigravity dùng trực tiếp PlatformIO Core qua các tác vụ của workspace. Kho Antigravity thiếu phụ thuộc Microsoft C/C++ của PlatformIO IDE. Tất cả tác vụ Weatherstation hoạt động độc lập với tiện ích đó.
