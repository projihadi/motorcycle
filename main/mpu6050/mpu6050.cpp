#include "mpu6050/mpu6050.hpp"

#include "esp_err.h"
#include "esp_log.h"
#include "freertos/task.h"
#include "hal/i2c_types.h"
#include "i2cdev.h"
#include "mpu6050.h"
#include "nvs.h"
#include "nvs_flash.h"

namespace {
constexpr const char* kTag = "MPU6050";
constexpr uint32_t kTaskStackSize = 4096;
constexpr UBaseType_t kTaskPriority = 5;
constexpr uint32_t kPollPeriodMs = 20; // ~50 Hz

constexpr const char* kCalNamespace = "mpu6050_cal";
constexpr const char* kKeyValid = "valid";
constexpr const char* kKeyAccelBias = "accel_bias";
constexpr const char* kKeyGyroBias = "gyro_bias";

esp_err_t ensureNvsReady() {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    err = nvs_flash_init();
  }
  return err;
}

bool loadCalibrationFromNvs(float accelBias[3], float gyroBias[3]) {
  nvs_handle_t handle;
  if (nvs_open(kCalNamespace, NVS_READONLY, &handle) != ESP_OK) {
    return false;
  }

  uint8_t valid = 0;
  size_t accelSize = sizeof(float) * 3;
  size_t gyroSize = sizeof(float) * 3;

  const bool ok = (nvs_get_u8(handle, kKeyValid, &valid) == ESP_OK && valid == 1) &&
      (nvs_get_blob(handle, kKeyAccelBias, accelBias, &accelSize) == ESP_OK &&
          accelSize == sizeof(float) * 3) &&
      (nvs_get_blob(handle, kKeyGyroBias, gyroBias, &gyroSize) == ESP_OK &&
          gyroSize == sizeof(float) * 3);

  nvs_close(handle);
  return ok;
}

esp_err_t saveCalibrationToNvs(const float accelBias[3], const float gyroBias[3]) {
  nvs_handle_t handle;
  esp_err_t err = nvs_open(kCalNamespace, NVS_READWRITE, &handle);
  if (err != ESP_OK) {
    return err;
  }

  err = nvs_set_blob(handle, kKeyAccelBias, accelBias, sizeof(float) * 3);
  if (err == ESP_OK) {
    err = nvs_set_blob(handle, kKeyGyroBias, gyroBias, sizeof(float) * 3);
  }
  if (err == ESP_OK) {
    err = nvs_set_u8(handle, kKeyValid, 1);
  }
  if (err == ESP_OK) {
    err = nvs_commit(handle);
  }

  nvs_close(handle);
  return err;
}
} // namespace

MPU::~MPU() {
  if (taskHandle_ != nullptr) {
    vTaskDelete(taskHandle_);
    taskHandle_ = nullptr;
  }

  if (descInitialized_) {
    mpu6050_free_desc(&dev_);
    descInitialized_ = false;
  }

  initialized_ = false;
}

