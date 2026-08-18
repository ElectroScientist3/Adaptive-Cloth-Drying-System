#pragma once

#include <Arduino.h>

enum class SafetyState {
  Normal,
  Warning,
  Fault
};

class Safety {
 public:
  Safety();
  void begin();
  void update(bool rainDetected, bool limitFault, bool sensorFault, bool bluetoothFault);
  SafetyState state() const;
  bool isFaultActive() const;
  const char* message() const;

 private:
  SafetyState state_;
  char message_[48];
};
