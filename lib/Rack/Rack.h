#pragma once

#include <Arduino.h>
#include <Servo.h>

enum class RackPosition {
  Outdoor,
  Protected
};

class Rack {
 public:
  Rack(uint8_t servoPin, uint8_t outdoorLimitPin);
  void begin();
  void moveTo(RackPosition position);
  void update();
  RackPosition currentPosition() const;
  RackPosition targetPosition() const;
  bool isAtOutdoorLimit() const;
  bool isMoving() const;
  bool hasFault() const;
  void clearFault();

 private:
  static constexpr uint32_t kIndoorMoveTimeoutMs = 3000;

  Servo servo_;
  const uint8_t servoPin_;
  const uint8_t outdoorLimitPin_;
  RackPosition currentPosition_;
  RackPosition targetPosition_;
  bool moving_;
  bool fault_;
  bool positionCheckPending_;
  uint32_t positionCheckStartedAtMs_;
  uint32_t moveStartedAtMs_;
};
