#pragma once

#include "telemetry/MotorcycleTelemetry.hpp"

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

class TelemetryQueue {
 public:
  TelemetryQueue() = default;
  ~TelemetryQueue();

  TelemetryQueue(const TelemetryQueue&) = delete;
  TelemetryQueue& operator=(const TelemetryQueue&) = delete;

  bool init();
  bool push(const MotorcycleTelemetry& data);
  bool receive(MotorcycleTelemetry& out, TickType_t timeout = 0);
  bool isReady() const { return queue_ != nullptr; }

 private:
  static constexpr const char* kTag = "TelemetryQueue";

  QueueHandle_t queue_ = nullptr;
};
