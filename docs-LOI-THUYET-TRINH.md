# Lời thuyết trình — Hệ thống Camera An ninh ESP32 (bản Bluetooth)

Bài nói khoảng 6–7 phút, đi theo 12 slide trong [`THUYET-TRINH.pptx`](THUYET-TRINH.pptx) (ghi chú người nói nằm sẵn trong từng slide).
Đoạn *in nghiêng* là ghi chú cho người nói, không đọc lên.
Thông số lấy từ firmware (`firmware/*/src/main.cpp`, `include/config.h`), bản Bluetooth 2026-11-13.

> ⚠️ Bản Bluetooth **chưa test trên board**. Sau khi test, cập nhật slide 10 "Kết quả" và mục 8 dưới đây theo kết quả thật.

---

## 1. Mở đầu (≈30 giây)

Kính chào thầy cô và các bạn. Nhóm em xin trình bày đồ án **Hệ thống Camera An ninh dùng ESP32**.

Ý tưởng: khi nhà không có ai, nếu có người lạ đi vào thì hệ thống phải **phát hiện**, **hú còi tại chỗ**,
**chụp ảnh và quay clip**, rồi **báo ngay lên điện thoại** của chủ nhà.

Hệ thống **không cần WiFi hay Internet**: điện thoại nói chuyện với hệ thống qua **Bluetooth**,
bằng một app terminal miễn phí trên Android. Chủ nhà gõ lệnh và nhận cảnh báo ngay trong app đó.

---

## 2. Sáu chức năng (≈30 giây)

1. **Phát hiện chuyển động** của người hoặc vật.
2. **Còi báo động** tại chỗ.
3. **Chụp ảnh và quay clip** khi có xâm nhập, lưu vào thẻ nhớ.
4. **Điều khiển bằng Bluetooth** từ điện thoại.
5. **Gửi cảnh báo lên điện thoại.**
6. Ghi **lịch sử ra vào** nhà.

*Nếu được hỏi:* bản trước dùng WiFi và Telegram, có xem video trực tiếp và điều khiển từ xa qua Internet.
Bản này bỏ WiFi để hệ thống chạy độc lập, không phụ thuộc mạng, nên không còn xem video trực tiếp
và chỉ điều khiển trong tầm Bluetooth.

---

## 3. Kiến trúc: ba board, mỗi board một vai (≈1 phút)

*Chỉ vào sơ đồ kiến trúc.*

- **Arduino UNO là "tay chân".** Chạy điện 5V, đọc cảm biến hồng ngoại **PIR** (bắt chuyển động của người)
  và cảm biến **siêu âm SRF05** đặt ở khung cửa. UNO điều khiển **còi** qua transistor và hiện trạng thái lên **LCD**.
- **NodeMCU-32 là "bộ não".** Nhận sự kiện từ UNO và quyết định: có báo động không, có hú còi không,
  người đó đi vào hay đi ra. NodeMCU giữ **module Bluetooth**: nhận lệnh từ điện thoại và **gửi mọi thông báo** lên điện thoại.
- **ESP32-CAM là "mắt và trí nhớ".** Camera OV3660, bộ nhớ PSRAM 4 MB, thẻ SD. Chụp ảnh, quay clip,
  ghi lịch sử, và trả lời khi chủ nhà hỏi trạng thái hay lịch sử.

*Vì sao tách ba board?* UNO chạy 5V hợp với cảm biến và còi; ESP32-CAM gần như hết chân GPIO vì camera
và thẻ SD đã chiếm. Tách vai thì mỗi board làm phần mình giỏi nhất, lỗi thì dễ khoanh vùng.

Ba board nói chuyện bằng **từng dòng chữ ngắn** qua dây UART: UNO gửi `PIR` khi thấy chuyển động,
Node gửi `BUZ:1` để bật còi, gửi `ALERT:MOTION` để camera chụp. Mỗi giây các board gửi "nhịp tim" cho nhau,
đứt dây là hệ thống biết và báo lên điện thoại.

---

## 4. Khi có người đột nhập: 6 bước (≈1 phút 30)

*Đây là phần quan trọng nhất, nói chậm.*

Giả sử chủ nhà đã bật báo động (lệnh `arm`) và có người bước vào:

1. **Phát hiện.** PIR bắt thân nhiệt người di chuyển, hoặc siêu âm thấy vật trong khoảng **20–30 cm**.
   UNO lọc nhiễu: tín hiệu phải giữ ổn định ít nhất 0,3 giây mới tính.
2. **Quyết định.** NodeMCU kiểm tra: đang bật báo động? Đã qua 60 giây từ lần báo trước?
   Hệ thống chỉ báo **một lần mỗi phút** để điện thoại không nhận hàng chục tin.
3. **Còi hú.** Tự tắt sau **30 giây**. Mất liên lạc giữa hai board thì UNO vẫn tự tắt sau 60 giây.
4. **Ghi hình.** Camera chụp ảnh, quay **clip 10 giây** vào PSRAM, lưu lên thẻ SD.
5. **Báo lên điện thoại.** NodeMCU gửi tin xâm nhập qua Bluetooth **ngay lập tức**, không chờ camera.
   Khi lưu xong, camera báo thêm **tên file** ảnh và clip. Camera có treo thì tin cảnh báo vẫn tới.
6. **Ghi lịch sử.** Mỗi sự kiện ghi vào file `events.csv` trên thẻ SD. Không có Internet nên
   **giờ do chủ nhà đặt** một lần bằng lệnh `time`.

---

## 5. Hai chế độ (≈30 giây)

- **BẬT báo động** (`arm`, khi đi vắng): còi hú, chụp ảnh + quay clip, gửi cảnh báo lên app, ghi thẻ SD.
- **TẮT báo động** (`disarm`, khi có người ở nhà): không hú còi, không chụp, chỉ báo "có hoạt động" bằng tin chữ.
  Lượt ra/vào vẫn được ghi lịch sử.

