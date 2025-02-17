#include <Arduino.h>
#include "bell.h"
#include "controller_timer.h"

#define DIAG_PREFIX "Bell: "
#define DIAG_LVL DIAG_LVL_INFO
#include "diag.h"

Bell::Bell(int bellPin, bool activeHigh)
  : _bellPin(bellPin),
    _activeHigh(activeHigh),
    _bellOnTicks(0),
    _bellOffTicks(0),
    _activated(false),
    _lastActivated(false),
    _bellTimer(0),
    _bellState(BellState::Off) {}

void Bell::begin(uint16_t bellOnMs, uint16_t bellOffMs) {
  _bellOnTicks = MS_TO_TICKS(bellOnMs);
  _bellOffTicks = MS_TO_TICKS(bellOffMs);
  pinMode(_bellPin, OUTPUT);
  off();
  DIAG_INFO("Initialized bell pin %d: on=%d, off=%d", _bellPin, _bellOnTicks, _bellOffTicks);
}

void Bell::off() {
  digitalWrite(_bellPin, _activeHigh ? LOW : HIGH);
}

void Bell::on() {
  digitalWrite(_bellPin, _activeHigh ? HIGH : LOW);
}

void Bell::activate() {
  _activated = true;
  if (_activated != _lastActivated) {
    DIAG_INFO("Activating bell: %u/%u", _bellOnTicks, _bellOffTicks);
    _bellState = BellState::On;
    CtrlTimer.initTimer(_bellTimer, _bellOnTicks);
  }
  _lastActivated = _activated;
}

void Bell::deactivate() {
  _activated = false;
  if (_activated != _lastActivated) {
    DIAG_INFO("Deactivating bell");
  }
  _lastActivated = _activated;
}

void Bell::update() {
  if (!_activated) {
    off();
    return;
  }

  switch (_bellState) {
    case BellState::Off:
      // The bell is currently off
      if (CtrlTimer.schedule(_bellTimer, _bellOnTicks)) {
        // The off-time schedule expired, and has now been reset to the on-time amount
        DIAG_DEBUG("on");
        // Turn on the bell and set the state to On
        on();
        _bellState = BellState::On;
      } else {
        off();
      }
      break;
    case BellState::On:
      // The bell is currently on
      if (CtrlTimer.schedule(_bellTimer, _bellOffTicks)) {
        // The on-time schedule expired, and has now been reset to the off-time amount
        DIAG_DEBUG("off");
        // Turn off the bell and set the state to Off
        off();
        _bellState = BellState::Off;
      } else {
        on();
      }
      break;
  }
}