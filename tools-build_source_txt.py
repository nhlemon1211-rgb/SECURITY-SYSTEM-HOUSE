"""Gộp mã nguồn bản Bluetooth thành 1 file txt nộp báo cáo (theo form source.txt mẫu của lớp).
Ra: docs/SOURCE-BAO-CAO.txt. Chỉ gồm file thật sự được build cho 3 board (không có secrets).
Chạy: python3 tools/build_source_txt.py"""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "SOURCE-BAO-CAO.txt"
BAR = "// " + "=" * 69

FILES = [
    ("include/config.h", "Tham số chung cho ESP32-CAM; vài hằng số cũ của bản Telegram/S3 không còn dùng"),
    ("include/pir_filter.h", "Bộ lọc nhiễu cảm biến PIR, dùng cho Arduino UNO"),
    ("lib/core/src/core.h", "Thư viện logic dùng chung: báo động, ra/vào, giao thức UART — phần khai báo"),
    ("lib/core/src/core.cpp", "Thư viện logic dùng chung — phần cài đặt, có kiểm thử tự động"),
    ("firmware/uno/src/main.cpp", "Code nạp cho Arduino UNO: PIR, siêu âm SRF05, còi, LCD 1602"),
    ("firmware/nodemcu/src/main.cpp", "Code nạp cho NodeMCU-32: bộ não báo động + Bluetooth"),
    ("firmware/cam/src/app.h", "ESP32-CAM: giao diện giữa các module"),
    ("firmware/cam/src/camera.cpp", "ESP32-CAM: khởi tạo camera OV3660"),
    ("firmware/cam/src/storage.cpp", "ESP32-CAM: thẻ microSD — lịch sử, ảnh, clip"),
    ("firmware/cam/src/media.cpp", "ESP32-CAM: chụp ảnh, quay clip AVI vào thẻ SD"),
    ("firmware/cam/src/main.cpp", "Code nạp cho ESP32-CAM: nhận lệnh từ NodeMCU, ghi lịch sử, trả lời truy vấn"),
]

parts = []
for i, (rel, desc) in enumerate(FILES, 1):
    name = rel.replace("/src/", "/").replace("firmware/", "")  # uno/main.cpp, cam/main.cpp… tránh 3 file cùng tên
    body = (ROOT / rel).read_text(encoding="utf-8").rstrip("\n")
    parts.append(f"{BAR}\n// FILE {i}: {name} ({desc})\n// Đường dẫn trong repo: {rel}\n{BAR}\n{body}\n")
OUT.write_text("\n\n".join(parts), encoding="utf-8")
print("OK", OUT, len(FILES), "file")
