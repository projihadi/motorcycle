#include "ui/TelemetryUI.hpp"

#include "display/DisplayConfig.hpp"

#include <cmath>
#include <cstdio>

/* ---------------------------------------------------------------------
 * Concentric lean-angle dashboard (MotoGP style)
 *
 *   outer ring  : lean angle  (-60..+60 deg, fills left/right from top)
 *   inner left  : braking G   (0..1.50 G, fills bottom -> top)
 *   inner right : cornering G (0..1.50 G, fills bottom -> top)
 *   center      : lean angle (top) / acceleration (bottom)
 *
 * Text priority rule:
 *   |lean| > 20 deg  -> lean text is the BIG one
 *   otherwise        -> acceleration text is the BIG one
 * (with a small hysteresis so it doesn't flicker around 20 deg)
 *
 * Fonts: needs LV_FONT_MONTSERRAT_14 and LV_FONT_MONTSERRAT_32 enabled in
 * lv_conf.h. Change kFontBig / kFontSmall below to suit your config.
 * ------------------------------------------------------------------- */

const lv_font_t* const TelemetryUI::kFontBig = &lv_font_montserrat_32;
const lv_font_t* const TelemetryUI::kFontSmall = &lv_font_montserrat_14;
const lv_font_t* const TelemetryUI::kFontCaption = &lv_font_montserrat_14;

