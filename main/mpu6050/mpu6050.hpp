#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <mpu6050.h>

// In mpu6050.hpp
struct MpuSample {
  mpu6050_acceleration_t accel{};
  mpu6050_rotation_t gyro{};
  float leanDeg = 0.0f;
  float brakeG = 0.0f;
  float cornerG = 0.0f;
  float accelG = 0.0f;
  bool valid = false;
};

class MPU {
public:
  MPU() = default;
  ~MPU();

  MPU(const MPU&) = delete;
  MPU& operator=(const MPU&) = delete;

  bool init();

  gpio_num_t sda = GPIO_NUM_2;
  gpio_num_t sck = GPIO_NUM_1;

private:
  float gyroBias_[3]{};
  mpu6050_dev_t dev_{};
  TaskHandle_t taskHandle_ = nullptr;
  bool descInitialized_ = false;
  bool initialized_ = false;

  static void task_entry(void* pvParameters);
  void run();
};
