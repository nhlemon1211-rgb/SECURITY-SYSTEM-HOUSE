// Giao diện giữa các module firmware ESP32-CAM (bản rút gọn: không có sensor/siren cục bộ,
// trạng thái báo động + hướng ra/vào nằm ở NodeMCU, CAM chỉ cache để hiện status).
#pragma once
#include <Arduino.h>

#include <string>
#include <vector>

#include "core.h"

// main.cpp
String nowString();
bool isArmed();                 // cache từ Node (ARM:1/0)
bool sirenActive();             // cache từ Node — chỉ để hiện status
SensorState sensorState();      // bản sao trạng thái mới nhất từ dòng ST của Node
bool nodeOnline();
bool cameraOk();
void nodeSend(const char* s);   // gửi 1 dòng sang NodeMCU (Serial2)
void userMsg(const String& text);  // tin cho người dùng: MSG:<dòng> sang Node → BLE điện thoại (tách theo \n)

// camera.cpp
bool cameraInit();

// storage.cpp
bool storageInit();
bool storageOk();
void storageAppendLog(const std::string& line);
String storageSavePhoto(const String& prefix);  // chụp + lưu, trả path hoặc ""
bool storageWrite(const String& path, const uint8_t* data, size_t len);
bool storageRead(const String& path, std::vector<uint8_t>& out);
std::vector<std::string> storageHistory(size_t n);

// media.cpp (non-blocking: đẩy hàng đợi cho task media, kết quả báo qua userMsg)
void mediaStart();
bool mediaAlertClip(const char* reason);  // ALERT: quay clip vào SD (ảnh đã chụp trong logEvent)
bool mediaSnap();                         // SNAP: chụp 1 ảnh vào SD
bool mediaClip();                         // CLIP: quay clip vào SD; false nếu đang có clip khác
