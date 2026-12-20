# Weather Stations ESP32

Trạm gió tại sân thực hành điều khiển phương tiện bay không người lái VUTC. ESP32-S3 đọc hai cảm biến qua RS485 và gửi số đo trực tiếp đến Mosquitto trên MacBook mỗi giây. Phần mềm sát hạch chỉ cần nhận dữ liệu, không cần mở trang web hay cắm USB.

## Nhận dữ liệu trên MacBook chạy Mosquitto

Kết nối MQTT qua TCP đến `127.0.0.1:1883`, tắt TLS và để trống tài khoản. Đăng ký hai chủ đề dưới đây. Có thể thử ngay trong Terminal bằng lệnh

```sh
mosquitto_sub -h 127.0.0.1 -p 1883 -t 'vutc/weather/#' -v
```

| Chủ đề | Dữ liệu nhận được |
|---|---|
| `vutc/weather/wind` | JSON chứa số đo mới, QoS 0. Broker không lưu bản tin này. |
| `vutc/weather/status` | Chuỗi trạng thái gần nhất được broker lưu lại. Khi trạm mất kết nối đột ngột, broker phát `offline`. |

Ví dụ một bản tin `wind` do bộ kiểm thử của dự án tạo ra

```json
{
  "ts": null,
  "status": "online",
  "speed_ms": 4.1,
  "direction_deg": 28,
  "beaufort": 3,
  "source": "esp32-s3",
  "uptime_ms": 2010
}
```

- Hiển thị **4,1 m/s · 28° · cấp 3**. `speed_ms` đã là m/s. Hướng gió tính từ Bắc theo chiều kim đồng hồ, 90° là Đông, 180° là Nam, 270° là Tây. `beaufort` là cấp 0–12 ước tính từ tốc độ tức thời.
- `ts` là giờ UTC khi gửi, có thể là `null` trước khi đồng bộ giờ. `uptime_ms` là số mili giây từ lúc ESP32 khởi động.
- `online` có đủ hai số đo, `partial` chỉ có một, `no_data` thiếu cả hai. **Giữ giá trị 0**. Với `null`, hiển thị “—”. Khi thiếu tốc độ, cấp gió cũng là `null`.
- Khi nhận `offline` hoặc quá 3 giây không có bản tin `wind` mới, nên đánh dấu mất dữ liệu. Tính thời gian từ lúc phần mềm nhận bản tin, kể cả khi trạng thái lưu trên broker vẫn là `online`.

## Nếu phần mềm chạy trên máy khác

Cổng 1883 chỉ mở trên chính MacBook. Cổng 8883 dành cho ESP32 gửi dữ liệu bằng chứng chỉ. Muốn nhận MQTT từ máy khác, cần cấu hình thêm quyền đọc trên broker.

Để thử nhanh trên cùng mạng, gọi [API của ESP32](http://weatherstation.local/api/wind) mỗi giây. Nếu tên `.local` không phân giải được, thay bằng IP hiện tại của trạm.

| Số đo | API HTTP trả số thô | MQTT trả số đã quy đổi |
|---|---|---|
| Tốc độ | `ports[0].value` trong khoảng 0–450, chia 10 để ra m/s | Dùng trực tiếp `speed_ms` |
| Hướng | `ports[1].value` trong khoảng 0–360, đơn vị độ | Dùng trực tiếp `direction_deg` |

Kiểm tra `null` và giới hạn trước khi quy đổi. Ví dụ HTTP trả `41` tương ứng MQTT trả `4.1`. API HTTP không trả cấp gió.

## Đấu dây theo nhóm cảm biến

Mỗi nhóm dùng một module RS485 riêng. Các số GPIO dưới đây là chân của ESP32-S3.

| Nhóm | Cảm biến | Cặp RS485 | TX nối DI | RX nhận từ RO | DE nối chung với /RE |
|---|---|---|---|---|---|
| 1 · UART1 | RK100-02, tốc độ gió | A1, B1 | GPIO17 | GPIO18 | GPIO4 |
| 2 · UART2 | RK110-02, hướng gió | A2, B2 | GPIO15 | GPIO16 | GPIO5 |

- Nối A với A, B với B trong từng nhóm. Nối GND của hai module với GND ESP32. Mỗi nhóm có một chân điều khiển riêng.
- Trên hai cáp đã đo, chân 1 đỏ, 2 trắng, 3 xanh lá, 4 đen. Cáp tốc độ có chân 5 để trống. Kiểm tra V+, V−, A, B theo đúng giắc cảm biến trước khi cấp nguồn. Không suy cực tính từ màu dây.
- Cả hai đường dùng Modbus RTU 9600 8N1, ID 1, hàm 03, đọc một thanh ghi tại địa chỉ 0. Firmware xác định loại cảm biến theo nhóm nên đổi chéo dây có thể làm sai số đo dù vẫn nhận được dữ liệu.

**Nguồn điện** — Ngắt nguồn trước khi đấu dây. Hai cảm biến của trạm dùng 24 VDC. Bộ hạ áp cấp 5 V cho chân 5V của bo. [Chỉ cấp nguồn cho bo qua USB hoặc nguồn ngoài tại một thời điểm](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html).

**Mức tín hiệu** — [MAX485ESA](https://www.analog.com/en/products/max485.html) cần nguồn 5 V theo thông số hãng. Trạm đã thử ở 3,3 V ngoài dải bảo đảm. Trước khi cấp 5 V cho module, cần hạ mức RO về 3,3 V ở cả hai đường RX và kiểm tra các điện trở kéo lên. Không nối tín hiệu 5 V trực tiếp vào GPIO.

Xem thêm [cấu hình MQTT](mqtt/README.md) và [hướng dẫn biên dịch, nạp và kiểm tra trạm](docs/MAINTENANCE.md).
