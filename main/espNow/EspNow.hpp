#pragma once

#include "esp_err.h"
#include "esp_now.h"
#include "telemetry/TelemetryQueue.hpp"

#include <cstdint>

class EspNow {
 public:
  explicit EspNow(TelemetryQueue& telemetryQueue);
  ~EspNow();

  EspNow(const EspNow&) = delete;
  EspNow& operator=(const EspNow&) = delete;

  bool init();

 private:
  static void onDataReceived(const esp_now_recv_info_t* receivedInfo,
                             const uint8_t* data, int len);
  static bool checkError(esp_err_t err, const char* step);
  void handleReceived(const uint8_t* data, int len);

  static constexpr const char* kTag = "EspNow";
  static constexpr uint8_t kChannel = 1;
  static const uint8_t kMac[6];
  static EspNow* s_instance;

  TelemetryQueue& telemetryQueue_;
  bool initialized_ = false;
};
