#include "engine_controller.h"
#include "ams5600.h"
#include "controller_timer.h"
#include "trajectory.h"

#define DIAG_PREFIX "Engine: "
#define DIAG_PLOT_ENABLED
#define DIAG_LVL DIAG_LVL_DEBUG
#define DIAG_BUFFER_MODE
#include "diag.h"

#include "util.h"

// Motor pins
#define DIR_IN1_PIN 6
#define DIR_IN2_PIN 7
#define MOTOR_PWM_PIN 5
#define STANDBY_PIN 4

static Timer_t diagnosticTimer;

EngineController::EngineController()
  : _trajectory(),
    _motor(MOTOR_PWM_PIN, DIR_IN1_PIN, DIR_IN2_PIN),
    _commandRequest(0),
    _commandResponse(0),
    _enableRequest(false),
    _enableResponse(false),
    _speedRequestRpsQ4(0),
    _speedResponseRpsQ4(0),
    _accelRequestRpspsQ4(0),
    _accelResponseRpspsQ4(0),
    _trace(),
    _tick(0),
    _openLoopEnabled(false) {
  ControllerTimer::initTimer(diagnosticTimer);
}

void EngineController::init(Ams5600Encoder& encoder) {
  p_encoder = &encoder;

  pinMode(STANDBY_PIN, OUTPUT);

  // TODO: Let's design in an E-STOP feature
  // digitalWrite(STANDBY_PIN, HIGH); // Enable the motor driver
}

void EngineController::fastTickHandler(uint8_t tickPhase) {
  if (tickPhase == (CONTROLLER_TIMER_FAST_TICKS_PER_SLOW_TICK - 4)) {
    EngineController::instance().prepareForUpdate();
  }
}

void EngineController::slowTickHandler() {
  EngineController::instance().update();
}

void EngineController::prepareForUpdate() {
  getEncoder().prepareSample();
}

void EngineController::update() {
  getEncoder().update();

  if (!_openLoopEnabled) {
    if (checkCommandRequest()) {
      getTrajectory().update();
      int32_t output = _piController.compute(getTrajectory().getCorrectedPosition(), getEncoder().getAccumulatedPositionRot());
      _motor.setDuty((int16_t)output);
    }
  }

  if (ControllerTimer::schedule(diagnosticTimer, 50)) {
    if (_trace.value != 0) {
      doPlot();
    }
  }
  _tick++;
}

bool EngineController::checkCommandRequest() {
  if (_commandRequest != _commandResponse) {
    if (_enableRequest != _enableResponse) {
      if (_enableRequest) {
        DIAG_INFO("Resetting controller");
        getEncoder().reset();
        getTrajectory().reset();
        enableDrive();
      } else {
        disableDrive();
      }
      _enableResponse = _enableRequest;
    }
    _speedResponseRpsQ4 = _speedRequestRpsQ4;
    _accelResponseRpspsQ4 = _accelRequestRpspsQ4;
    DIAG_INFO("Response: enabled: %d: 0x%x/0x%x", _enableResponse, _speedResponseRpsQ4, _accelResponseRpspsQ4);

    getTrajectory().setTargetSpeed(_speedResponseRpsQ4);
    getTrajectory().setAccel(_accelResponseRpspsQ4);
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

void EngineController::enableOpenLoop(int16_t motorCommand) {
  DIAG_INFO("Enabling open loop mode: motorCommand=%d", motorCommand);
  _openLoopEnabled = true;

  _motor.setDuty(motorCommand);
}

void EngineController::disableOpenLoop() {
  DIAG_INFO("Disabling open loop mode");
  _openLoopEnabled = false;
  _motor.setDuty(0);
}

void EngineController::doPlot() {
  if (_trace.value == 0) {
    return;
  }

  DIAG_PLOT("%ld", _tick);

  if (_trace.bits.trajectoryPosition) {
    DIAG_PLOT(",%ld", getTrajectory().getCorrectedPosition());
  }

  if (_trace.bits.encoderPosition) {
    DIAG_PLOT(",%ld", getEncoder().getAccumulatedPositionRot());
  }

  if (_trace.bits.command) {
    DIAG_PLOT(",%ld", _piController.getOutput());
  }

  if (_trace.bits.error) {
    DIAG_PLOT(",%ld", _piController.getError());
  }

  if (_trace.bits.integrator) {
    DIAG_PLOT(",%ld", _piController.getIntegrator());
  }

  if (_trace.bits.saturation) {
    DIAG_PLOT(",%d",
              _piController.getSaturation() == PiController::Saturation::Positive   ? 1
              : _piController.getSaturation() == PiController::Saturation::Negative ? -1
                                                                                    : 0);
  }

  if (_trace.bits.trajectorySpeed) {
    DIAG_PLOT(",%ld", getTrajectory().getCurrentSpeedRptQ24());
  }

  if (_trace.bits.encoderSpeed) {
    DIAG_PLOT(",%d", getEncoder().getVelocity());
  }

  if (_trace.bits.encoderAngle) {
    DIAG_PLOT(",%d", getEncoder().getAbsAngle());
  }

  DIAG_PLOT("\n");
}
