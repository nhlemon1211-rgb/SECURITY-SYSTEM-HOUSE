// Tham số chỉnh được.
#pragma once

#define TZ_INFO           "ICT-7"          // UTC+7
#define NTP1              "pool.ntp.org"
#define NTP2              "time.google.com"

#define ALERT_COOLDOWN_MS 60000            // 1 cảnh báo / phút
#define SIREN_DURATION_MS 30000            // còi tự tắt sau 30s
#define REED_DEBOUNCE_MS  50

#define CLIP_SECONDS      10
#define CLIP_FRAME_MS     100              // ~10 fps
#define CLIP_BUF_BYTES    (3 * 1024 * 1024)  // PSRAM; ESP32-CAM chỉ có 4093KB nên 4MB thì ps_malloc luôn lỗi

#define HISTORY_WEB_LINES 100
#define TG_POLL_MS        1500

#define NODE_TIMEOUT_MS   5000             // không nghe NodeMCU quá lâu → báo mất liên lạc
#define NOTIFY_MIN_MS     60000            // mỗi loại thông báo thường tối đa 1 tin/phút
#define ACTIVITY_ITEMS    50               // số sự kiện giữ trong RAM cho dashboard
