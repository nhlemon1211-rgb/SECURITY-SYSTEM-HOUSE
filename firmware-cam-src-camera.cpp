// Camera ESP32-CAM AI-Thinker (OV3660). Pin: arduino-esp32 CameraWebServer camera_pins.h
// (CAMERA_MODEL_AI_THINKER). Giống firmware/cam v0 đã verify chụp VGA OK.
#include <esp_camera.h>

#include "app.h"

bool cameraInit() {
  camera_config_t c = {};
  c.pin_pwdn = 32;
  c.pin_reset = -1;
  c.pin_xclk = 0;
  c.pin_sccb_sda = 26;
  c.pin_sccb_scl = 27;
  c.pin_d7 = 35;
  c.pin_d6 = 34;
  c.pin_d5 = 39;
  c.pin_d4 = 36;
  c.pin_d3 = 21;
  c.pin_d2 = 19;
  c.pin_d1 = 18;
  c.pin_d0 = 5;
  c.pin_vsync = 25;
  c.pin_href = 23;
  c.pin_pclk = 22;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_VGA;
  c.jpeg_quality = 12;
  c.fb_count = psramFound() ? 2 : 1;
  c.fb_location = psramFound() ? CAMERA_FB_IN_PSRAM : CAMERA_FB_IN_DRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;

  esp_err_t err = esp_camera_init(&c);
  if (err != ESP_OK) {
    Serial.printf("[cam] init lỗi 0x%x — kiểm tra cáp camera / nguồn\n", err);
    return false;
  }
  sensor_t* s = esp_camera_sensor_get();
  uint16_t pid = s ? s->id.PID : 0;
  Serial.printf("[cam] OK, sensor PID=0x%04x %s\n", pid, pid == 0x3660 ? "(OV3660 ✓)" : "(?)");
  if (s) {
    s->set_saturation(s, 1);   // OV3660 ảnh hơi ám xanh → tăng nhẹ saturation
    s->set_whitebal(s, 1);
    s->set_awb_gain(s, 1);
  }
  return true;
}
