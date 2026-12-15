# Hướng dẫn sử dụng — Camera an ninh ESP32

Hệ thống camera an ninh 3 board (đồ án). Từ 2026-11-13 **không dùng WiFi/Telegram nữa**: điều khiển và
nhận thông báo bằng **Bluetooth** qua app Android **Serial Bluetooth Terminal** (Kai Morich), hoặc **USB** (test).
Ảnh và clip chỉ lưu vào **thẻ microSD** trên ESP32-CAM.

## 1. Hệ thống gồm những gì

| Board | Vai trò | Kết nối |
|---|---|---|
| **Arduino UNO** | Nút cảm biến 5V: PIR (chuyển động), SRF05 (siêu âm đo cửa), **còi**, LCD 1602 | UART → NodeMCU |
| **NodeMCU-32** | Bộ điều khiển (não): logic báo động, hướng ra/vào, **giữ giờ**, nhận lệnh + gửi mọi thông báo qua Bluetooth | UART ↔ UNO & CAM, BLE ↔ điện thoại |
| **ESP32-CAM** | Camera, lưu ảnh/clip/lịch sử vào thẻ SD | UART ↔ NodeMCU |

## 2. Chuẩn bị (1 lần)

1. **Nạp firmware** 3 board (không còn `secrets.h`):
   - ESP32-CAM → `firmware/cam` · NodeMCU → `firmware/nodemcu` · UNO → `firmware/uno`
   - Muốn demo riêng UNO không cần Node: `pio run -d firmware/uno -e uno_standalone -t upload`.
2. **Lắp đúng sơ đồ** `docs/WIRING.md` (quan trọng: nối **GND chung** cả 3 board).
3. Cắm thẻ **microSD** (FAT32) vào ESP32-CAM: không có thẻ thì không lưu được ảnh/clip/lịch sử.
4. Cài app **Serial Bluetooth Terminal** trên Android, bật Bluetooth + Vị trí (Android cần quyền này để quét BLE).

## 3. Kết nối app Serial Bluetooth Terminal

1. Mở app → menu ☰ → **Devices** → tab **Bluetooth LE** → **Scan**.
2. Chọn thiết bị **"HC-05"** (module BLE kiểu HM-10, service FFE0/FFE1 — app hỗ trợ sẵn loại này; giao diện app chưa kiểm trên máy thật). Không tìm ở tab Bluetooth Classic.
3. Bấm nút kết nối trên thanh trên cùng, chờ dòng `Connected`.
4. Settings → **Send**: Newline = `CR+LF` (hoặc LF). Settings → **Receive**: Charset = `UTF-8` để hiện đúng tiếng Việt + emoji.
5. **Đặt giờ ngay sau khi bật hệ thống** (không còn Internet nên không tự lấy giờ):
   `time 2026-11-13 14:30`. Node giữ giờ và tự gửi lại cho CAM nếu CAM khởi động lại.
   Node khởi động lại (mất điện) thì phải đặt lại giờ; chưa đặt thì lịch sử ghi `uptime+…s`.
6. Gợi ý: gán các lệnh hay dùng vào nút **Macro** (M1 `arm`, M2 `disarm`, M3 `status`, M4 `snap`…).

## 4. Lệnh

Mỗi dòng 1 lệnh, không phân biệt hoa thường, có hay không có `/` ở đầu đều được.

| Lệnh | Tác dụng |
|---|---|
| `arm` / `disarm` | **Bật / tắt** báo động (`disarm` tắt luôn còi) |
| `status` | Trạng thái: armed/còi/thông báo, liên lạc UNO/CAM, giờ; CAM trả thêm camera/SD/siêu âm/PIR |
| `snap` | Chụp 1 ảnh lưu SD, trả tên file |
| `clip` | Quay clip ~10 giây lưu SD, trả tên file |
| `siren on` / `siren off` | Bật/tắt còi thủ công |
| `history [n]` | n sự kiện gần nhất trên SD (mặc định 10, tối đa 30) |
| `notify on` / `notify off` | Bật/tắt thông báo thường (cảnh báo xâm nhập và lỗi liên lạc luôn gửi) |
| `time YYYY-MM-DD HH:MM` | Đặt giờ (giờ Việt Nam) |
| `help` | Danh sách lệnh |

## 5. Thông báo tự gửi lên app

