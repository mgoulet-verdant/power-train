#include "engine_controller.h"
#include "controller_timer.h"

#define DIAG_PREFIX "Engine: "
#define DIAG_LVL DIAG_LVL_DBG
#define DIAG_BUFFER_MODE
#include "diag.h"

#include "util.h"

static Timer_t timer;

EngineController::EngineController()
  : _trajectory(),
    _enableRequest(false),
    _enableResponse(false),
    _speedRequestQ4(0),
    _speedResponseQ4(0),
    _accelRequestQ0(0),
    _accelResponseQ0(0) {
  CtrlTimer.initTimer(timer);
}

void EngineController::update() {
  if (checkEnabled()) {
    if (CtrlTimer.schedule(timer, 1000)) {
      DIAG_INFO("Active");
    }
    _trajectory.update();
    // TODO: Update PI controller
    return;
  }

  if (CtrlTimer.schedule(timer, 1000)) {
    DIAG_INFO("Inactive");
  }

  _trajectory.reset();
}

bool EngineController::checkEnabled() {
  if (_enableRequest != _enableResponse) {
    if (_enableRequest) {
      enable();
    } else {
      disable();
    }
    _enableResponse = _enableRequest;
    _speedResponseQ4 = _speedRequestQ4;
    _accelResponseQ0 = _accelRequestQ0;
    DIAG_INFO("Response: enabled: %d: 0x%x/0x%x", _enableResponse, _speedResponseQ4, _accelResponseQ0);
  }
  return _enableResponse;
}

void EngineController::requestEnable(int16_t speedQ4, uint16_t accelQ0) {
  DIAG_INFO("Requesting to enable drive");
  _enableRequest = true;
  _speedRequestQ4 = speedQ4;
  _accelRequestQ0 = accelQ0;
  POLL_UNTIL(_enableResponse);
  DIAG_INFO("Enabled drive response: %d", _enableResponse);
}

void EngineController::requestDisable() {
  DIAG_INFO("Requesting to disabling drive");
  _enableRequest = false;
  POLL_UNTIL(!_enableResponse);
  DIAG_INFO("Disabled drive response: %d", _enableResponse);
}

void EngineController::enable() {
  //DIAG_INFO("Enabling drive");
}

void EngineController::disable() {
  //DIAG_INFO("Disabling drive");
}
