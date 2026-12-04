#include "lvgl/LvglManager.hpp"

#include "esp_log.h"

LvglManager::LvglManager(LvglDisplay& display, TelemetryUI& ui)
    : display_(display), ui_(ui) {}

LvglManager::~LvglManager() {
  if (tickTimer_ != nullptr) {
    esp_timer_stop(tickTimer_);
    esp_timer_delete(tickTimer_);
    tickTimer_ = nullptr;
  }

  if (taskHandle_ != nullptr) {
    vTaskDelete(taskHandle_);
    taskHandle_ = nullptr;
  }
}

void LvglManager::tickCallback(void* arg) {
  (void)arg;
  lv_tick_inc(kTickIncrementMs);
}

void LvglManager::taskEntry(void* arg) {
  static_cast<LvglManager*>(arg)->run();
}

void LvglManager::run() {
  ui_.init();

  ESP_LOGI(kTag, "LVGL task started");
  vTaskDelay(pdMS_TO_TICKS(500));

  while (true) {
    lv_timer_handler();
    vTaskDelay(pdMS_TO_TICKS(kTickIncrementMs));
  }
}

bool LvglManager::start() {
  if (display_.display() == nullptr) {
    ESP_LOGE(kTag, "Display has not been initialized");
    return false;
  }

  const esp_timer_create_args_t timerArgs = {
      .callback = &LvglManager::tickCallback,
      .arg = nullptr,
      .dispatch_method = ESP_TIMER_TASK,
      .name = "periodic_gui",
      .skip_unhandled_events = true,
  };

  if (esp_timer_create(&timerArgs, &tickTimer_) != ESP_OK) {
    ESP_LOGE(kTag, "Failed to create tick timer");
    return false;
  }

  if (esp_timer_start_periodic(tickTimer_, kTickPeriodUs) != ESP_OK) {
    ESP_LOGE(kTag, "Failed to start tick timer");
    esp_timer_delete(tickTimer_);
    tickTimer_ = nullptr;
    return false;
  }

  if (xTaskCreate(&LvglManager::taskEntry, "lvglTask", kTaskStackSize, this,
                  kTaskPriority, &taskHandle_) != pdPASS) {
    ESP_LOGE(kTag, "Failed to create LVGL task");
    esp_timer_stop(tickTimer_);
    esp_timer_delete(tickTimer_);
    tickTimer_ = nullptr;
    return false;
  }

  return true;
}
