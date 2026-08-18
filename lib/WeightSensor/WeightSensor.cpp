#include "WeightSensor.h"

namespace {
// Calibration constants from voltage measurements:
// 0 kg   → +0.0002110 V
// 0 kg   → +0.0002030 V
// 11.5 kg  → -0.000953 V
// 21.5 kg  → -0.002134 V
// 31.5 kg  → -0.003306 V
// 41.5 kg  → -0.004480 V
//
// Sensitivity: -0.0001175 V/kg (voltage decreases as weight increases)
// Zero point: 0.0002075 V at 0 kg (average of 0.0002110 and 0.0002030)

constexpr float kZeroVoltage = 0.0002070f;  // Average of 0.0002110 and 0.0002030 = 0.0002070 V
constexpr float kVoltsPerKg = 0.0001175f;  // Sensitivity magnitude
constexpr uint8_t kSampleCount = 32;
constexpr float kMaxWeightKg = 45.0f;
}  // namespace

WeightSensor::WeightSensor()
    : filteredRaw_(0.0f),
      lastWeightKg_(0.0f),
      calibrated_(false),
      valid_(false) {}

bool WeightSensor::begin() {
  if (!ads_.begin()) {
    valid_ = false;
    return false;
  }

  // Maximum ADS1115 gain
  ads_.setGain(GAIN_SIXTEEN);

  // Maximum sampling rate
  ads_.setDataRate(RATE_ADS1115_860SPS);

  calibrated_ = true;
  valid_ = true;
  return true;
}

void WeightSensor::update() {
  if (!calibrated_) {
    return;
  }

  long sum = 0;

  // Average 32 ADC readings
  for (uint8_t i = 0; i < kSampleCount; i++) {
    sum += ads_.readADC_Differential_0_3();
  }

  float averageRaw = (float)sum / kSampleCount;

  // Convert ADC reading to voltage
  float voltage = ads_.computeVolts((int16_t)averageRaw);

  // Calculate weight directly from measured voltage
  float weight = (kZeroVoltage - voltage) / kVoltsPerKg;

  // Prevent negative weight
  if (weight < 0.0f) {
    weight = 0.0f;
  }

  // Prevent impossible values
  if (weight > kMaxWeightKg) {
    weight = kMaxWeightKg;
  }

  lastWeightKg_ = weight;
  filteredRaw_ = averageRaw;
  valid_ = true;
}

float WeightSensor::getWeightKg() const {
  return lastWeightKg_;
}

float WeightSensor::getRawAverage() const {
  return filteredRaw_;
}

bool WeightSensor::tare() {
  // For this simple calibrated system,
  // the zero point is already defined by kZeroVoltage.
  lastWeightKg_ = 0.0f;
  return true;
}

bool WeightSensor::calibrateKnownWeight(float knownWeightKg) {
  // Not required because the calibration values
  // are already defined above.
  return true;
}

bool WeightSensor::isValid() const {
  return valid_;
}

void WeightSensor::setScaleFactor(float kgPerRaw) {
  // Not required for voltage-based calibration.
}
