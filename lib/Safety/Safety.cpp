#include "Safety.h"

#include <string.h>

Safety::Safety() : state_(SafetyState::Normal) {
  message_[0] = '\0';
}

void Safety::begin() {
  state_ = SafetyState::Normal;
  strcpy(message_, "System OK");
}

void Safety::update(bool rainDetected, bool limitFault, bool sensorFault, bool bluetoothFault) {
  if (limitFault || sensorFault || bluetoothFault) {
    state_ = SafetyState::Fault;
    if (limitFault) {
      strcpy(message_, "Limit switch fault");
    } else if (sensorFault) {
      strcpy(message_, "Sensor fault");
    } else if (bluetoothFault) {
      strcpy(message_, "Bluetooth comms fault");
    }
    return;
  }

  if (rainDetected) {
    state_ = SafetyState::Warning;
    strcpy(message_, "Rain detected");
    return;
  }

  state_ = SafetyState::Normal;
  strcpy(message_, "System OK");
}

SafetyState Safety::state() const {
  return state_;
}

bool Safety::isFaultActive() const {
  return state_ == SafetyState::Fault;
}

const char* Safety::message() const {
  return message_;
}
