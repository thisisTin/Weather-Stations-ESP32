# Weather Stations ESP32

Trạm gió tại sân thực hành điều khiển phương tiện bay không người lái VUTC. ESP32-S3 đọc hai cảm biến RS485 và gửi tốc độ, hướng và cấp gió đến Mosquitto mỗi giây. Phần mềm sát hạch có thể nhận dữ liệu mà không cần mở web, cắm USB hay nạp lại ESP32.

## Nhận dữ liệu trong phần mềm sát hạch

**Nếu phần mềm chạy trên Mac đang làm broker**, kết nối MQTT qua TCP tới `127.0.0.1:1883`, tắt TLS và để trống tài khoản. Chạy lệnh sau trong Terminal để xem bản tin hoặc nhập cùng thông số vào MQTT Explorer.

```sh
mosquitto_sub -h 127.0.0.1 -p 1883 -t 'vutc/weather/#' -v
```

| Chủ đề cần đăng ký | Nội dung | Cách dùng |
|---|---|---|
| `vutc/weather/wind` | JSON, QoS 0, không lưu bản tin cũ | Cập nhật số đo mỗi khi có bản tin mới |
| `vutc/weather/status` | Chuỗi văn bản, broker giữ giá trị gần nhất | Theo dõi trạng thái, kể cả `offline` khi trạm mất kết nối đột ngột |

Ví dụ bản tin `wind` từ bộ kiểm thử của dự án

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

Bản tin này hiển thị **4,1 m/s · Gió từ Bắc Đông Bắc (28°) · Cấp 3**.

| Trường | Ý nghĩa |
|---|---|
| `speed_ms` | Tốc độ đã quy đổi sang m/s. Nhân 3,6 nếu cần km/h. |
| `direction_deg` | Hướng **gió thổi từ**, tính theo chiều kim đồng hồ. Bắc 0° hoặc 360°, Đông 90°, Nam 180°, Tây 270°. |
| `beaufort` | Cấp gió 0–12 ước tính theo tốc độ tức thời, trả `null` khi thiếu tốc độ. |
| `status` | `online` có đủ hai số đo, `partial` có một, `no_data` thiếu cả hai. |
| `ts`, `uptime_ms`, `source` | Thời điểm gửi theo UTC, số mili giây từ lúc khởi động và nguồn dữ liệu. `ts` có thể là `null` khi chưa đồng bộ giờ. |

**Giữ giá trị 0.** Với `null`, hiển thị “—” cho trường bị thiếu. Nếu nhận `offline` hoặc quá 3 giây không có bản tin `wind` mới, nên ngừng hiển thị số cũ như số đo trực tiếp. Tính khoảng chờ từ lúc ứng dụng nhận bản tin gần nhất.

## Nếu phần mềm chạy trên máy khác

Cổng 1883 chỉ mở trên Mac chạy Mosquitto. Cổng 8883 dành cho ESP32 gửi dữ liệu bằng chứng chỉ hai chiều. Để nhận MQTT từ máy khác cần cấu hình thêm quyền đọc. Không sao chép khóa của trạm sang ứng dụng.

Để thử ngay trong cùng mạng, gọi [API của ESP32](http://weatherstation.local/api/wind) mỗi giây. Nếu tên `.local` không phân giải được, thay bằng IP hiện tại của trạm.

```sh
curl -fsS http://weatherstation.local/api/wind
```

| Số đo | Giá trị thô từ HTTP | Giá trị MQTT tương ứng |
|---|---|---|
| Tốc độ | `ports[0].value` từ 0 đến 450, chia 10 | `speed_ms` đã là m/s |
| Hướng | `ports[1].value` từ 0 đến 360 | `direction_deg` tính bằng độ |

Kiểm tra `null` và giới hạn trước khi quy đổi. Ví dụ HTTP trả `41` tương ứng MQTT trả `4.1`. API HTTP không trả cấp gió. Trường `mqtt` cho biết ESP32 có đang kết nối với broker hay không.

## Đọc màn hình và xử lý khi đổi khu

- Mở [trang trạm gió](http://weatherstation.local/) và chọn **Toàn màn hình** khi dùng TV hoặc LCD. UART1 và UART2 hiển thị độc lập theo phản hồi hợp lệ của từng cảm biến. Trạng thái MQTT nằm ở cuối trang.
- Mũi tên chỉ chiều gió **thổi tới**. Nếu vẽ lại trong phần mềm, dùng `(direction_deg + 180) % 360` với mũi tên gốc hướng lên trên. Khi tốc độ bằng 0, ẩn mũi tên và chỉ hiển thị góc cánh đo.
- Khi đổi khu, giữ Mac và ESP32 trên cùng mạng nội bộ và bật Wi-Fi 2,4 GHz cho trạm. Dịch vụ trên Mac kiểm tra IP mỗi 15 giây, xác minh trạm và báo IP qua HTTPS. ESP32 vẫn gửi số đo trực tiếp bằng MQTT. Có thể mất khoảng một phút để kết nối lại.
- Sau khi broker khởi động lại, ứng dụng cần **tự kết nối lại và đăng ký lại cả hai chủ đề**. Địa chỉ `127.0.0.1:1883` trên Mac không đổi. Nếu thấy `no_data` mà MQTT vẫn kết nối, kiểm tra nguồn cảm biến và từng UART.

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
