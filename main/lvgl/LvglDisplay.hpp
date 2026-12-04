#pragma once

#include "display/DisplayConfig.hpp"
#include "display/LGFXCustom.hpp"

#include <cstdint>
#include <lvgl.h>

class LvglDisplay {
 public:
  LvglDisplay() = default;

  LvglDisplay(const LvglDisplay&) = delete;
  LvglDisplay& operator=(const LvglDisplay&) = delete;

  bool init();
  lv_display_t* display() const { return display_; }

  static constexpr uint32_t kBufferSize =
      (DisplayConfig::kWidth * DisplayConfig::kHeight * LV_COLOR_DEPTH / 8) / 10;

 private:
  static void flushCallback(lv_display_t* display, const lv_area_t* area,
                            uint8_t* pixelMap);

  static constexpr const char* kTag = "LvglDisplay";

  static uint8_t buffer1Data_[kBufferSize];
  static uint8_t buffer2Data_[kBufferSize];

  LGFXCustom lcd_;
  lv_display_t* display_ = nullptr;
  lv_draw_buf_t drawBuffer1_ = {};
  lv_draw_buf_t drawBuffer2_ = {};
};
