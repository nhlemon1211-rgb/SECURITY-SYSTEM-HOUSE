#!/usr/bin/env python3
"""Gộp firmware 3 board (firmware/{uno,nodemcu,cam} + lib/core + include/) thành 1 sketch Arduino IDE.

Ra: arduino/secam_all/secam_all.ino (bản sinh ra, gitignore như arduino/). Nguồn chính vẫn là firmware/.
Chọn code theo board đang chọn trong IDE (macro lấy từ boards.txt esp32 2.0.17 + avr):
  Arduino Uno                    -> ARDUINO_AVR_UNO              -> code UNO
  AI Thinker ESP32-CAM           -> ESP32 + BOARD_HAS_PSRAM       -> code CAM
  ESP32 Dev Module (PSRAM tắt)   -> ESP32, không BOARD_HAS_PSRAM  -> code NodeMCU
Cả 2 board ESP32 đều là ARDUINO_ESP32_DEV nên phân biệt bằng PSRAM; ép tay bằng SECAM_ROLE.
Chạy: python3 tools/make_single_ino.py
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "arduino" / "secam_all" / "secam_all.ino"

ROLES = [
    ("SECAM_UNO", "Arduino UNO — nút 5V: PIR, SRF05, còi, LCD", [
        "include/pir_filter.h",
        "firmware/uno/src/main.cpp",
    ]),
    ("SECAM_NODE", "NodeMCU-32 — bộ não: FSM, BLE/BT, 2 UART", [
        "lib/core/src/core.h",
        "lib/core/src/core.cpp",
        "firmware/nodemcu/src/main.cpp",
    ]),
    ("SECAM_CAM", "ESP32-CAM — camera, SD (không WiFi; người dùng qua BLE ở NodeMCU)", [
        "include/config.h",
        "lib/core/src/core.h",
        "lib/core/src/core.cpp",
        "firmware/cam/src/app.h",
        "firmware/cam/src/camera.cpp",
        "firmware/cam/src/storage.cpp",
        "firmware/cam/src/media.cpp",
        "firmware/cam/src/main.cpp",
    ]),
]

HEADER = """\
// ============================================================================
//  ESP32 Security Cam — 1 file cho cả 3 board (sinh từ repo esp32-security-cam).
//  Không có secrets (bỏ WiFi/Telegram 2026-11-13). Điều khiển qua app Android "Serial Bluetooth
//  Terminal" → module BLE "HC-05" ở NodeMCU. Logic sửa trong firmware/ rồi chạy lại tools/make_single_ino.py.
//
//  Chọn board trong Tools > Board, IDE tự lấy đúng phần code:
//    Arduino Uno                 -> phần UNO   (gói Arduino AVR Boards)
//    ESP32 Dev Module            -> phần NODE  (gói esp32 2.0.17, PSRAM: Disabled — bật PSRAM
//                                   sẽ ra phần CAM; ESP32-CAM chọn nhầm Dev Module sẽ ra phần NODE)
//    AI Thinker ESP32-CAM        -> phần CAM   (gói esp32 2.0.17,
//                                   Partition Scheme: Huge APP (3MB No OTA/1MB SPIFFS))
//  Thư viện (Library Manager): EspSoftwareSerial 8.1.0. LiquidCrystal có sẵn.
//  Ép tay 1 phần: bỏ comment 1 dòng dưới.
// ============================================================================
// #define SECAM_ROLE SECAM_UNO   // hoặc SECAM_NODE / SECAM_CAM

// Arduino.h tường minh: file đã có #include <Arduino.h> nên IDE KHÔNG tự chèn ở đầu nữa,
// mà prototype IDE tự sinh (đặt trước hàm đầu tiên) cần Print/Stream/String.
#include <Arduino.h>

#define SECAM_UNO  1
#define SECAM_NODE 2
#define SECAM_CAM  3

#ifndef SECAM_ROLE
#if defined(ARDUINO_AVR_UNO)
#define SECAM_ROLE SECAM_UNO
#elif defined(ARDUINO_ARCH_ESP32) && defined(BOARD_HAS_PSRAM)
#define SECAM_ROLE SECAM_CAM
#elif defined(ARDUINO_ARCH_ESP32)
#define SECAM_ROLE SECAM_NODE
#else
#error "Board không hỗ trợ: chọn Arduino Uno, ESP32 Dev Module hoặc AI Thinker ESP32-CAM"
#endif
#endif
"""

LOCAL_INCLUDE = re.compile(r'^\s*#include\s+"[^"]+"\s*$')
PRAGMA_ONCE = re.compile(r"^\s*#pragma\s+once\s*$")
SYS_INCLUDE = re.compile(r"^\s*#include\s+<[^>]+>\s*$")


def body(rel: str) -> str:
    lines = (ROOT / rel).read_text(encoding="utf-8").splitlines()
    kept = [l for l in lines if not (LOCAL_INCLUDE.match(l) or PRAGMA_ONCE.match(l) or SYS_INCLUDE.match(l))]
    return "\n".join(kept).rstrip() + "\n"


def main() -> None:
    parts = [HEADER]
    for macro, title, files in ROLES:
        parts.append(f"\n// {'#' * 76}\n// {title}\n// {'#' * 76}\n#if SECAM_ROLE == {macro}\n")
        # Mọi #include <...> của khối lên đầu khối: IDE chèn prototype trước hàm đầu tiên của khối,
        # prototype dùng kiểu thư viện (esp_err_t, WiFiClientSecure...) nên include phải đứng trước.
        incs = []
        for rel in files:
            for l in (ROOT / rel).read_text(encoding="utf-8").splitlines():
                if SYS_INCLUDE.match(l) and l.strip() not in incs:
                    incs.append(l.strip())
        parts.append("\n".join(incs) + "\n")
        for rel in files:
            parts.append(f"\n// ---- {rel} " + "-" * max(4, 70 - len(rel)) + "\n")
            parts.append(body(rel))
        parts.append(f"\n#endif  // {macro}\n")
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text("".join(parts), encoding="utf-8")
    print(f"OK: {OUT.relative_to(ROOT)} ({sum(1 for _ in OUT.open(encoding='utf-8'))} dòng)")


if __name__ == "__main__":
    main()
