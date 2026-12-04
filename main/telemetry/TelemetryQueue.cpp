#include "telemetry/TelemetryQueue.hpp"

#include "esp_log.h"

TelemetryQueue::~TelemetryQueue() {
  if (queue_ != nullptr) {
    vQueueDelete(queue_);
    queue_ = nullptr;
  }
}

bool TelemetryQueue::init() {
  if (queue_ != nullptr) {
    return true;
  }

  queue_ = xQueueCreate(1, sizeof(MotorcycleTelemetry));
  if (queue_ == nullptr) {
    ESP_LOGE(kTag, "Unable to create queue");
    return false;
  }

  return true;
}

bool TelemetryQueue::push(const MotorcycleTelemetry& data) {
  if (queue_ == nullptr) {
    return false;
  }

  return xQueueOverwrite(queue_, &data) == pdTRUE;
}

bool TelemetryQueue::receive(MotorcycleTelemetry& out, TickType_t timeout) {
  if (queue_ == nullptr) {
    return false;
  }

  return xQueueReceive(queue_, &out, timeout) == pdTRUE;
}
