#include "lvgl/LvglDisplay.hpp"

#include "esp_attr.h"
#include "esp_log.h"

EXT_RAM_BSS_ATTR uint8_t LvglDisplay::buffer1Data_[LvglDisplay::kBufferSize]
    __attribute__((aligned(32)));
EXT_RAM_BSS_ATTR uint8_t LvglDisplay::buffer2Data_[LvglDisplay::kBufferSize]
    __attribute__((aligned(32)));

void LvglDisplay::flushCallback(lv_display_t* display, const lv_area_t* area, uint8_t* pixelMap) {
  auto* self = static_cast<LvglDisplay*>(lv_display_get_user_data(display));
  if (self == nullptr) {
    lv_display_flush_ready(display);
    return;
  }

  const uint32_t width = area->x2 - area->x1 + 1;
  const uint32_t height = area->y2 - area->y1 + 1;

  if (self->lcd_.getStartCount() == 0) {
    self->lcd_.waitDMA();
  }

  self->lcd_.startWrite();
  self->lcd_.pushImageDMA(area->x1, area->y1, width, height,
      reinterpret_cast<lgfx::rgb565_t*>(pixelMap));
  self->lcd_.endWrite();

  lv_display_flush_ready(display);
}

bool LvglDisplay::init() {
  if (!lcd_.init()) {
    ESP_LOGE(kTag, "LCD init failed!");
    return false;
  }

  lcd_.initDMA();
  lcd_.setRotation(0);
  lcd_.setBrightness(255);
  lcd_.setColorDepth(LV_COLOR_DEPTH);

  lv_init();

  display_ = lv_display_create(DisplayConfig::kWidth, DisplayConfig::kHeight);
  if (display_ == nullptr) {
    ESP_LOGE(kTag, "Failed to create LVGL display");
    return false;
  }

  lv_draw_buf_init(&drawBuffer1_, DisplayConfig::kWidth, DisplayConfig::kHeight / 10,
      LV_COLOR_FORMAT_RGB565, 0, buffer1Data_, kBufferSize);
  lv_draw_buf_init(&drawBuffer2_, DisplayConfig::kWidth, DisplayConfig::kHeight / 10,
      LV_COLOR_FORMAT_RGB565, 0, buffer2Data_, kBufferSize);

  lv_display_set_user_data(display_, this);
  lv_display_set_flush_cb(display_, flushCallback);
  lv_display_set_draw_buffers(display_, &drawBuffer1_, &drawBuffer2_);
  lv_display_set_render_mode(display_, LV_DISPLAY_RENDER_MODE_PARTIAL);

  return true;
}
