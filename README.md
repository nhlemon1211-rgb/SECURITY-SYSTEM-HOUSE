# SECURITY-SYSTEM-HOUSE

Mô hình an ninh nhà thông minh thu nhỏ, làm cho đồ án môn IOT102 (Đại học FPT). Hệ thống phát hiện chuyển động, ghi lại ảnh và cảnh báo qua Bluetooth Low Energy (BLE).

## Chức năng

- Phát hiện chuyển động bằng cảm biến PIR.
- Suy ra hướng vào/ra từ thứ tự tín hiệu của cảm biến siêu âm SRF05 và PIR.
- Chụp ảnh, quay clip và lưu vào thẻ microSD.
- Còi báo động tự tắt sau một khoảng thời gian.
- Bật/tắt chế độ canh gác, xem trạng thái và lịch sử sự kiện bằng lệnh qua ứng dụng Serial Bluetooth Terminal (Android).

## Kiến trúc

Hệ thống gồm 3 vi điều khiển giao tiếp qua UART (giao thức dạng dòng ASCII, mô tả trong `docs/PROTOCOL.md`):

| Board | Vai trò |
|---|---|
| Arduino UNO | Đọc cảm biến (PIR, SRF05), điều khiển LCD và còi |
| NodeMCU-32 | Điều khiển trung tâm: máy trạng thái, kênh BLE |
| ESP32-CAM | Camera, lưu ảnh/clip và nhật ký lên thẻ SD |

Phần logic xử lý sự kiện (`lib/core`) được viết tách riêng và có kiểm thử đơn vị chạy trên máy tính (`pio test -e native`).

## Cấu trúc thư mục

- `firmware/uno`, `firmware/nodemcu`, `firmware/cam`: mã nguồn cho từng board
- `lib/core`: logic chung (máy trạng thái, nhận diện hướng, hẹn giờ còi)
- `test/`: kiểm thử đơn vị
- `docs/`: sơ đồ đấu dây, giao thức, hướng dẫn sử dụng, tài liệu thuyết trình

## Build

Yêu cầu [PlatformIO](https://platformio.org/).

```bash
pio test -e native             # chạy kiểm thử logic
pio run -d firmware/uno        # build cho từng board
pio run -d firmware/nodemcu
pio run -d firmware/cam
```

Sơ đồ đấu dây: `docs/WIRING.md`. Hướng dẫn sử dụng: `docs/HUONG-DAN-SU-DUNG.md`.

## Trạng thái

- Đã hoàn thành: firmware cho 3 board, kiểm thử logic trên máy tính.
- Kiểm thử trên phần cứng thật: [cập nhật: chức năng nào đã chạy được, chức năng nào còn lỗi].

## Lưu ý bảo mật

- Module BLE chưa có xác thực ở tầng ứng dụng, nên bất kỳ thiết bị nào kết nối được đều gửi lệnh được. Mô hình này chỉ dùng cho học tập, không nên triển khai thực tế.
- Không đưa thông tin Wi-Fi hoặc token vào kho mã.

## Về dự án

Đồ án nhóm môn IOT102. Vai trò của tôi: [phần cậu đã làm]. Mã nguồn được viết có sự hỗ trợ của công cụ AI [xóa dòng này nếu không đúng].
