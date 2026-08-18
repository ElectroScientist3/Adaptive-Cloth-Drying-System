#pragma once

#include <Arduino.h>

struct ButtonState {
  bool pressed = false;
  bool risingEdge = false;
  bool fallingEdge = false;
};

class Buttons {
 public:
  Buttons(uint8_t upPin, uint8_t downPin, uint8_t enterPin);
  void begin();
  void update();
  ButtonState up() const;
  ButtonState down() const;
  ButtonState enter() const;
  bool longPressUp() const;
  bool longPressDown() const;
  bool longPressEnter() const;

 private:
  const uint8_t upPin_;
  const uint8_t downPin_;
  const uint8_t enterPin_;
  ButtonState upState_;
  ButtonState downState_;
  ButtonState enterState_;
  bool enterWasPressed_;
  bool enterLongPressed_;
  bool upLongPressed_;
  bool downLongPressed_;
  uint32_t enterPressStartMs_;
  uint32_t upPressStartMs_;
  uint32_t downPressStartMs_;
};
