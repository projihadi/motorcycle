#include "espNow/EspNow.hpp"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

#include <cstring>

const uint8_t EspNow::kMac[6] = {0x16, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE};
EspNow* EspNow::s_instance = nullptr;

EspNow::EspNow(TelemetryQueue& telemetryQueue)
    : telemetryQueue_(telemetryQueue) {}

EspNow::~EspNow() {
  if (!initialized_) {
    return;
  }

  esp_now_unregister_recv_cb();
  esp_now_deinit();

  if (s_instance == this) {
    s_instance = nullptr;
  }
  initialized_ = false;
}

bool EspNow::checkError(esp_err_t err, const char* step) {
  if (err == ESP_OK) {
    return true;
  }
  ESP_LOGE(kTag, "%s failed: %s", step, esp_err_to_name(err));
  return false;
}

void EspNow::onDataReceived(const esp_now_recv_info_t* receivedInfo,
                            const uint8_t* data, int len) {
  (void)receivedInfo;

  if (s_instance != nullptr) {
    s_instance->handleReceived(data, len);
  }
}

void EspNow::handleReceived(const uint8_t* data, int len) {
  if (data == nullptr || len != static_cast<int>(sizeof(MotorcycleTelemetry))) {
    return;
  }

  MotorcycleTelemetry telemetryData;
  std::memcpy(&telemetryData, data, sizeof(MotorcycleTelemetry));
  telemetryQueue_.push(telemetryData);
}

bool EspNow::init() {
  if (initialized_) {
    return true;
  }

  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    if (!checkError(nvs_flash_erase(), "nvs_flash_erase")) {
      return false;
    }
    ret = nvs_flash_init();
  }
  if (!checkError(ret, "nvs_flash_init")) {
    return false;
  }

  if (!checkError(esp_netif_init(), "esp_netif_init") ||
      !checkError(esp_event_loop_create_default(), "esp_event_loop_create_default")) {
    return false;
  }

  wifi_init_config_t wifiConfig = WIFI_INIT_CONFIG_DEFAULT();
  if (!checkError(esp_wifi_init(&wifiConfig), "esp_wifi_init") ||
      !checkError(esp_wifi_set_storage(WIFI_STORAGE_RAM), "esp_wifi_set_storage") ||
      !checkError(esp_wifi_set_mode(WIFI_MODE_STA), "esp_wifi_set_mode") ||
      !checkError(esp_wifi_start(), "esp_wifi_start") ||
      !checkError(esp_wifi_set_mac(WIFI_IF_STA, kMac), "esp_wifi_set_mac") ||
      !checkError(esp_wifi_set_channel(kChannel, WIFI_SECOND_CHAN_NONE), "esp_wifi_set_channel") ||
      !checkError(esp_now_init(), "esp_now_init")) {
    return false;
  }

  s_instance = this;
  if (!checkError(esp_now_register_recv_cb(onDataReceived), "esp_now_register_recv_cb")) {
    s_instance = nullptr;
    return false;
  }

  esp_now_peer_info_t peerInfo = {};
  std::memcpy(peerInfo.peer_addr, kMac, sizeof(kMac));
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  if (!checkError(esp_now_add_peer(&peerInfo), "esp_now_add_peer")) {
    esp_now_unregister_recv_cb();
    s_instance = nullptr;
    return false;
  }

  initialized_ = true;
  return true;
}