void TelemetryUI::stylePlain(lv_obj_t* obj) {
  lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(obj, 0, 0);
  lv_obj_set_style_pad_all(obj, 0, 0);
  lv_obj_set_style_radius(obj, 0, 0);
  lv_obj_set_style_shadow_width(obj, 0, 0);
  lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

lv_obj_t* TelemetryUI::makeArc(lv_obj_t* parent, int size, int width, uint32_t color) {
  lv_obj_t* arc = lv_arc_create(parent);
  lv_obj_set_size(arc, size, size);
  lv_obj_align(arc, LV_ALIGN_CENTER, 0, kCenterY);
  lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(arc, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_set_style_arc_width(arc, width, LV_PART_MAIN);
  lv_obj_set_style_arc_color(arc, lv_color_hex(kColorTrack), LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(arc, true, LV_PART_MAIN);

  lv_obj_set_style_arc_width(arc, width, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(arc, lv_color_hex(color), LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);
  return arc;
}

void TelemetryUI::setTenths(char* buffer, size_t length, float value, bool withSign) {
  const int tenths = static_cast<int>(lroundf(fabsf(value) * 10.0f));
  const char* sign = withSign ? (value < -0.049f ? "-" : "+") : "";
  std::snprintf(buffer, length, "%s%d.%d", sign, tenths / 10, tenths % 10);
}

void TelemetryUI::update(float leanDeg, float brakeG, float cornerG, float accelG) {
  const float leanAbs = fabsf(leanDeg);

  if (!leanDominant_ && leanAbs > kLeanBigOnDeg) {
    leanDominant_ = true;
  } else if (leanDominant_ && leanAbs < kLeanBigOffDeg) {
    leanDominant_ = false;
  }

  lv_arc_set_value(leanArc_, static_cast<int>(lroundf(leanDeg)));
  lv_arc_set_value(brakeArc_, static_cast<int>(lroundf(brakeG * 100.0f)));
  lv_arc_set_value(cornerArc_, static_cast<int>(lroundf(cornerG * 100.0f)));

  const uint32_t leanColor = leanDominant_ ? kColorLeanHigh : kColorLeanNormal;
  lv_obj_set_style_arc_color(leanArc_, lv_color_hex(leanColor), LV_PART_INDICATOR);
  lv_obj_set_style_border_color(leanArc_, lv_color_hex(leanColor), LV_PART_KNOB);
  lv_obj_set_style_shadow_color(leanArc_, lv_color_hex(leanColor), LV_PART_INDICATOR);

  char buffer[16];
  setTenths(buffer, sizeof(buffer), leanAbs, false);

  char leanText[20];
  std::snprintf(leanText, sizeof(leanText), "%s\xC2\xB0", buffer); /* UTF-8 degree */
  lv_label_set_text(leanValue_, leanText);

  const char* side = (leanDeg < -0.05f) ? "L" : (leanDeg > 0.05f ? "R" : "");
  char caption[24];
  std::snprintf(caption, sizeof(caption), "LEAN  %s", side);
  lv_label_set_text(leanCaption_, caption);

  setTenths(buffer, sizeof(buffer), accelG, true);
  lv_label_set_text(accelValue_, buffer);

  lv_obj_set_style_text_font(leanValue_, leanDominant_ ? kFontBig : kFontSmall, 0);
  lv_obj_set_style_text_font(accelValue_, leanDominant_ ? kFontSmall : kFontBig, 0);

  lv_obj_set_style_text_color(leanValue_,
      lv_color_hex(leanDominant_ ? kColorLeanHigh : kColorTextDim), 0);
  lv_obj_set_style_text_color(accelValue_,
      lv_color_hex(leanDominant_ ? kColorTextDim : kColorTextMain), 0);
}

void TelemetryUI::demoTimerCallback(lv_timer_t* timer) {
  auto* self = static_cast<TelemetryUI*>(lv_timer_get_user_data(timer));
  if (self == nullptr) {
    return;
  }

  const float seconds = static_cast<float>(lv_tick_get()) / 1000.0f;
  const float lean = 48.0f * sinf(seconds * 0.7f);
  const float brake = fmaxf(0.0f, 1.2f * sinf(seconds * 1.4f + 1.5f));
  const float corner = fabsf(lean) / 60.0f * 1.3f;
  const float accel = 0.9f * sinf(seconds * 1.4f);
  self->update(lean, brake, corner, accel);
}

lv_obj_t* TelemetryUI::createScreenAndTiles() {
  lv_obj_t* screen = lv_screen_active();
  lv_obj_set_style_bg_color(screen, lv_color_hex(kColorBackground), 0);

  lv_obj_t* tileview = lv_tileview_create(screen);
  lv_obj_set_size(tileview, DisplayConfig::kWidth, DisplayConfig::kHeight);
  lv_obj_center(tileview);
  lv_obj_set_scrollbar_mode(tileview, LV_SCROLLBAR_MODE_OFF);
  lv_obj_remove_flag(tileview, LV_OBJ_FLAG_SCROLL_ELASTIC);
  lv_obj_set_style_bg_color(tileview, lv_color_hex(kColorBackground), 0);

  lv_obj_t* telemetryWindow = lv_tileview_add_tile(tileview, 0, 0, LV_DIR_RIGHT);
  lv_obj_t* playerWindow = lv_tileview_add_tile(tileview, 1, 0, LV_DIR_LEFT);
  (void)playerWindow;

  lv_obj_set_scrollbar_mode(telemetryWindow, LV_SCROLLBAR_MODE_OFF);
  lv_obj_remove_flag(telemetryWindow, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(telemetryWindow, lv_color_hex(kColorBackground), 0);
  lv_obj_set_style_bg_opa(telemetryWindow, LV_OPA_COVER, 0);

  return telemetryWindow;
}

void TelemetryUI::createLeanArc(lv_obj_t* parent) {
  /* 240 deg sweep, opening at the bottom. Rotation 150 puts the arc start at
     lower-left; with range -60..60 in SYMMETRICAL mode the fill grows from
     12 o'clock to the left or right. */
  leanArc_ = makeArc(parent, 232, 12, kColorLeanNormal);
  lv_arc_set_rotation(leanArc_, 150);
  lv_arc_set_bg_angles(leanArc_, 0, 240);
  lv_arc_set_mode(leanArc_, LV_ARC_MODE_SYMMETRICAL);
  lv_arc_set_range(leanArc_, -kLeanMaxDeg, kLeanMaxDeg);
  lv_arc_set_value(leanArc_, 0);

  /* soft glow on the lean fill */
  lv_obj_set_style_shadow_width(leanArc_, 16, LV_PART_INDICATOR);
  lv_obj_set_style_shadow_color(leanArc_, lv_color_hex(kColorLeanNormal), LV_PART_INDICATOR);
  lv_obj_set_style_shadow_opa(leanArc_, LV_OPA_40, LV_PART_INDICATOR);

  /* knob as a small "bike marker" dot */
  lv_obj_set_style_bg_color(leanArc_, lv_color_hex(kColorTextMain), LV_PART_KNOB);
  lv_obj_set_style_bg_opa(leanArc_, LV_OPA_COVER, LV_PART_KNOB);
  lv_obj_set_style_pad_all(leanArc_, 2, LV_PART_KNOB);
  lv_obj_set_style_border_width(leanArc_, 3, LV_PART_KNOB);
  lv_obj_set_style_border_color(leanArc_, lv_color_hex(kColorLeanNormal), LV_PART_KNOB);
}

void TelemetryUI::createBrakeArc(lv_obj_t* parent) {
  /* left half: 95 -> 265 deg (clockwise through 180 = 9 o'clock),
     fills from the bottom upward */
  brakeArc_ = makeArc(parent, 176, 14, kColorBrake);
  lv_arc_set_bg_angles(brakeArc_, 95, 265);
  lv_arc_set_mode(brakeArc_, LV_ARC_MODE_NORMAL);
  lv_arc_set_range(brakeArc_, 0, kGMaxX100);
  lv_arc_set_value(brakeArc_, 0);
  lv_obj_remove_style(brakeArc_, nullptr, LV_PART_KNOB);
}

void TelemetryUI::createCornerArc(lv_obj_t* parent) {
  /* right half: 275 -> 445 deg, REVERSE mode so it also fills bottom -> up */
  cornerArc_ = makeArc(parent, 176, 14, kColorCorner);
  lv_arc_set_rotation(cornerArc_, 275);
  lv_arc_set_bg_angles(cornerArc_, 0, 170);
  lv_arc_set_mode(cornerArc_, LV_ARC_MODE_REVERSE);
  lv_arc_set_range(cornerArc_, 0, kGMaxX100);
  lv_arc_set_value(cornerArc_, 0);
  lv_obj_remove_style(cornerArc_, nullptr, LV_PART_KNOB);
}

void TelemetryUI::createCenterPanel(lv_obj_t* parent) {
  lv_obj_t* center = lv_obj_create(parent);
  stylePlain(center);
  lv_obj_set_size(center, 130, 136);
  lv_obj_align(center, LV_ALIGN_CENTER, 0, kCenterY);
  lv_obj_set_flex_flow(center, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(center, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_row(center, 0, 0);

  /* top: lean */
  leanValue_ = lv_label_create(center);
  lv_label_set_text(leanValue_, "0.0\xC2\xB0");
  lv_obj_set_style_text_font(leanValue_, kFontSmall, 0);
  lv_obj_set_style_text_color(leanValue_, lv_color_hex(kColorTextDim), 0);

  leanCaption_ = lv_label_create(center);
  lv_label_set_text(leanCaption_, "LEAN");
  lv_obj_set_style_text_font(leanCaption_, kFontCaption, 0);
  lv_obj_set_style_text_color(leanCaption_, lv_color_hex(kColorTextDim), 0);
  lv_obj_set_style_text_letter_space(leanCaption_, 1, 0);

  /* divider */
  lv_obj_t* divider = lv_obj_create(center);
  stylePlain(divider);
  lv_obj_set_size(divider, 84, 2);
  lv_obj_set_style_bg_opa(divider, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(divider, lv_color_hex(kColorTrack), 0);
  lv_obj_set_style_radius(divider, 1, 0);
  lv_obj_set_style_margin_ver(divider, 6, 0);

  /* bottom: acceleration */
  accelValue_ = lv_label_create(center);
  lv_label_set_text(accelValue_, "+0.0");
  lv_obj_set_style_text_font(accelValue_, kFontBig, 0);
  lv_obj_set_style_text_color(accelValue_, lv_color_hex(kColorTextMain), 0);

  accelCaption_ = lv_label_create(center);
  lv_label_set_text(accelCaption_, "ACCEL  G");
  lv_obj_set_style_text_font(accelCaption_, kFontCaption, 0);
  lv_obj_set_style_text_color(accelCaption_, lv_color_hex(kColorTextDim), 0);
  lv_obj_set_style_text_letter_space(accelCaption_, 1, 0);
}

void TelemetryUI::init() {
  lv_obj_t* telemetryWindow = createScreenAndTiles();
  createLeanArc(telemetryWindow);
  createBrakeArc(telemetryWindow);
  createCornerArc(telemetryWindow);
  createCenterPanel(telemetryWindow);

  /* Demo animation. Remove this line and call update() from your sensor
     loop instead. */
  lv_timer_create(demoTimerCallback, 40, this);
}
