# Sơ đồ đấu dây — bản chuẩn (2026-10-30)

Dựa trên linh kiện thật W cung cấp (ảnh 2026-10-30). Mọi thông số đã đối chiếu datasheet hoặc chữ in trên board; nguồn ghi ở cuối file.

## 0. Tổng quan 3 board

```
                 USB                          USB                              USB (đế MB)
            ┌──────────────┐  UART 9600  ┌──────────────────┐  UART 115200  ┌──────────────────┐
 PIR ───────┤              │ D3 ─[÷]──►  │ GPIO26 RX1       │  GPIO17 TX2 ─►│ IO13 (RX)        │
 SRF05 ─────┤ Arduino UNO  │ D2 ◄─────── │ GPIO27 TX1       │  GPIO16 RX2 ◄─│ IO12 (TX)        │
 Còi ─[Q1]──┤ (nút 5V)     │             │ NodeMCU-32       │               │ ESP32-CAM OV3660 │
 LCD 1602 ──┤              │             │ (điều khiển)     │               │ (cam, WiFi,      │
            └──────┬───────┘             │ GPIO32/33 ◄─► HC-05              │  Telegram)       │
                   │                     └────────┬─────────┘               └────────┬─────────┘
                   └─────────────── GND CHUNG ────┴──────────────────────────────────┘
```
[÷] = cầu chia áp 1kΩ/2kΩ (5V → 3.3V). **Bắt buộc nối GND của cả 3 board với nhau**, nếu không UART sẽ không chạy.

## 1. Danh sách cần mua thêm
| Món | SL | Dùng cho |
|---|---|---|
| Điện trở 1kΩ | 2 | Cầu chia áp UART (R1) + chân base transistor (R3) |
| Điện trở 2kΩ (hoặc 2.2kΩ) | 1 | Cầu chia áp UART (R2) |
| Điện trở 220Ω | 1 | Đèn nền LCD (R4) |
| Transistor NPN S8050 **hoặc 2SC1815-GR** (TO-92) | 1 (+1 dự phòng) | Đóng/cắt còi (Q1) |
| Thẻ microSD 8–32GB | 1 | Lưu ảnh/lịch sử trên ESP32-CAM |

Mua bộ điện trở các loại thì sẽ có đủ. Đang có sẵn: breadboard, dây cắm, biến trở 10kΩ (VR1).

## 2. Arduino UNO — nút 5V
Chân 5V và GND của UNO kéo ra 2 thanh nguồn (+) và (−) trên breadboard. Các module dưới đây lấy nguồn từ 2 thanh đó.

### 2.1 PIR HC-SR501
Nhìn mặt có mắt cảm biến, hàng chân ở trên, từ trái sang: **VCC – OUT – GND** (chữ in trên board).

| PIR | → UNO |
|---|---|
| VCC | 5V (thanh +) |
| OUT | **D4** |
| GND | GND (thanh −) |

Jumper vàng để vị trí **H** (kích lặp lại). Sau khi cấp nguồn, chờ khoảng 1 phút cho cảm biến ổn định.

### 2.2 Siêu âm HY-SRF05 (gắn ở khung cửa)
| SRF05 | → UNO |
|---|---|
| Vcc | 5V |
| Trig | **D5** |
| Echo | **D6** |
| OUT | **để trống** (chế độ 2 chân Trig/Echo riêng) |
| GND | GND |

### 2.3 LCD 1602A (QAPASS, nối song song 4-bit)
Chân đánh số 1→16 theo chữ in trên LCD.

| # | LCD | Nối tới |
|---|---|---|
| 1 | VSS | GND |
| 2 | VDD | 5V |
| 3 | V0 | **chân giữa** của biến trở 10k (VR1). Hai chân ngoài của VR1 nối 5V và GND |
| 4 | RS | **D7** |
| 5 | RW | GND (chỉ ghi) |
| 6 | E | **D8** |
| 7–10 | D0–D3 | **để trống** |
| 11 | D4 | **D9** |
| 12 | D5 | **D10** |
| 13 | D6 | **D11** |
| 14 | D7 | **D12** |
| 15 | A | 5V qua **R4 220Ω** |
| 16 | K | GND |

Cấp nguồn xong mà màn hình trống trơn hoặc hiện toàn ô đen thì vặn VR1 tới khi thấy chữ.

### 2.4 Còi 3–24VDC qua transistor S8050 (Q1)
```
 UNO A0 ──[R3 1kΩ]── B (Q1 S8050)
                     E ── GND
                     C ── dây ĐEN còi
            5V ───────── dây ĐỎ còi
```
S8050 TO-92, mặt phẳng hướng về phía bạn, chân chúc xuống: phần lớn hãng xếp **E – B – C** (trái → phải).
**2SC1815-GR thay được** (NPN, Vceo 50V, Ic 150mA, hFE 200–400, theo datasheet Central/Toshiba), nhưng **thứ tự chân là E – C – B**, khác S8050. Kiểm bằng đồng hồ thang diode: que đỏ trên Base, que đen sang hai chân còn lại, cả hai lần đều ≈ 0.6–0.7V. **Xem datasheet in trên túi/trang bán của đúng lô bạn mua** trước khi cắm, vì có vài hãng xếp khác. Không dùng D13 cho còi vì LED D13 nháy lúc UNO khởi động, còi sẽ kêu bíp.