---

## 6. Biết người đi vào hay đi ra (≈45 giây)

Siêu âm đặt ở **khung cửa**, PIR đặt **trong phòng**.
- Siêu âm thấy trước, PIR thấy sau: **ĐI VÀO**.
- PIR thấy trước, siêu âm thấy sau: **ĐI RA**.

Hai sự kiện phải xảy ra trong vòng **4 giây** mới ghép thành một lượt. Logic này có **kiểm thử tự động** trên máy tính.

*Nói thật nếu được hỏi:* lúc test thật, chiều "đi ra" đã ghi được; chiều "đi vào" có lần PIR báo sau
4,3 giây, trễ hơn cửa sổ 4 giây, nên nhóm em còn đang chỉnh vị trí cảm biến.

---

## 7. Điều khiển bằng Bluetooth (≈1 phút)

*Nếu có điện thoại, mở app Serial Bluetooth Terminal cho mọi người xem.*

| Lệnh | Tác dụng |
|---|---|
| `arm` · `disarm` | Bật / tắt báo động |
| `status` | Trạng thái: báo động, còi, cảm biến, thẻ SD |
| `snap` · `clip` | Chụp ảnh / quay clip vào thẻ SD |
| `siren on` · `siren off` | Bật / tắt còi bằng tay |
| `history 10` | 10 sự kiện gần nhất trên thẻ SD |
| `notify on` · `notify off` | Bật / tắt thông báo thường (cảnh báo và lỗi liên lạc luôn gửi) |
| `time 2026-11-20 08:00` | Đặt giờ |

Kết nối: trong app chọn tab **Bluetooth LE**, chọn thiết bị **"HC-05"** (đây là module BLE, không tìm ở tab Bluetooth Classic).

*Giới hạn, nói thật:* chỉ dùng trong tầm Bluetooth, và hiện **chưa có mật khẩu lệnh**: ai ở gần kết nối được
cũng ra lệnh được. Hướng cải tiến là thêm mã PIN cho lệnh.

---

## 8. Kỹ thuật và an toàn (≈45 giây)

- Firmware viết bằng **PlatformIO**. Logic báo động, hẹn giờ còi, ra/vào, đọc giờ, cắt gói Bluetooth
  được tách riêng và **kiểm thử tự động** (37 bài test) trên máy tính trước khi nạp.
- **UNO chạy 5V, hai board ESP32 chạy 3,3V**: tín hiệu từ UNO đi qua **cầu chia áp**. Ba board **nối chung GND**.
- **Chân IO12** của ESP32-CAM là chân cấu hình lúc khởi động. Bị kéo lên cao thì camera mất PSRAM, không quay được clip.
- **Bluetooth LE gửi mỗi lần tối đa 20 byte.** Chữ tiếng Việt có dấu chiếm 2–3 byte, emoji 4 byte; cắt bừa
  sẽ ra chữ lỗi. Firmware xếp tin vào hàng đợi và cắt đúng ranh giới chữ.

---

## 9. Kết quả (≈45 giây)

Đã chạy thật trên board: ba board liên lạc hai chiều; còi, PIR, siêu âm; chụp ảnh, quay clip, lịch sử lên
thẻ SD; module Bluetooth gửi nhận hai chiều. Bản firmware Bluetooth qua **37/37** kiểm thử tự động.

Còn phải làm: nạp bản Bluetooth lên board và test bằng app Android; chiều "đi vào"; LCD hiện ký tự lạ
lúc còi hú (cần tụ lọc nguồn).

---

## 10. Demo (≈2 phút)

*Chuẩn bị trước:* điện thoại đã kết nối "HC-05", đã gõ `time …` đặt giờ, thẻ SD đã cắm. UNO chờ 30 giây
sau khi cấp nguồn mới báo cảm biến.

`status` → `arm` → vẫy tay trước PIR → còi hú, app nhận tin cảnh báo rồi tên file ảnh → `disarm`.
Ảnh và clip xem lại từ thẻ SD sau demo.

---

## 11. Kết (≈15 giây)

Với ba board giá rẻ, hai cảm biến và một module Bluetooth, nhóm em đã làm được hệ thống
**phát hiện – cảnh báo – ghi bằng chứng – điều khiển bằng điện thoại**, chạy độc lập không cần Internet.
Nhóm em xin cảm ơn thầy cô và các bạn đã lắng nghe. Mời mọi người đặt câu hỏi.

---

## Câu hỏi hay gặp (chuẩn bị sẵn)

- **Sao không dùng một board?** ESP32-CAM gần như hết chân trống; UNO hợp với cảm biến và còi 5V. Tách ra thì lỗi dễ khoanh vùng.
- **Sao bỏ WiFi?** Hệ thống chạy độc lập, không phụ thuộc mạng nhà hay Internet. Đổi lại không còn xem video trực tiếp và chỉ điều khiển trong tầm Bluetooth.
- **Có báo giả không?** PIR có thể báo giả do nhiệt. Firmware lọc nhiễu (ổn định 0,3 giây, hai lần báo cách ít nhất 5 giây) và giới hạn 1 cảnh báo mỗi phút. Cải tiến: so hai khung hình camera.
- **Người lạ điều khiển được không?** Hiện ai kết nối được module đều ra lệnh được; hướng cải tiến là mã PIN cho lệnh.
- **Xem ảnh, clip ở đâu?** Tháo thẻ SD cắm máy tính; clip dạng AVI mở bằng VLC.
- **Mất điện thì sao?** Trạng thái bật/tắt báo động được giữ, nhưng phải đặt lại giờ bằng lệnh `time`.
