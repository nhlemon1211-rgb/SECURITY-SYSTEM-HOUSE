// Pin map theo board. Nguồn (đã verify 2026-10-29):
// - Camera: espressif/arduino-esp32 CameraWebServer/camera_pins.h (CAMERA_MODEL_XIAO_ESP32S3 / _ESP32S3_EYE)
// - SD XIAO: wiki.seeedstudio.com/xiao_esp32s3_sense_filesystem (CS=21, SCK7/MISO8/MOSI9)
// - SD Freenove: Freenove_ESP32_S3_WROOM_Board Sketch_07.3 sd_read_write.h (SD_MMC CMD38/CLK39/D0 40)
// - XIAO D0..D10: arduino-esp32 variants/XIAO_ESP32S3/pins_arduino.h
#pragma once

#if defined(BOARD_XIAO_S3)
#define PWDN_GPIO_NUM  -1
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM  10
#define SIOD_GPIO_NUM  40
#define SIOC_GPIO_NUM  39
#define Y9_GPIO_NUM    48
#define Y8_GPIO_NUM    11
#define Y7_GPIO_NUM    12
#define Y6_GPIO_NUM    14
#define Y5_GPIO_NUM    16
#define Y4_GPIO_NUM    18
#define Y3_GPIO_NUM    17
#define Y2_GPIO_NUM    15
#define VSYNC_GPIO_NUM 38
#define HREF_GPIO_NUM  47
#define PCLK_GPIO_NUM  13

#define SD_USE_SPI 1
#define SD_CS_PIN  21  // dùng chung với LED_BUILTIN → không dùng LED

#define PIN_PIR   1  // D0
#define PIN_REED  2  // D1  (D2=GPIO3 là strapping pin → bỏ qua)
#define PIN_SIREN 4  // D3

#elif defined(BOARD_FREENOVE_S3)
#define PWDN_GPIO_NUM  -1
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM  15
#define SIOD_GPIO_NUM  4
#define SIOC_GPIO_NUM  5
#define Y2_GPIO_NUM    11
#define Y3_GPIO_NUM    9
#define Y4_GPIO_NUM    8
#define Y5_GPIO_NUM    10
#define Y6_GPIO_NUM    12
#define Y7_GPIO_NUM    18
#define Y8_GPIO_NUM    17
#define Y9_GPIO_NUM    16
#define VSYNC_GPIO_NUM 6
#define HREF_GPIO_NUM  7
#define PCLK_GPIO_NUM  13

#define SD_USE_SPI 0
#define SD_MMC_CMD 38
#define SD_MMC_CLK 39
#define SD_MMC_D0  40

// Chân trống không trùng camera/SD/WS2812(GPIO48) — đối chiếu silkscreen trước khi cắm.
#define PIN_PIR   1
#define PIN_REED  2
#define PIN_SIREN 14

#else
#error "Chọn board: -DBOARD_XIAO_S3 hoặc -DBOARD_FREENOVE_S3"
#endif

// Mức logic
#define SIREN_ACTIVE_HIGH 1  // gate MOSFET / IN relay kích mức cao
#define REED_OPEN_LEVEL   HIGH  // MC-38: nam châm xa (cửa mở) → tiếp điểm hở → pull-up kéo HIGH
