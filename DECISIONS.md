# DECISIONS

## 2026-10-29 — Kiến trúc v0.1
- **Board ESP32-S3** (XIAO Sense mặc định): có PSRAM 8MB, đủ để quay clip vào RAM. ESP32-CAM AI-Thinker bị loại vì thiếu RAM và GPIO.
- **Telegram làm "app"**: không phải viết app mobile, push được ở mọi nơi. W chốt.
- **Reed cửa + PIR**: reed cho sự kiện ra/vào tin cậy, PIR phát hiện người. W chốt.
- **AVI builder tự viết (~120 dòng, có test)** thay vì fork `jameszah/ESP32-CAM-Video-Telegram`. Repo kia gắn với AI-Thinker và gộp nhiều thứ, còn phần cần dùng chỉ là RIFF header + idx1, viết gọn và test native được.
- **Gửi file bằng multipart tự viết**, ghi theo chunk 4KB. `UniversalTelegramBot` chỉ dùng để nhận lệnh, vì API gửi binary của nó đọc từng byte, rất chậm với clip vài MB.
- **Poll sensor trong loop** thay cho ISR: PIR/reed thay đổi chậm, poll mỗi 10ms đơn giản hơn và không có race.
- **2 HTTP server (:80 và :81)** theo mẫu CameraWebServer, vì handler stream chạy dài sẽ chặn server.
- **Remote live qua Cloudflare Tunnel + Access**, không mở port trên router.

## 2026-10-30 — Chuyển sang phần cứng thật, 3 board
- Phần cứng thật không có ESP32-S3/reed/MOSFET, nên bỏ kiến trúc 1 board.
- W yêu cầu dùng cả 3 board. **UNO** = nút 5V (PIR, SRF05, LCD, còi): linh kiện 5V về chung một chỗ, ít phải chia áp. **NodeMCU-32** = điều khiển (FSM, HC-05). **ESP32-CAM** = camera/Telegram.
- Không có cảm biến cửa. **Hướng ra/vào suy từ thứ tự SRF05 (khung cửa) và PIR (nhìn vào phòng)**: SRF05 báo trước rồi PIR → VÀO; PIR báo trước rồi SRF05 → RA. W đã duyệt. Có thể sai khi trong nhà đang có người đi lại; ảnh chụp kèm mỗi sự kiện dùng để đối chiếu.
- UART giữa ESP32-CAM và NodeMCU dùng IO12 (TX) / IO13 (RX), SD chạy 1-bit. IO12 là strapping pin (MTDI), nên chỉ được làm ngõ ra.
- W chọn mua thêm điện trở + S8050 + microSD thay vì làm tạm bằng đồ đang có.

## 2026-10-31 — Firmware thật 3 board + protocol UART
- **FSM + hướng ra/vào chạy trên NodeMCU** (ESP32, full C++): tái dùng `lib/core` (`EventManager` arm/cooldown, `DirectionDetector` ra/vào) qua `lib_extra_dirs=../../lib`. UNO quá yếu cho std::string/vector nên chỉ là slave I/O gửi cạnh lên cảm biến.
- **PIR = kích báo động** (feature motion); **SRF05+PIR theo thứ tự = lịch sử ra/vào** (feature history) — 2 feature tách biệt. SRF05 một mình KHÔNG kích báo động (hay nhiễu), chỉ PIR kích.
- **CAM xử lý media tại chỗ** (snap/clip/stream/status) vì nó giữ camera; chỉ arm/disarm/siren mới round-trip sang Node. Giảm độ trễ + traffic UART.
- **Timestamp sống ở CAM** (có NTP): Node gửi sự kiện ngữ nghĩa (`LOG:MOTION`, `ALERT:ENTER`…), CAM đóng dấu giờ + ghi `events.csv`. Node không cần RTC.
- **Protocol line-based ASCII** (nối tiếp hạ tầng PING/PONG đã verify), xem `docs/PROTOCOL.md`. Baud: UNO↔Node 9600 (SoftwareSerial UNO), Node↔CAM 115200, Node↔BLE 38400.
- **Còi: Node sở hữu thời lượng** (`SirenTimer` 30s) + UNO có auto-off an toàn 60s phòng khi mất link.

