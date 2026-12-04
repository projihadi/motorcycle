#pragma once

#include "lvgl/LvglDisplay.hpp"
#include "ui/TelemetryUI.hpp"

#include <cstdint>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

class LvglManager {
 public:
  LvglManager(LvglDisplay& display, TelemetryUI& ui);
  ~LvglManager();

  LvglManager(const LvglManager&) = delete;
  LvglManager& operator=(const LvglManager&) = delete;

  bool start();

 private:
  static void tickCallback(void* arg);
  static void taskEntry(void* arg);

  void run();

  static constexpr const char* kTag = "LvglManager";
  static constexpr uint32_t kTickPeriodUs = 10000;  // 10ms
  static constexpr uint32_t kTickIncrementMs = 10;
  static constexpr uint32_t kTaskStackSize = 4096 * 2;
  static constexpr UBaseType_t kTaskPriority = 5;

  LvglDisplay& display_;
  TelemetryUI& ui_;
  esp_timer_handle_t tickTimer_ = nullptr;
  TaskHandle_t taskHandle_ = nullptr;
};
