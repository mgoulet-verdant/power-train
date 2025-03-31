#include "engine_controller.h"
#include "controller_timer.h"
#include "trajectory.h"

#define DIAG_PREFIX "Engine: "
#define DIAG_PLOT_ENABLED
#define DIAG_LVL DIAG_LVL_DEBUG
#define DIAG_BUFFER_MODE
#include "diag.h"

#include "util.h"

static Timer_t diagnosticTimer;

EngineController::EngineController()
    : _trajectory(),
      _commandRequest(0),
      _commandResponse(0),
      _enableRequest(false),
      _enableResponse(false),
      _speedRequestQ4(0),
      _speedResponseQ4(0),
      _accelRequestQ0(0),
      _accelResponseQ0(0),
      _trace(),
      _tick(0) {
  CtrlTimer.initTimer(diagnosticTimer);
}

void EngineController::update() {
  static uint32_t tick = 0UL;
  if (checkCommandRequest()) {

    _trajectory.update();

    if (CtrlTimer.schedule(diagnosticTimer, 100) && _trace.value != 0) {
      // DIAG_INFO("Active");

      doPlot();
    }

    // TODO: Update PI controller

    _tick++;
    return;
  }

  CtrlTimer.initTimer(diagnosticTimer);

  // if (CtrlTimer.schedule(diagnosticTimer, 1000)) {
  //   DIAG_INFO("Inactive");
  // }

  _trajectory.reset();
  tick = 0;
}

bool EngineController::checkCommandRequest() {
  if (_commandRequest != _commandResponse) {
    if (_enableRequest) {
      enableDrive();
    } else {
      disableDrive();
    }
    _enableResponse = _enableRequest;
    _speedResponseQ4 = _speedRequestQ4;
    _accelResponseQ0 = _accelRequestQ0;
    DIAG_INFO("Response: enabled: %d: 0x%x/0x%x", _enableResponse, _speedResponseQ4, _accelResponseQ0);

    _trajectory.setTargetSpeed(_speedResponseQ4);
    _trajectory.setAccel(_accelResponseQ0);
    _commandResponse = _commandRequest;
  }
  return _enableResponse;
}

void EngineController::requestEnable(int16_t speedQ4, uint16_t accelQ0) {
  DIAG_INFO("Requesting to enable drive: %d/%d", speedQ4, accelQ0);
  _enableRequest = true;
  _speedRequestQ4 = speedQ4;
  _accelRequestQ0 = accelQ0;
  _commandRequest++;
  POLL_UNTIL(_commandResponse == _commandRequest);
  DIAG_INFO("Enabled drive response: %d", _commandResponse);
}

void EngineController::requestDisable() {
  DIAG_INFO("Requesting to disable drive");
  _enableRequest = false;
  _speedRequestQ4 = 0;
  _accelRequestQ0 = 0;
  _commandRequest++;
  POLL_UNTIL(_commandResponse == _commandRequest);
  DIAG_INFO("Disabled drive response: %d", _commandResponse);
}

void EngineController::setTrace(Trace_t trace) { _trace = trace; }

void EngineController::enableDrive() { DIAG_INFO("TODO: Enabling drive"); }

void EngineController::disableDrive() { DIAG_INFO("TODO: Disabling drive"); }

void EngineController::doPlot() {
  if (_trace.value == 0) {
    return;
  }

  DIAG_PLOT("%ld", _tick);

  if (_trace.bits.trajectoryPosition) {
    DIAG_PLOT(",%lx", _trajectory.getPosition());
  }

  if (_trace.bits.trajectorySpeed) {
    DIAG_PLOT(",%lx", _trajectory.getCurrentSpeedRptQ24());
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
