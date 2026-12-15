// Giao diện giữa các module firmware.
#pragma once
#include <Arduino.h>

#include <string>
#include <vector>

#include "core.h"

// main.cpp
void handleEvent(EventType t);  // thread-safe; gọi từ loop hoặc task Telegram
bool isArmed();
bool doorIsOpen();
String nowString();
extern volatile bool g_streamPaused;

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

// sensors.cpp
void sensorsInit();
void sensorsLoop();

// siren.cpp
void sirenInit();
void sirenOn();
void sirenOff();
void sirenLoop();
bool sirenActive();

// telegram.cpp
void telegramStart();
void telegramAlert(EventType cause);

// web.cpp
void webStart();
