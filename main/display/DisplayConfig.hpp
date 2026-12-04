#pragma once

#include <cstdint>
#include <lvgl.h>

class DisplayConfig {
 public:
  static constexpr int kWidth = 320;
  static constexpr int kHeight = 240;

  static constexpr int kPinCs = 14;
  static constexpr int kPinRst = 13;
  static constexpr int kPinDc = 12;
  static constexpr int kPinMosi = 11;
  static constexpr int kPinClk = 10;
  static constexpr int kPinMiso = 46;
  static constexpr int kPinBacklight = -1;

  static constexpr uint32_t kFullScreenBufferSize =
      static_cast<uint32_t>(kWidth) * kHeight * (LV_COLOR_DEPTH / 8);
};