### 2.5 UART tới NodeMCU (SoftwareSerial 9600)
| UNO | → | NodeMCU-32 |
|---|---|---|
| D2 (RX) | ← | **P27** (TX1). 3.3V vào UNO đọc được vì ngưỡng HIGH là 3.0V |
| D3 (TX) | → R1 1kΩ → điểm X → R2 2kΩ → GND; **điểm X → P26** (RX1) | 5V × 2/3 ≈ 3.3V |
| GND | ↔ | GND |

⚠️ **Không bao giờ nối thẳng D3 vào NodeMCU.** Chân ESP32 không chịu được 5V.

## 3. NodeMCU-32 V1.3 — bộ điều khiển
Dùng tên chân in trên board (P16 = GPIO16…). Không dùng các chân strapping 0/2/5/12/15 và các chân flash CLK/SD0–SD3/CMD.

### 3.1 Bluetooth ZS-040 (thực tế là module **BLE**, quảng bá tên "HC-05")
> Đo 2026-10-31: không phải HC-05 Classic. BLE, MAC `b0:bf:29:53:b5:a1`, service UART `FFE0`/`FFE1`, **UART 38400 baud**. Vì là BLE nên iPhone dùng được (app LightBlue / BLE Terminal), còn app SPP Classic trên Android thì không.
| ZS-040 | → NodeMCU |
|---|---|
| VCC | **5V** (nguồn 3.6–6V theo chữ in) |
| GND | GND |
| TXD | **P32** |
| RXD | **P33** (nối thẳng, vì board in "LEVEL: 3.3V") |
| STATE | P34 (tuỳ chọn, báo đã kết nối) |
| EN | để trống |

### 3.2 UART tới ESP32-CAM (Serial2, 115200)
| NodeMCU | → | ESP32-CAM (chân theo chữ in trên ESP32-CAM) |
|---|---|---|
| **P17** (TX2) | → | **IO13** (RX) |
| **P16** (RX2) | ← | **IO12** (TX) |
| GND | ↔ | GND |

UART với UNO: xem mục 2.5 (P26 RX1, P27 TX1).

## 4. ESP32-CAM (cắm trên đế ESP32-CAM-MB)
- Nguồn và nạp code qua cổng USB-C của đế MB. Nên dùng cổng/sạc tốt (≥1A), vì WiFi + camera hút dòng đỉnh cao, nguồn yếu sẽ gây brownout reset.
- Hàng chân thò ra hai bên đế MB nối thông với chân ESP32-CAM. Dò đúng chân theo chữ in **IO12, IO13, GND** ở mặt dưới ESP32-CAM.
- Thẻ SD chạy chế độ 1-bit (chỉ dùng IO2/14/15), nên **IO12 và IO13** trống để làm UART.
- ⚠️ **IO12 chỉ được làm TX (ngõ ra).** Nếu IO12 bị board khác kéo lên HIGH lúc khởi động, ESP32 sẽ đặt flash về 1.8V và **không boot**.
- Không đụng IO4 (đèn flash) và IO0 (chân vào chế độ nạp code).

## 5. Thứ tự lắp và kiểm tra (trước khi cấp nguồn)
1. Rút hết USB. Lắp theo thứ tự: GND chung → nguồn 5V → tín hiệu.
2. Dùng đồng hồ đo **điểm X của cầu chia áp**: cấp nguồn riêng cho UNO, set D3 HIGH (sketch test) → đo được ≈ 3.2–3.4V. Đo xong mới nối điểm X vào P26.
3. Đo thông mạch: GND của UNO ↔ NodeMCU ↔ ESP32-CAM.
4. Kiểm tra lại: **không có dây 5V nào chạm chân tín hiệu của NodeMCU hay ESP32-CAM**.
5. Cấp nguồn từng board, xem log Serial của từng board.

## Nguồn tham chiếu
- ESP32-CAM camera pins: espressif/arduino-esp32 `CameraWebServer/camera_pins.h` (CAMERA_MODEL_AI_THINKER)
- GPIO12/MTDI strapping: Espressif ESP-IDF "SD Pull-up Requirements" + ESP32 datasheet (Strapping Pins)
- ATmega328P VIH = 0.6·VCC (3.0V @5V): Microchip ATmega328P datasheet, DC characteristics
- HC-SR501: VCC 4.5–20V, OUT 3.3V push-pull; thứ tự chân theo chữ in trên board của W
- HY-SRF05: OUT để trống khi đo khoảng cách (robot-electronics SRF05 tech doc, chế độ 2 chân)
- ZS-040: "LEVEL 3.3V, Power 3.6–6V" theo chữ in trên board của W
