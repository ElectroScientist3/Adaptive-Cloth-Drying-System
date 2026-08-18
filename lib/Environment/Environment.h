#pragma once

#include <Arduino.h>
#include <DHT.h>

struct EnvironmentSample {
  float temperatureC = 0.0f;
  float humidity = 0.0f;
  bool valid = false;
};

class Environment {
 public:
  explicit Environment(uint8_t dhtPin);
  bool begin();
  bool update();
  const EnvironmentSample& read() const;
  bool isValid() const;
  bool lastReadWasValid() const;

 private:
  DHT dht_;
  EnvironmentSample sample_;
  bool lastReadValid_ = false;
};
