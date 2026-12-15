---
marp: true
title: Hệ thống Camera An ninh ESP32
paginate: true
---

> ⚠️ Dàn ý cũ (bản Telegram, 2026-10-31). Bản hiện hành: `THUYET-TRINH.pptx` (sinh từ `tools/build_pptx.js`) + lời nói `LOI-THUYET-TRINH.md` (bản Bluetooth 2026-11-13).

# Hệ thống Camera An ninh ESP32

**Đồ án** — Giám sát & báo động gia đình
3 vi điều khiển · cảm biến · Telegram làm "app"

> Điều khiển từ xa qua Internet (Telegram) và tại chỗ (Bluetooth)

---

## Mục tiêu — 6 chức năng

1. **Giám sát video trực tiếp** (trong/ngoài nhà)
2. **Phát hiện chuyển động** người/vật
3. **Gửi ảnh/clip** khi có xâm nhập
4. **Còi báo động** khi xâm nhập
5. **Xem từ xa** qua Internet
6. **Lịch sử ra/vào** nhà

---

## Kiến trúc — 3 board, mỗi board một vai

```mermaid
flowchart LR
  subgraph UNO["Arduino UNO — nút cảm biến 5V"]
    PIR[PIR HC-SR501]
    SRF[Siêu âm HY-SRF05]
    LCD[LCD 1602]
    COI[Còi + transistor]
  end
  subgraph NODE["NodeMCU-32 — bộ điều khiển (não)"]
    FSM[FSM arm/disarm<br/>+ hướng ra/vào]
    BLE[Bluetooth HC-05]
  end
  subgraph CAM["ESP32-CAM — camera + mạng"]
    OV[OV3660 + PSRAM]
    WIFI[WiFi + Telegram + Web]
    SD[Thẻ SD]
  end
  PHONE[📱 Điện thoại]
  TG[(Telegram)]

  PIR & SRF --> UNO
  UNO <-->|UART 9600| NODE
  NODE <-->|UART 115200| CAM
  PHONE <-->|BLE| BLE
  CAM <-->|Internet| TG
  CAM --- WIFI
```

- **UNO** = nút 5V: đọc cảm biến, kêu còi, hiện LCD
- **NodeMCU-32** = não: logic báo động, nhận lệnh Bluetooth
- **ESP32-CAM** = camera + WiFi + Telegram + lưu SD

---

## Nguyên lý vận hành — luồng báo động

```mermaid
sequenceDiagram
  participant S as Cảm biến (UNO)
  participant N as NodeMCU (não)
  participant C as ESP32-CAM
  participant T as Telegram
  S->>N: PIR phát hiện chuyển động
  N->>N: Đang ARMED? + chống spam (cooldown)
  N->>S: Bật còi (BUZ)
  N->>C: ALERT:MOTION
  C->>C: Chụp ảnh + quay clip (PSRAM)
  C->>T: 🚨 Gửi ảnh + clip cảnh báo
  C->>C: Ghi events.csv (SD) kèm giờ
```

Khi **DISARMED**: chỉ ghi nhật ký, không báo động.

---

## Chức năng ① ② — Video & Phát hiện chuyển động

- **Video trực tiếp:** ESP32-CAM phát luồng MJPEG (`:81/stream`), trang web `:80`.
- **Phát hiện chuyển động:** PIR HC-SR501 trên UNO → cạnh lên = "có người".
  - Biến trở **Time/Sensitivity** chỉnh độ nhạy & thời gian giữ.
- **Hướng ra/vào:** suy từ **thứ tự** 2 cảm biến:
  SRF05 (khung cửa) → PIR = **VÀO**; PIR → SRF05 = **RA**.

---

## Chức năng ③ ④ — Gửi ảnh/clip & Còi

- **Ảnh/clip khi xâm nhập:** CAM chụp JPEG + quay clip MJPEG (AVI) vào PSRAM
  → gửi Telegram (multipart, chunk 4KB) + lưu SD.
- **Còi báo động:** UNO điều khiển còi qua **transistor S8050**:
  - Chuyển động → **bíp nhanh dồn dập**; vật ≤10cm (SRF05) → **bíp chậm**.
  - Tự tắt sau 30s; chốt an toàn 60s phòng mất kết nối.

---

## Chức năng ⑤ ⑥ — Xem từ xa & Lịch sử

- **Xem từ xa:** Telegram bot của đồ án — lệnh ở bất cứ đâu:
  `/arm /disarm /status /snap /clip /siren /history`.
  Live qua **Cloudflare Tunnel** (không mở port router).
- **Lịch sử ra/vào:** mỗi sự kiện ghi `events.csv` trên SD (giờ NTP + ảnh)
  → xem qua `/history` hoặc trang `/log`.

---

## Công nghệ & an toàn

- **Firmware:** PlatformIO, Arduino framework; logic lõi tách riêng (`lib/core`) **test tự động 17/17**.
- **Giao tiếp 3 board:** UART line-based (xem `docs/PROTOCOL.md`); chia áp 5V→3.3V.
- **Điều khiển:** Telegram (Internet) · Bluetooth BLE (tại chỗ) · USB (dev).
- **An toàn phần cứng:** GPIO12 strapping (ESP32-CAM), ngưỡng logic 3.3V/5V, GND chung bắt buộc.

---

## Trạng thái & Demo

| Chức năng | Trạng thái |
|---|---|
| Camera chụp ảnh + gửi Telegram | ✅ chạy (CAM) |
| Phát hiện chuyển động → còi | ✅ chạy (UNO) |
| Cảnh báo cận cảnh (siêu âm) → còi | ✅ chạy (UNO) |
| Điều khiển arm/disarm (FSM) | ✅ chạy (NodeMCU) |
| Ghép liền 3 board (UART) | 🔧 đang hoàn thiện |
| Stream/clip/history đầy đủ | 🔧 đang hoàn thiện |

> Sơ đồ đấu dây: bản vẽ trực quan **`docs/wiring.html`**; chi tiết chân + nguồn datasheet **`docs/WIRING.md`**.

---

# Cảm ơn

**Camera An ninh ESP32** — giám sát, cảnh báo, điều khiển từ xa
Mã nguồn + tài liệu: repo `esp32-security-cam`