| Khi nào | Tin nhận được |
|---|---|
| **Armed** + PIR thấy chuyển động, hoặc người vào dải siêu âm | **🚨 XÂM NHẬP** (ngay từ NodeMCU) + hú còi ~30s, sau đó CAM báo `📷 Ảnh cảnh báo: /…jpg` và `🎥 Clip: /clip/…avi` (tối đa 1 cảnh báo/phút) |
| **Disarm** + có chuyển động/người lại gần; ra/vào ở mọi chế độ | 👁 tin chữ, tối đa 1 tin/phút mỗi loại, tắt bằng `notify off` |
| Bật/tắt báo động, còi hú/tắt | 🛡 🔓 🔊 🔇 |
| Mất/có lại liên lạc UNO hoặc ESP32-CAM | ⚠️ / ✅ |

- Điện thoại **phải đang kết nối** mới nhận được tin. Tin lúc mất kết nối không gửi lại; xem lại bằng `history`.
- Xem ảnh/clip: tháo thẻ SD, cắm máy tính. Clip là file `.avi`, mở bằng VLC.
- Sau khi cấp nguồn, UNO chờ 30 giây mới báo cảm biến. Trạng thái armed và notify được giữ qua khởi động lại.
- Chỉnh khoảng cách báo động bằng `PROX_CM` trong `firmware/uno/src/main.cpp`; xem số đo thật bằng `status`.
- Bluetooth không có mật khẩu ứng dụng: ai ở gần và kết nối được module "HC-05" đều ra lệnh được.

## 6. Điều khiển/kiểm tra bằng USB (dành cho dev)

Cắm NodeMCU vào máy tính, mở serial monitor **115200 baud** (vd `pio device monitor -p COM5 -b 115200`),
gõ đúng bộ lệnh như Bluetooth. Câu trả lời in ra dòng `[>BLE] …` (cũng là nội dung gửi lên app).
- UNO (COM4) có lệnh test còi: gõ **`B`** = kêu, **`b`** = tắt.
- Node in debug: `[>CAM] ...`, `[>UNO] ...` (lệnh gửi đi), `[UNO] ...`, `[CAM] ...` (nhận vào).

## 7. Hiểu các tín hiệu

- **LCD (trên UNO):** dòng 1 = trạng thái (ARMED/disarm), dòng 2 = PIR + khoảng cách SRF05.
- **Còi:** hú khi báo động kích hoạt (armed + chuyển động hoặc người lại gần), tự tắt sau ~30s; UNO có chốt an toàn tự tắt sau 60s.
- **Hướng ra/vào:** suy từ thứ tự 2 cảm biến — SRF05 (khung cửa) trước rồi PIR (trong phòng) = **VÀO**; ngược lại = **RA**. Ghi vào lịch sử kèm ảnh.

## 8. Khắc phục sự cố

| Hiện tượng | Kiểm tra |
|---|---|
| App không thấy "HC-05" | Quét ở tab **Bluetooth LE**, không phải Classic. Bật Vị trí trên Android. Module có điện (đèn nháy)? |
| Kết nối được nhưng gõ lệnh không phản hồi | Đúng baud module (38400); dây P32(RX)↔TXD, P33(TX)↔RXD; app gửi kèm newline |
| Chữ tiếng Việt/emoji lỗi | Settings → Receive → Charset `UTF-8` |
| `⚠️ Mất liên lạc ESP32-CAM` | Dây IO12→P16, P17→IO13, GND chung; CAM có nguồn ổn định không |
| `snap`/`clip` báo lỗi | Camera + PSRAM OK? (serial CAM in `PSRAM ... KB`; `PSRAM 0` → lỗi phần cứng) · thẻ SD FAT32 đã cắm? |
| Lịch sử ghi `uptime+…s` | Chưa đặt giờ: gửi `time YYYY-MM-DD HH:MM` |
| Còi không kêu | Mạch transistor (A0→R3→base, E→GND, C→còi) + đúng chân transistor |
| UNO/Node "không nói chuyện" | Dây UART **D2↔P27, D3→divider→P26** chắc chưa; **GND chung** cả 2 board |

## 9. Tình trạng hiện tại (2026-11-13)

Firmware chuyển sang BLE đã viết + build OK cả 3 board, test logic native 37/37. **Chưa nạp và chưa test
trên phần cứng.** Chi tiết: `DECISIONS.md`, `docs/PROTOCOL.md`.
