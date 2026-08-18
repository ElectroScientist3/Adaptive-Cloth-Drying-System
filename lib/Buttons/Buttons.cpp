#include "Buttons.h"

Buttons::Buttons(uint8_t upPin, uint8_t downPin, uint8_t enterPin)
    : upPin_(upPin),
      downPin_(downPin),
      enterPin_(enterPin),
      enterWasPressed_(false),
      enterLongPressed_(false),
      upLongPressed_(false),
      downLongPressed_(false),
      enterPressStartMs_(0),
      upPressStartMs_(0),
      downPressStartMs_(0) {}

void Buttons::begin() {
  // AVR boards do not have true pull-down inputs. Use the built-in pull-up and
  // treat LOW as pressed so floating wires do not create random triggers.
  pinMode(upPin_, INPUT_PULLUP);
  pinMode(downPin_, INPUT_PULLUP);
  pinMode(enterPin_, INPUT_PULLUP);

  upState_.pressed = false;
  upState_.risingEdge = false;
  upState_.fallingEdge = false;
  downState_.pressed = false;
  downState_.risingEdge = false;
  downState_.fallingEdge = false;
  enterState_.pressed = false;
  enterState_.risingEdge = false;
  enterState_.fallingEdge = false;
  enterWasPressed_ = false;
  enterLongPressed_ = false;
  upLongPressed_ = false;
  downLongPressed_ = false;
  enterPressStartMs_ = 0;
  upPressStartMs_ = 0;
  downPressStartMs_ = 0;
}

void Buttons::update() {
  const bool upPressed = digitalRead(upPin_) == LOW;
  const bool downPressed = digitalRead(downPin_) == LOW;
  const bool enterPressed = digitalRead(enterPin_) == LOW;

  const bool upWasPressed = upState_.pressed;
  const bool downWasPressed = downState_.pressed;
  const bool enterWasPressed = enterWasPressed_;

  upState_.pressed = upPressed;
  upState_.risingEdge = upPressed && !upWasPressed;
  upState_.fallingEdge = !upPressed && upWasPressed;

  downState_.pressed = downPressed;
  downState_.risingEdge = downPressed && !downWasPressed;
  downState_.fallingEdge = !downPressed && downWasPressed;

  if (upPressed && !upWasPressed) {
    upPressStartMs_ = millis();
    upLongPressed_ = false;
  }
  if (!upPressed) {
    upPressStartMs_ = 0;
    upLongPressed_ = false;
  }
  if (upPressed && (millis() - upPressStartMs_ >= 800)) {
    upLongPressed_ = true;
  }

  if (downPressed && !downWasPressed) {
    downPressStartMs_ = millis();
    downLongPressed_ = false;
  }
  if (!downPressed) {
    downPressStartMs_ = 0;
    downLongPressed_ = false;
  }
  if (downPressed && (millis() - downPressStartMs_ >= 800)) {
    downLongPressed_ = true;
  }

  if (enterPressed && !enterWasPressed) {
    enterPressStartMs_ = millis();
    enterLongPressed_ = false;
  }

  if (!enterPressed) {
    enterPressStartMs_ = 0;
    enterLongPressed_ = false;
  }

  if (enterPressed && (millis() - enterPressStartMs_ >= 800) && !enterLongPressed_) {
    enterLongPressed_ = true;
  }

  enterState_.pressed = enterPressed;
  enterState_.risingEdge = enterPressed && !enterWasPressed;
  enterState_.fallingEdge = !enterPressed && enterWasPressed;
  enterWasPressed_ = enterPressed;
}

ButtonState Buttons::up() const {
  return upState_;
}

ButtonState Buttons::down() const {
  return downState_;
}

ButtonState Buttons::enter() const {
  return enterState_;
}

bool Buttons::longPressUp() const {
  return upLongPressed_;
}

bool Buttons::longPressDown() const {
  return downLongPressed_;
}

bool Buttons::longPressEnter() const {
  return enterLongPressed_;
}
