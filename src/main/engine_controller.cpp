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
    _speedRequestRpsQ4(0),
    _speedResponseRpsQ4(0),
    _accelRequestRpspsQ4(0),
    _accelResponseRpspsQ4(0),
    _trace(),
    _tick(0) {
  ControllerTimer::initTimer(diagnosticTimer);
}

void EngineController::init() {
}

void EngineController::update() {
  static uint32_t tick = 0UL;
  if (checkCommandRequest()) {

    _trajectory.update();

    if (ControllerTimer::schedule(diagnosticTimer, 100) && _trace.value != 0) {
      // DIAG_INFO("Active");

      doPlot();
    }

    // TODO: Update PI controller

    _tick++;
    return;
  }

  ControllerTimer::initTimer(diagnosticTimer);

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
    _speedResponseRpsQ4 = _speedRequestRpsQ4;
    _accelResponseRpspsQ4 = _accelRequestRpspsQ4;
    DIAG_INFO("Response: enabled: %d: 0x%x/0x%x", _enableResponse, _speedResponseRpsQ4, _accelResponseRpspsQ4);

    _trajectory.setTargetSpeed(_speedResponseRpsQ4);
    _trajectory.setAccel(_accelResponseRpspsQ4);
    _commandResponse = _commandRequest;
  }
  return _enableResponse;
}

void EngineController::requestRamp(int16_t speedRpsQ4, uint16_t accelRpspsQ4) {
  DIAG_INFO("Requesting to ramp drive: 0x%x/0x%x", speedRpsQ4, accelRpspsQ4);
  _speedRequestRpsQ4 = speedRpsQ4;
  _accelRequestRpspsQ4 = accelRpspsQ4;
  _commandRequest++;
  POLL_UNTIL(_commandResponse == _commandRequest);
  DIAG_INFO("Enabled drive response: %d", _commandResponse);
}

void EngineController::requestEnable() {
  DIAG_INFO("Requesting to enable drive");
  _enableRequest = true;
  _commandRequest++;
  POLL_UNTIL(_commandResponse == _commandRequest);
  DIAG_INFO("Enabled drive response: %d", _commandResponse);
}

void EngineController::requestDisable() {
  DIAG_INFO("Requesting to disable drive");
  _enableRequest = false;
  _speedRequestRpsQ4 = 0;
  _accelRequestRpspsQ4 = 0;
  _commandRequest++;
  POLL_UNTIL(_commandResponse == _commandRequest);
  DIAG_INFO("Disabled drive response: %d", _commandResponse);
}

void EngineController::setTrace(Trace_t trace) {
  _trace = trace;
}

void EngineController::enableDrive() {
  DIAG_INFO("TODO: Enabling drive");
}

void EngineController::disableDrive() {
  DIAG_INFO("TODO: Disabling drive");
}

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
