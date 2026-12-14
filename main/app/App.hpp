#pragma once

#include "espNow/EspNow.hpp"
#include "lvgl/LvglDisplay.hpp"
#include "mpu6050/mpu6050.hpp"

#include "lvgl/LvglManager.hpp"
#include "telemetry/TelemetryQueue.hpp"
#include "ui/TelemetryUI.hpp"

class App {
public:
  App() = default;

  App(const App&) = delete;
  App& operator=(const App&) = delete;

  void run();

private:
  bool init();

  static constexpr const char* kTag = "App";

  TelemetryQueue telemetryQueue_;
  MPU mpu_;
  EspNow espNow_{telemetryQueue_};
  LvglDisplay display_;
  TelemetryUI ui_;

  LvglManager lvgl_{display_, ui_};
};
