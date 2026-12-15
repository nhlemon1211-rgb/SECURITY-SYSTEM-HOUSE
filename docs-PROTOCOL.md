# Protocol UART giữa 3 board (2026-10-31, sửa 2026-11-13: bỏ Telegram/WiFi, BLE là kênh người dùng duy nhất)

Mọi message là **1 dòng ASCII kết thúc `\n`** (`\r` bỏ qua). Prefix phân loại, `:` ngăn tham số.
Baud: **UNO↔Node 9600** · **Node↔CAM 115200** · **Node↔BLE(điện thoại) 38400**.

```
        PIR/DOOR                 ALERT/LOG/SNAP/CLIP/Q/TIME/ST
 UNO  ───────────► NodeMCU ───────────────────────────► ESP32-CAM
      ◄───────────         ◄───────────────────────────
        BUZ/L1                   HB · MSG:<text> · CMD:HELLO
                      ▲
                      │ BLE (app Serial Bluetooth Terminal): lệnh text ↔ thông báo text
```

## UNO → NodeMCU (sự kiện cảm biến)
| Dòng | Ý nghĩa |
|---|---|
| `PIR` | PIR cạnh lên (có chuyển động) |
| `DOOR` | SRF05 thấy vật đi vào dải 20–30cm (cạnh vào) |
| `NEAR` | SRF05 thấy vật trong dải 20–30cm (có chống dội), gửi 1 lần mỗi lượt lại gần |
| `S:<pir>,<cm>` | trạng thái cảm biến mỗi 1s, kiêm heartbeat (`cm=-1`: không đo được) |
| `HELLO UNO` | gửi 1 lần lúc boot (để Node biết UNO sống) |

30 giây đầu sau boot UNO chưa gửi `PIR`/`NEAR` để tránh hú nhầm khi vừa cấp nguồn.

## NodeMCU → UNO (điều khiển ngoại vi)
| Dòng | Ý nghĩa |
|---|---|
| `BUZ:1` / `BUZ:0` | bật/tắt còi. `BUZ:1` lặp mỗi 1s khi còi hú, `BUZ:0` lặp thêm 3 lần sau khi tắt, vì SoftwareSerial của UNO bán song công nên một lệnh có thể mất. UNO tự tắt an toàn sau 60s nếu mất link |
| `L1:<text>` | ghi dòng 1 LCD (≤16 ký tự; dòng 2 do UNO tự hiện PIR/khoảng cách) |

## NodeMCU → ESP32-CAM (ra lệnh + sự kiện cần ghi/cảnh báo)
| Dòng | Ý nghĩa |
|---|---|
| `LOG:<EVENT>` | ghi `events.csv` kèm timestamp + cờ armed (lịch sử). EVENT: `ENTER`,`EXIT`,`MOTION`,`NEAR` |
| `ST:<armed>,<siren>,<unoOk>,<pir>,<cm>` | trạng thái mỗi 1s, kiêm heartbeat. CAM lấy trạng thái từ đây, ghi SD khi đổi (thông báo do Node gửi) |
| `ALERT:<EVENT>` | cảnh báo: CAM chụp ảnh + quay clip vào SD, báo tên file bằng `MSG:`. Tin 🚨 do Node tự gửi |
| `SNAP` | chụp 1 ảnh vào SD, CAM trả `MSG:📷 Ảnh: <path>` |
| `CLIP` | quay clip vào SD, CAM trả `MSG:` lúc bắt đầu và khi lưu xong |
| `Q:STATUS` | CAM trả vài dòng `MSG:` (camera/SD/siêu âm/giờ/uptime) |
| `Q:HISTORY:<n>` | CAM trả `MSG:` n dòng cuối `events.csv` (n=0 → 10, tối đa 30) |
| `TIME:<epoch>` | đặt giờ CAM (Node gửi khi người dùng `time …` và mỗi lần nhận `CMD:HELLO`) |
| `ARM:1` / `ARM:0` | phản hồi nhanh khi đổi armed. CAM chỉ ghi log, trạng thái thật lấy từ `ST:` |

## ESP32-CAM → NodeMCU
| Dòng | Ý nghĩa |
|---|---|
| `HB` | heartbeat mỗi 1s; Node mất quá 5s → báo `⚠️ Mất liên lạc ESP32-CAM` lên BLE |
| `MSG:<text>` | 1 dòng UTF-8 cho người dùng, Node chuyển nguyên văn sang BLE |
| `CMD:HELLO` | CAM báo đã online (Node đẩy lại `ARM:x` + `TIME:` nếu đã đặt giờ) |
| `CMD:ARM` / `CMD:DISARM` / `CMD:SIREN:ON|OFF` | còn hỗ trợ ở Node nhưng CAM hiện không gửi (từng dùng relay Telegram) |

## BLE (điện thoại ↔ NodeMCU, module ZS-040 BLE "HC-05", FFE0/FFE1, 38400)
- Lệnh: `arm`, `disarm`, `status`, `snap`, `clip`, `siren on|off`, `history [n]`, `notify on|off`,
  `time YYYY-MM-DD HH:MM[:SS]`, `help` (không phân biệt hoa thường, cho phép `/` đầu).
- Node gửi mọi thông báo: 🚨 cảnh báo, 🛡🔓 armed, 🔊🔇 còi, 👁 hoạt động (throttle 1 tin/phút/loại, `notify off` tắt được), ⚠️✅ liên lạc UNO/CAM.
- Gửi qua hàng đợi (tối đa 4KB), nhả từng gói ≤20 byte mỗi 25ms, không cắt đôi ký tự UTF-8 (`utf8ChunkLen`).

## Quy ước sự kiện ↔ feature đồ án
- **Motion**: `PIR` → nếu armed & qua cooldown → `ALERT:MOTION` + 🚨 BLE; armed còn cooldown → `LOG:MOTION`; disarm → chỉ 👁 BLE (không ghi SD).
- **Lại gần**: `NEAR` → y hệt Motion với `ALERT:NEAR`/`LOG:NEAR`, dùng chung cooldown 60s (một người kích cả 2 cảm biến = 1 cảnh báo).
- **Lịch sử ra/vào**: cặp `PIR`/`DOOR` đúng thứ tự trong cửa sổ → `LOG:ENTER`/`LOG:EXIT` (luôn ghi).
- **Còi**: kèm `ALERT:*` khi armed → Node `BUZ:1` + hẹn 30s → `BUZ:0`.
