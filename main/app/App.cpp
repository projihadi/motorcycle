#include "app/App.hpp"

#include "esp_log.h"

bool App::init() {
  if (!telemetryQueue_.init()) {
    ESP_LOGE(kTag, "Failed to initialize telemetry queue");
    return false;
  }

  // if (!espNow_.init()) {
  //   ESP_LOGE(kTag, "Failed to initialize ESP-NOW");
  //   return false;
  // }

  ESP_LOGI(kTag, "Initializing display system...");
  if (!display_.init()) {
    ESP_LOGE(kTag, "Display initialization failed!");
    return false;
  }

  if (!lvgl_.start()) {
    ESP_LOGE(kTag, "Failed to start LVGL");
    return false;
  }

  if (!mpu_.init()) {
    ESP_LOGE(kTag, "Failed to initialize MPU6050");
    return false;
  }

  return true;
}

void App::run() {
  if (!init()) {
    ESP_LOGE(kTag, "Application initialization failed");
  }
}
