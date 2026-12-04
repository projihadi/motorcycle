#pragma once

#include <cstddef>
#include <cstdint>
#include <lvgl.h>

class TelemetryUI {
 public:
  TelemetryUI() = default;

  TelemetryUI(const TelemetryUI&) = delete;
  TelemetryUI& operator=(const TelemetryUI&) = delete;

  void init();
  void update(float leanDeg, float brakeG, float cornerG, float accelG);

 private:
  /* ---------- layout / tuning constants ---------- */
  static constexpr float kLeanBigOnDeg = 20.0f;
  static constexpr float kLeanBigOffDeg = 18.0f;
  static constexpr int kLeanMaxDeg = 60;
  static constexpr int kGMaxX100 = 150; /* 1.50 G full scale (value is G * 100) */
  static constexpr int kCenterY = 14;

  /* ---------- palette ---------- */
  static constexpr uint32_t kColorBackground = 0x0B0D12;
  static constexpr uint32_t kColorTrack = 0x1E222C;
  static constexpr uint32_t kColorTextDim = 0x7B8190;
  static constexpr uint32_t kColorTextMain = 0xF4F1EA;
  static constexpr uint32_t kColorLeanNormal = 0x5EEAD4; /* teal  */
  static constexpr uint32_t kColorLeanHigh = 0xFF9F1C;   /* amber */
  static constexpr uint32_t kColorBrake = 0xFF4D5A;      /* red   */
  static constexpr uint32_t kColorCorner = 0x7CC4FF;     /* blue  */

  /* ---------- fonts ---------- */
  static const lv_font_t* const kFontBig;
  static const lv_font_t* const kFontSmall;
  static const lv_font_t* const kFontCaption;

  /* ---------- helpers ---------- */
  static void stylePlain(lv_obj_t* obj);
  static lv_obj_t* makeArc(lv_obj_t* parent, int size, int width, uint32_t color);
  static void setTenths(char* buffer, size_t length, float value, bool withSign);
  static void demoTimerCallback(lv_timer_t* timer);

  lv_obj_t* createScreenAndTiles();
  void createLeanArc(lv_obj_t* parent);
  void createBrakeArc(lv_obj_t* parent);
  void createCornerArc(lv_obj_t* parent);
  void createCenterPanel(lv_obj_t* parent);

  /* ---------- widgets ---------- */
  lv_obj_t* leanArc_ = nullptr;
  lv_obj_t* brakeArc_ = nullptr;
  lv_obj_t* cornerArc_ = nullptr;
  lv_obj_t* leanValue_ = nullptr;
  lv_obj_t* leanCaption_ = nullptr;
  lv_obj_t* accelValue_ = nullptr;
  lv_obj_t* accelCaption_ = nullptr;
  bool leanDominant_ = false;
};