## 2026-11-01 — Thông báo trạng thái cảm biến + dashboard
- **Đảo quyết định 2026-10-31 "SRF05 một mình không kích báo động"** theo yêu cầu của W: người lại gần siêu âm → hú còi + ảnh + clip. Chống nhiễu bằng tín hiệu `NEAR` riêng (ngưỡng 60cm, chống dội), `DOOR` 120cm vẫn chỉ dùng cho hướng ra/vào.
- **Còi và ảnh/clip chỉ chạy khi ARMED.** Lúc disarm chỉ có tin chữ + dòng trên dashboard, tối đa 1 tin/phút mỗi loại, tắt được bằng `/notify off`. Cảnh báo xâm nhập và lỗi liên lạc không tắt được.
- **Dùng bot Telegram riêng của đồ án** (đã verify gửi được): firmware poll `getUpdates`, dùng chung token với bot khác sẽ xung đột.
- **Dashboard chạy ngay trên ESP32-CAM, chỉ đọc**, không cần máy chủ phụ. Không có nút điều khiển vì web không có đăng nhập; điều khiển vẫn qua Telegram/BLE.
- **Heartbeat `S:`/`ST:` mỗi 1s**: link UART từng đứt âm thầm, hệ an ninh phải tự báo khi mất cảm biến, kể cả khi đứt ngay từ lúc khởi động.
- **Còi tự kêu tại chỗ của UNO chuyển sang env `uno_standalone`**: khối này kêu cả khi disarm và đè lệnh `BUZ:1` của Node. Bản 3 board chỉ kêu theo lệnh Node.
- **Clip vẫn là AVI gửi dạng file**: Telegram chỉ phát trực tiếp MP4, ESP32 không đủ sức chuyển mã. Xem bằng VLC.

## 2026-11-02 — Cảnh báo khi đang có clip chỉ gửi chữ + ảnh
Clip tải lên mất 1–2 phút. Xếp hàng thì clip quay trễ vài phút, không còn ghi được sự kiện, nên bỏ clip của cảnh báo đến sau. Bộ đệm TLS lớn nằm ở PSRAM để upload clip chạy song song với chữ/ảnh.


## 2026-11-13 — Bỏ Telegram + WiFi, BLE (app Serial Bluetooth Terminal) là kênh người dùng duy nhất
- **W chốt:** điều khiển + thông báo qua app Android "Serial Bluetooth Terminal" (Kai Morich); ảnh/clip **chỉ lưu SD**; **bỏ hẳn WiFi** (kèm web dashboard, stream, NTP). Đảo quyết định 2026-10-29 "Telegram làm app".
- **Giữ module ZS-040 BLE** (FFE0/FFE1, 38400, đã verify 2 chiều 2026-10-31) thay vì BT Classic của chip ESP32: ít sửa nhất, app hỗ trợ BLE kiểu HM-10.
- **Node gửi mọi thông báo** (cảnh báo, armed, còi, ra/vào, mất UNO/CAM), CAM chỉ báo tên file + trả lời `Q:*`. Lý do (advisor): tránh báo trùng (Node đã trả lời lệnh), cảnh báo vẫn tới khi CAM treo, CAM báo "mất Node" là vô nghĩa vì đường ra điện thoại đi qua Node.
- **Giờ do người dùng đặt** (`time …` qua BLE), Node giữ và gửi lại `TIME:` cho CAM mỗi `CMD:HELLO`. Không có RTC: Node mất điện thì phải đặt lại.
- **Gửi BLE qua hàng đợi, gói ≤20B mỗi 25ms, không cắt đôi UTF-8**: `bt.write` của SoftwareSerial chặn ~260µs/byte; gửi dồn dễ tràn buffer module. Thông số module là phỏng đoán, đo lại trên phần cứng.
- Không đệm tin khi điện thoại chưa kết nối: chân STATE từng đo không tin cậy; xem lại bằng `history` (SD).
- Hệ quả bảo mật: ai kết nối được module BLE đều ra lệnh được (module không có PIN ở tầng ứng dụng).
