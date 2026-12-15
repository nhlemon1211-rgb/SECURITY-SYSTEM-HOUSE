#!/usr/bin/env bash
# Xuất firmware PlatformIO (firmware/{uno,nodemcu,cam}) thành 3 sketch Arduino IDE trong arduino/.
# Nguồn chính vẫn là firmware/ + lib/core + include/. arduino/ là bản sinh ra (gitignore): sửa ở đó sẽ mất.
# Chạy: tools/export_arduino.sh   → arduino/ + arduino-sketches.zip
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=arduino
rm -rf "$OUT" arduino-sketches.zip && mkdir -p "$OUT"

# <tên sketch> <thư mục src> <ghi chú cho .ino> <header chung...>
# Arduino IDE bắt buộc có <tên>.ino. main.cpp giữ nguyên (compile y hệt PlatformIO),
# .ino chỉ là trang bìa ghi cách chọn board + thư viện.
sketch() {
  local name=$1 src=$2 note=$3; shift 3
  local d="$OUT/$name"; mkdir -p "$d"
  cp "$src"/* "$d/"
  for f in "$@"; do cp "$f" "$d/"; done
  { echo "// $name — xuất từ repo esp32-security-cam ($src)."
    echo "// Code chính ở tab main.cpp (setup/loop nằm trong đó). File này cố ý để trống."
    echo "//"
    printf '%s\n' "$note" | sed 's|^|// |'
  } > "$d/$name.ino"
}

sketch secam_uno firmware/uno/src \
"Board: Arduino Uno (gói Arduino AVR Boards).
Thư viện: LiquidCrystal (có sẵn trong IDE). SoftwareSerial có sẵn.
Bản demo 1 board: thêm '#define STANDALONE_DEMO' lên đầu main.cpp." \
  include/pir_filter.h

sketch secam_nodemcu firmware/nodemcu/src \
"Board: ESP32 Dev Module (gói esp32 by Espressif, bản 2.0.17 — giống PlatformIO espressif32@6.9.0).
Thư viện: EspSoftwareSerial 8.1.0 (Library Manager).
Upload Speed: 115200 (CH340 trên macOS rớt byte ở tốc độ cao)." \
  lib/core/src/core.h lib/core/src/core.cpp

sketch secam_cam firmware/cam/src \
"Board: AI Thinker ESP32-CAM (gói esp32 by Espressif, bản 2.0.17).
Partition Scheme: Huge APP (3MB No OTA/1MB SPIFFS). PSRAM: Enabled.
Không cần thư viện ngoài, không WiFi/secrets (điều khiển qua BLE ở NodeMCU)." \
  include/config.h lib/core/src/core.h lib/core/src/core.cpp


(cd "$OUT" && zip -qr ../arduino-sketches.zip .)
echo "OK: $OUT/ + arduino-sketches.zip"
