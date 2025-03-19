#include "engine_controller.h"
#include "controller_timer.h"
#include "trajectory.h"

#define DIAG_PREFIX "Engine: "
#define DIAG_PLOT_ENABLED
#define DIAG_LVL DIAG_LVL_DBG
#define DIAG_BUFFER_MODE
#include "diag.h"

#include "util.h"

static Timer_t diagnosticTimer;

EngineController::EngineController()
  : _trajectory(),
    _enableRequest(false),
    _enableResponse(false),
    _speedRequestQ4(0),
    _speedResponseQ4(0),
    _accelRequestQ0(0),
    _accelResponseQ0(0),
    _trace() {
  CtrlTimer.initTimer(diagnosticTimer);
}

void EngineController::update() {
  static uint32_t tick = 0UL;
  if (checkEnabled()) {
    
    _trajectory.update();

    if (CtrlTimer.schedule(diagnosticTimer, 500)) {
      //DIAG_INFO("Active");
      
      DIAG_PLOT("%ld", tick);
      
      if (_trace.bits.trajectory) {
        DIAG_PLOT(",%lx", _trajectory.getCorrectedPosition());
      }

      // TODO: These are all fake values 
      if (_trace.bits.position) {
        DIAG_PLOT(",%lx", _trajectory.getCorrectedPosition() >> 1);
      }
      if (_trace.bits.command) {
        DIAG_PLOT(",%lx", _trajectory.getCorrectedPosition() >> 2);
      }
      if (_trace.bits.error) {
        DIAG_PLOT(",%lx", _trajectory.getCorrectedPosition() >> 3);
      }
      if (_trace.bits.integrator) {
        DIAG_PLOT(",%lx", _trajectory.getCorrectedPosition() >> 4);
      }
      DIAG_PLOT("\n");
    }

    // TODO: Update PI controller
    
    tick++;
    return;
  }

  CtrlTimer.initTimer(diagnosticTimer);

  // if (CtrlTimer.schedule(diagnosticTimer, 1000)) {
  //   DIAG_INFO("Inactive");
  // }

  _trajectory.reset();
  tick++;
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

    _trajectory.setTargetSpeed(_speedResponseQ4);
    _trajectory.setAccel(_accelResponseQ0);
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

void EngineController::setTrace(Trace_t trace) {
  _trace = trace;
}

void EngineController::enable() {
  DIAG_INFO("Enabling drive");
}

void EngineController::disable() {
  DIAG_INFO("Disabling drive");
}
