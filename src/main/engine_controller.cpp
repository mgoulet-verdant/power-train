#include "engine_controller.h"

EngineController::EngineController()
  : _trajectory(),
    _enableRequest(false),
    _enableResponse(false) {}

void EngineController::update() {
  if (checkEnabled()) {
    _trajectory.update();
  }
}

void EngineController::checkEnabled() {
  if (_enableRequest != _enableResponse) {
    if (_enableRequest) {
      enable();
    } else {
      disable();
    }
  }
  return _enableResponse;
}

void EngineController::enable() {
  DIAG_INFO("Enabling drive");
  _trajectory.reset();
}

void EngineController::disable() {
  DIAG_INFO("Disabling drive");
}