bool MPU::init() {
  if (initialized_) {
    return true;
  }

  esp_err_t error = i2cdev_init();
  if (error != ESP_OK && error != ESP_ERR_INVALID_STATE) {
    ESP_LOGE(kTag, "i2cdev_init failed: %s (0x%x)", esp_err_to_name(error), error);
    return false;
  }

  error = mpu6050_init_desc(&dev_, MPU6050_I2C_ADDRESS_LOW, I2C_NUM_0, sda, sck);
  if (error != ESP_OK) {
    ESP_LOGE(kTag, "Init desc failed: %s (0x%x)", esp_err_to_name(error), error);
    return false;
  }
  descInitialized_ = true;

  error = mpu6050_init(&dev_);
  if (error != ESP_OK) {
    ESP_LOGE(kTag, "Chip wakeup failed: %s (0x%x)", esp_err_to_name(error), error);
    mpu6050_free_desc(&dev_);
    descInitialized_ = false;
    return false;
  }

  error = ensureNvsReady();
  if (error != ESP_OK) {
    ESP_LOGE(kTag, "NVS init failed: %s (0x%x)", esp_err_to_name(error), error);
    mpu6050_free_desc(&dev_);
    descInitialized_ = false;
    return false;
  }

  float accelBias[3]{};
  float gyroBias[3]{};

  if (loadCalibrationFromNvs(accelBias, gyroBias)) {
    ESP_LOGI(kTag,
        "Loaded NVS cal | Accel bias [g]: %.4f, %.4f, %.4f | Gyro bias [deg/s]: %.4f, %.4f, %.4f",
        accelBias[0], accelBias[1], accelBias[2], gyroBias[0], gyroBias[1], gyroBias[2]);
  } else {
    ESP_LOGI(kTag, "No NVS cal found; hold flat and still (~2-3 s) while calibrating...");
    vTaskDelay(pdMS_TO_TICKS(1000));

    error = mpu6050_calibrate(&dev_, accelBias, gyroBias);
    if (error != ESP_OK) {
      ESP_LOGE(kTag, "mpu6050_calibrate failed: %s (0x%x)", esp_err_to_name(error), error);
      mpu6050_free_desc(&dev_);
      descInitialized_ = false;
      return false;
    }

    error = saveCalibrationToNvs(accelBias, gyroBias);
    if (error != ESP_OK) {
      ESP_LOGW(kTag, "Failed to save cal to NVS: %s (0x%x)", esp_err_to_name(error), error);
    } else {
      ESP_LOGI(kTag, "Saved MPU6050 calibration to NVS");
    }
  }

  // Re-apply sensor ranges and filter after calibration (mpu6050_calibrate resets the chip)
  ESP_ERROR_CHECK(mpu6050_set_full_scale_accel_range(&dev_, MPU6050_ACCEL_RANGE_2));
  ESP_ERROR_CHECK(mpu6050_set_full_scale_gyro_range(&dev_, MPU6050_GYRO_RANGE_250));
  ESP_ERROR_CHECK(mpu6050_set_dlpf_mode(&dev_, MPU6050_DLPF_3));

  BaseType_t created = xTaskCreate(&MPU::task_entry, "mpu6050_task", kTaskStackSize, this,
      kTaskPriority, &taskHandle_);
  if (created != pdPASS) {
    ESP_LOGE(kTag, "Failed to create MPU6050 task");
    mpu6050_free_desc(&dev_);
    descInitialized_ = false;
    return false;
  }

  initialized_ = true;
  return true;
}

void MPU::task_entry(void* pvParameters) {
  MPU* self = static_cast<MPU*>(pvParameters);
  self->run();
  vTaskDelete(nullptr);
}

void MPU::run() {
  ESP_LOGI(kTag, "MPU6050 task started");

  mpu6050_acceleration_t accel{};
  mpu6050_rotation_t gyro{};
  LeanAngleCalculator leanCalc(0.97f);
  int64_t prevUs = 0;

  // Optional static mount/bias trim if parked values drift slightly from 0
  constexpr float kForwardZeroG = 0.0f;
  constexpr float kLateralZeroG = 0.0f;
  constexpr float kGDeadband = 0.05f;

  while (true) {
    const esp_err_t error = mpu6050_get_motion(&dev_, &accel, &gyro);
    if (error != ESP_OK) {
      ESP_LOGE(kTag, "Get motion failed: %s (0x%x)", esp_err_to_name(error), error);
    } else {
      // World/mount frame: sensor -X -> +Z_world (up/down), Y -> X_world, Z -> Y_world
      const float ax = accel.y;
      const float ay = accel.z;
      const float az = -accel.x;

      const float gx = gyro.y;
      const float gy = gyro.z;
      const float gz = -gyro.x;

      const int64_t nowUs = esp_timer_get_time();
      const float dtSec = (prevUs > 0) ? static_cast<float>(nowUs - prevUs) * 1e-6f
                                       : (static_cast<float>(kPollPeriodMs) * 1e-3f);
      prevUs = nowUs;

      // Roll/lean in X-Z world plane with gx [deg/s] as roll rate;
      // use std::atan2(ax, az) when az is +1 g upright in world frame.
      constexpr float kRadToDeg = 57.2957795f;
      const float accelLeanDeg = std::atan2(ax, az) * kRadToDeg;
      const float leanDeg = leanCalc.updateFromAccelAngle(accelLeanDeg, gx, dtSec);

      // Longitudinal G along X_world: positive ay = forward accel, negative ay = braking
      const float forwardG = ay - kForwardZeroG;
      const float accelG = (forwardG > kGDeadband) ? forwardG : 0.0f;
      const float brakeG = (forwardG < -kGDeadband) ? -forwardG : 0.0f;

      // Lateral G along Y_world (cornering magnitude)
      const float latG = std::fabs(ax - kLateralZeroG);
      const float cornerG = (latG > kGDeadband) ? latG : 0.0f;

      if (mutex_ != nullptr && xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) == pdTRUE) {
        latest_.accel = {ax, ay, az};
        latest_.gyro = {gx, gy, gz};
        latest_.leanDeg = leanDeg;
        latest_.brakeG = brakeG;
        latest_.cornerG = cornerG;
        latest_.accelG = accelG;
        latest_.valid = true;
        xSemaphoreGive(mutex_);
      }
    }

    vTaskDelay(pdMS_TO_TICKS(kPollPeriodMs));
  }
}
