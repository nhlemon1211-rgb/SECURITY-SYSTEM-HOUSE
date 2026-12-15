// Chống dội PIR: mức chỉ đổi khi tín hiệu giữ nguyên stableMs; 2 lần báo cách nhau tối thiểu minGapMs.
// Header riêng, không dùng std, để UNO (AVR) và test native cùng include.
#pragma once
#include <stdint.h>

class PirFilter {
 public:
  PirFilter(uint32_t stableMs, uint32_t minGapMs) : stableMs_(stableMs), minGapMs_(minGapMs) {}

  // Trả true đúng 1 lần cho mỗi cạnh lên được chấp nhận.
  bool update(bool raw, uint32_t now) {
    if (raw != raw_ || !seen_) {
      raw_ = raw;
      changedAt_ = now;
      seen_ = true;
    }
    if (raw_ == level_ || now - changedAt_ < stableMs_) return false;
    level_ = raw_;
    if (!level_ || (fired_ && now - lastFire_ < minGapMs_)) return false;
    fired_ = true;
    lastFire_ = now;
    return true;
  }

  bool level() const { return level_; }

 private:
  uint32_t stableMs_, minGapMs_;
  uint32_t changedAt_ = 0, lastFire_ = 0;
  bool raw_ = false, level_ = false, seen_ = false, fired_ = false;
};
