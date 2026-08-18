#include "FanController.h"

#include <math.h>

#include "../../include/config.h"

namespace {

float clampUnit(float value) {
  return constrain(value, 0.0f, 1.0f);
}

bool isValidSensorValue(float temperatureC, float humidity,
                        bool sensorReadingValid) {
  return sensorReadingValid && isfinite(temperatureC) &&
         isfinite(humidity) && temperatureC >= -40.0f &&
         temperatureC <= 80.0f && humidity >= 0.0f && humidity <= 100.0f;
}

}  // namespace

void FanController::begin() {
  hasFilteredSample_ = false;
  filteredTemperatureC_ = 0.0f;
  filteredHumidity_ = 0.0f;
  fanPercent_ = 0;
  lastUpdateMs_ = millis();
}

void FanController::update(float temperatureC, float humidity,
                           bool fanModeActive, bool sensorReadingValid) {
  const uint32_t now = millis();
  if (!fanModeActive) {
    fanPercent_ = 0;
    return;
  }

  if (fanPercent_ != 0 &&
      now - lastUpdateMs_ < config::kFanControlIntervalMs) {
    return;
  }
  lastUpdateMs_ = now;

  if (isValidSensorValue(temperatureC, humidity, sensorReadingValid)) {
    if (!hasFilteredSample_) {
      filteredTemperatureC_ = temperatureC;
      filteredHumidity_ = humidity;
      hasFilteredSample_ = true;
    } else {
      filteredTemperatureC_ =
          config::kFanSensorFilterAlpha * temperatureC +
          (1.0f - config::kFanSensorFilterAlpha) * filteredTemperatureC_;
      filteredHumidity_ =
          config::kFanSensorFilterAlpha * humidity +
          (1.0f - config::kFanSensorFilterAlpha) * filteredHumidity_;
    }
  }

  if (!hasFilteredSample_) {
    fanPercent_ = config::kFanMinPercent;
    return;
  }

  const float temperatureFactor = clampUnit(
      (config::kFanTemperatureMaxC - filteredTemperatureC_) /
      (config::kFanTemperatureMaxC - config::kFanTemperatureMinC));
  const float humidityFactor = clampUnit(
      (filteredHumidity_ - config::kFanHumidityMinPercent) /
      (config::kFanHumidityMaxPercent - config::kFanHumidityMinPercent));
  const float environmentDemand =
      temperatureFactor * config::kFanTemperatureWeight +
      humidityFactor * config::kFanHumidityWeight;
  const float requestedPercent =
      config::kFanMinPercent +
      clampUnit(environmentDemand) *
          (config::kFanMaxPercent - config::kFanMinPercent);
  const uint8_t targetPercent = static_cast<uint8_t>(constrain(
      requestedPercent, static_cast<float>(config::kFanMinPercent),
      static_cast<float>(config::kFanMaxPercent)) + 0.5f);

  if (fanPercent_ < config::kFanMinPercent) {
    fanPercent_ = config::kFanMinPercent;
  }
  if (targetPercent > fanPercent_) {
    fanPercent_ = min(
        static_cast<uint8_t>(fanPercent_ +
                             config::kFanOutputSmoothingPercentPerUpdate),
        targetPercent);
  } else if (fanPercent_ > targetPercent) {
    const uint8_t decrease = min(
        config::kFanOutputSmoothingPercentPerUpdate,
        static_cast<uint8_t>(fanPercent_ - targetPercent));
    fanPercent_ -= decrease;
  }
  fanPercent_ = constrain(fanPercent_, config::kFanMinPercent,
                          config::kFanMaxPercent);
}

uint8_t FanController::getFanPercent() const {
  return fanPercent_;
}
