#pragma once

#include <Arduino.h>

class RainSensor {
 public:
  explicit RainSensor(uint8_t digitalPin);
  void begin();
  bool isRaining() const;

 private:
  const uint8_t digitalPin_;
};
