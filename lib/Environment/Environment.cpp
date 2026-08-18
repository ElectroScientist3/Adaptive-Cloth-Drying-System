#include "Environment.h"

Environment::Environment(uint8_t dhtPin) : dht_(dhtPin, DHT11) {}

bool Environment::begin() {
  dht_.begin();
  return update();
}

bool Environment::update() {
  const float humidity = dht_.readHumidity();
  const float tempC = dht_.readTemperature();

  const bool readValid = !isnan(humidity) && !isnan(tempC);
  lastReadValid_ = readValid;
  if (!readValid) {
    // Keep the last good sample during a transient DHT read failure.
    return sample_.valid;
  }

  sample_.valid = true;
  sample_.temperatureC = tempC;
  sample_.humidity = humidity;
  return true;
}

const EnvironmentSample& Environment::read() const {
  return sample_;
}

bool Environment::isValid() const {
  return sample_.valid;
}

bool Environment::lastReadWasValid() const {
  return lastReadValid_;
}
