#pragma once

#include <Adafruit_ADS1X15.h>
#include <Arduino.h>

class WeightSensor {
 public:
  WeightSensor();
  bool begin();
  void update();
  float getWeightKg() const;
  float getRawAverage() const;
  bool tare();
  bool calibrateKnownWeight(float knownWeightKg);
  bool isValid() const;
  void setScaleFactor(float kgPerRaw);

 private:
  Adafruit_ADS1115 ads_;
  float filteredRaw_;
  float lastWeightKg_;
  bool calibrated_;
  bool valid_;
};
