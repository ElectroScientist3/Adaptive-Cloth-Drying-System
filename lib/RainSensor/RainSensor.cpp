#include "RainSensor.h"

RainSensor::RainSensor(uint8_t digitalPin) : digitalPin_(digitalPin) {}

void RainSensor::begin() {
  pinMode(digitalPin_, INPUT);
}

bool RainSensor::isRaining() const {
  return digitalRead(digitalPin_) == LOW;
}
