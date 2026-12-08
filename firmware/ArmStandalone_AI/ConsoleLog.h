// ConsoleLog.h - Serial output that also keeps the last lines for the web panel.
#pragma once
#include <Arduino.h>

// Serial output that is also kept for the web panel (last lines)
class Tee : public Print {
 public:
  static const int kLines = 10, kLen = 120;
  char lines[kLines][kLen];
  uint32_t seq = 0;
  size_t write(uint8_t c) override {
    Serial.write(c);
    if (c == '\r') return 1;
    if (c == '\n') {
      cur_[len_] = 0;
      if (len_ > 0) { memcpy(lines[seq % kLines], cur_, len_ + 1); seq++; }
      len_ = 0;
      return 1;
    }
    if (len_ < kLen - 1) cur_[len_++] = (char)c;
    return 1;
  }
  size_t write(const uint8_t* b, size_t n) override { for (size_t i = 0; i < n; i++) write(b[i]); return n; }
 private:
  char cur_[kLen];
  int len_ = 0;
};
