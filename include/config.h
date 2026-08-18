#pragma once

#include <Arduino.h>

namespace config {
constexpr uint8_t kDhtPin = 53;
constexpr uint8_t kRainSensorDigitalPin = 49;
constexpr uint8_t kServoPin = 7;
constexpr uint8_t kButtonUpPin = 41;
constexpr uint8_t kButtonDownPin = 42;
constexpr uint8_t kButtonEnterPin = 43;
constexpr uint8_t kLimitSwitchOutdoorPin = 44;
constexpr uint8_t kFanPwmPin = 5;
constexpr uint8_t kDisplayDcPin = 8;
constexpr uint8_t kDisplayCsPin = 10;
constexpr uint8_t kDisplayResetPin = 9;
constexpr uint8_t kBluetoothRxPin = 19;  // RX1
constexpr uint8_t kBluetoothTxPin = 18;  // TX1
constexpr uint32_t kSerialBaud = 115200;
constexpr uint32_t kBluetoothBaud = 9600;
constexpr int kServoOutdoorAngle = 180;
constexpr int kServoProtectedAngle = 0;
constexpr uint8_t kFanMaxPwm = 255;

// Environmental fan controller settings. Weights must sum to 1.0.
constexpr uint8_t kFanMinPercent = 30;
constexpr uint8_t kFanMaxPercent = 100;
constexpr float kFanTemperatureMinC = 10.0f;
constexpr float kFanTemperatureMaxC = 45.0f;
constexpr float kFanHumidityMinPercent = 50.0f;
constexpr float kFanHumidityMaxPercent = 100.0f;
constexpr float kFanTemperatureWeight = 0.35f;
constexpr float kFanHumidityWeight = 0.65f;
constexpr float kFanSensorFilterAlpha = 0.20f;
constexpr uint8_t kFanOutputSmoothingPercentPerUpdate = 10;
constexpr uint32_t kFanControlIntervalMs = 2000;

static_assert(kFanTemperatureWeight + kFanHumidityWeight == 1.0f,
			  "Fan controller weights must sum to 1.0");
}  // namespace config
