# REHEARSAL: esp32-cam

Gold đã copy: `device-pair` (bố cục), `telegram` (điện thoại).
Nguồn số liệu: log + thẻ SD lần test firmware 2026-11-02.
- PIR kích 21:27:50, còi 21:27:51 → tự tắt 21:28:21, ảnh HTTP 200 sau 9,0s, clip HTTP 200 sau 153s, `/disarm` 21:49:33.
- Ảnh: `/img/MOTION_1793629670_959.jpg` trên thẻ SD và 1 khung `/capture` lúc không có vật. IP, siêu âm 71cm, WiFi -56 dBm từ `/api/state`.
Không từ log:
- **Dòng "Có người đi vào" 21:05:31 là minh hoạ** (W yêu cầu giữ luồng ra/vào): chưa có `ENTER` thật. Dòng "đi ra" 21:05:46 có trong log, nhưng nhiều khả năng là báo giả do vật cố định trước SRF05.
- Tên `clip_1793629684.avi` tính từ log, sai số ±1s. Giờ gửi tin còi (21:28) suy từ thứ tự xử lý, không có log riêng.
- Clock nhảy theo mốc thật, phát nhanh hơn thực tế.
Build: `node demo/build.mjs <bản copy skill stageshow đã npm install>`.
