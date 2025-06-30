#include "coupler.h"
#include "controller_timer.h"
#include <Arduino.h>

#define DIAG_PREFIX "Coupler: "
#define DIAG_LVL DIAG_LVL_DEBUG
#include "diag.h"

Coupler::Coupler(int couplerPin, bool activeHigh)
  : _couplerPin(couplerPin),
    _activeHigh(activeHigh),
    _couplerOnTicks(0),
    _couplerOffTicks(0),
    _activated(false),
    _lastActivated(false),
    _couplerTimer(0),
    _couplerState(CouplerState::Ready) {
}

void Coupler::begin(uint16_t couplerOnMs, uint16_t couplerOffMs) {
  _couplerOnTicks = MS_TO_TICKS(couplerOnMs);
  _couplerOffTicks = MS_TO_TICKS(couplerOffMs);
  pinMode(_couplerPin, OUTPUT);
  off();
  DIAG_INFO("Initialized coupler pin %d: on=%d, off=%d", _couplerPin, _couplerOnTicks, _couplerOffTicks);
}

void Coupler::off() {
  int state = _activeHigh ? LOW : HIGH;
  DIAG_INFO("Setting coupler Off: pin %d to %d", _couplerPin, state);
  digitalWrite(_couplerPin, _activeHigh ? LOW : HIGH);
}

void Coupler::on() {
  int state = _activeHigh ? HIGH : LOW;
  DIAG_INFO("Setting coupler On: pin %d to %d", _couplerPin, state);
  digitalWrite(_couplerPin, state ? HIGH : LOW);
}

void Coupler::activate() {
  _activated = true;
  if (_activated != _lastActivated) {
    DIAG_INFO("Activating coupler: %u/%u", _couplerOnTicks, _couplerOffTicks);
  }
  _lastActivated = _activated;
}

void Coupler::deactivate() {
  _activated = false;
  if (_activated != _lastActivated) {
    DIAG_INFO("Deactivating coupler");
  }
  _lastActivated = _activated;
}

void Coupler::update() {
  // DIAG_INFO("Update coupler: activated=%d, state=%d", _activated, (int)_couplerState);
  switch (_couplerState) {
  case CouplerState::Ready:
    if (_activated) {
      DIAG_INFO("set to on");
      _couplerState = CouplerState::On;
      ControllerTimer::initTimer(_couplerTimer, _couplerOnTicks);
      on();
    }
    break;

  case CouplerState::On:
    // The coupler is currently on
    if (ControllerTimer::isExpired(_couplerTimer)) {
      // The on-time schedule expired, and has now been reset to the off-time amount
      DIAG_DEBUG("set to off");
      // Turn off the coupler and set the state to Off
      off();
      ControllerTimer::initTimer(_couplerTimer, _couplerOffTicks);
      _couplerState = CouplerState::Off;
    }
    break;

  case CouplerState::Off:
    // The coupler is currently off
    if (ControllerTimer::isExpired(_couplerTimer)) {
      // The off-time schedule expired, and has now been reset to the on-time amount
      DIAG_DEBUG("set to Done");
      _couplerState = CouplerState::Done;
    }
    break;

  case CouplerState::Done:
    if (!_activated) {
      DIAG_INFO("Resetting coupler state to Ready");
      _couplerState = CouplerState::Ready;
    }
    break;
  }
}