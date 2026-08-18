#include "Rack.h"

Rack::Rack(uint8_t servoPin, uint8_t outdoorLimitPin)
    : servoPin_(servoPin),
      outdoorLimitPin_(outdoorLimitPin),
      currentPosition_(RackPosition::Protected),
      targetPosition_(RackPosition::Protected),
      moving_(false),
      fault_(false),
      positionCheckPending_(false),
      positionCheckStartedAtMs_(0),
      moveStartedAtMs_(0) {}

void Rack::begin() {
  pinMode(outdoorLimitPin_, INPUT_PULLUP);
  servo_.attach(servoPin_);
  servo_.write(0);
  currentPosition_ = RackPosition::Protected;
  targetPosition_ = RackPosition::Protected;
  moving_ = false;
  fault_ = false;
  positionCheckPending_ = false;
  moveStartedAtMs_ = millis();
}

void Rack::moveTo(RackPosition position) {
  if (position == targetPosition_ && moving_) {
    return;
  }

  if (position == targetPosition_ && !moving_) {
    if (!positionCheckPending_) {
      positionCheckPending_ = true;
      positionCheckStartedAtMs_ = millis();
    }
    return;
  }

  if (position == RackPosition::Outdoor) {
    servo_.write(180);
    currentPosition_ = RackPosition::Outdoor;
    targetPosition_ = RackPosition::Outdoor;
    moving_ = false;
    fault_ = false;
    positionCheckPending_ = true;
    positionCheckStartedAtMs_ = millis();
    return;
  }

  if (currentPosition_ == RackPosition::Protected && isAtOutdoorLimit()) {
    return;
  }

  servo_.write(0);
  targetPosition_ = RackPosition::Protected;
  moveStartedAtMs_ = millis();
  moving_ = true;
  fault_ = false;
}

void Rack::update() {
  if (!moving_) {
    return;
  }

  if (targetPosition_ == RackPosition::Protected) {
    if (!isAtOutdoorLimit()) {
      currentPosition_ = RackPosition::Protected;
      moving_ = false;
      fault_ = false;
      positionCheckPending_ = true;
      positionCheckStartedAtMs_ = millis();
      return;
    }

    const uint32_t elapsed = millis() - moveStartedAtMs_;
    if (elapsed >= kIndoorMoveTimeoutMs) {
      moving_ = false;
      fault_ = true;
    }
    return;
  }

  if (positionCheckPending_ &&
      millis() - positionCheckStartedAtMs_ >= 250) {
    positionCheckPending_ = false;
    const bool limitExpected = currentPosition_ == RackPosition::Outdoor;
    if (isAtOutdoorLimit() != limitExpected) {
      fault_ = true;
    }
  }
}

RackPosition Rack::currentPosition() const {
  return currentPosition_;
}

RackPosition Rack::targetPosition() const {
  return targetPosition_;
}

bool Rack::isAtOutdoorLimit() const {
  return digitalRead(outdoorLimitPin_) == HIGH;
}

bool Rack::isMoving() const {
  return moving_;
}

bool Rack::hasFault() const {
  return fault_;
}

void Rack::clearFault() {
  fault_ = false;
  moving_ = false;
  positionCheckPending_ = false;
  currentPosition_ = RackPosition::Protected;
  targetPosition_ = RackPosition::Protected;
}
