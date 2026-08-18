#pragma once

#include <Arduino.h>

class FanController {
 public:
  void begin();
  void update(float temperatureC, float humidity, bool fanModeActive,
              bool sensorReadingValid);
  uint8_t getFanPercent() const;

 private:
  bool hasFilteredSample_ = false;
  float filteredTemperatureC_ = 0.0f;
  float filteredHumidity_ = 0.0f;
  uint8_t fanPercent_ = 0;
  uint32_t lastUpdateMs_ = 0;
};
