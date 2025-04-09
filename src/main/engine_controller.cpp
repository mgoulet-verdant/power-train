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

static Timer_t diagnosticTimer;

EngineController::EngineController()
  : _trajectory(), _commandRequest(0), _commandResponse(0), _enableRequest(false), _enableResponse(false), _speedRequestRpsQ4(0),
    _speedResponseRpsQ4(0), _accelRequestRpspsQ4(0), _accelResponseRpspsQ4(0), _trace(), _tick(0) {
  ControllerTimer::initTimer(diagnosticTimer);
}

void EngineController::init() {}

static Ams5600Encoder::WaveForm simulatedWaveForm = {
    .fatOnTimeTicks = 0,
    .fatPeriodTimeTicks = 1 << 12,
    .absAngleQ12 = 0,
};

Timer_t simTimer = 0;
extern uint16_t adcCount;
extern uint16_t adcNotDoneInTime;
uint16_t lastAdcCount = 0;
uint16_t lastAdcNotDoneInTime = 0;
uint16_t lastTick = 0;
uint32_t lastMillis = 0;

void EngineController::update() {
  // TODO: Invoke the position-loop PI controller

  Ams5600Encoder::instance().prepareSample();
  if (ControllerTimer::schedule(simTimer, 50)) {
    uint16_t analogValue = Ams5600Encoder::instance().getAbsAngle();
    uint32_t nowMillis = millis();
    DIAG_INFO("%lu: %u: notDone: %u, adcCount: %u, adcValue: %d", (nowMillis - lastMillis), ((uint16_t)_tick - (uint16_t)lastTick),
              (adcNotDoneInTime - lastAdcNotDoneInTime), (adcCount - lastAdcCount), analogValue);
    // simplePrintfBuf("%u\n", (adcNotDoneInTime - lastAdcNotDoneInTime));
    lastAdcCount = adcCount;
    lastAdcNotDoneInTime = adcNotDoneInTime;
    lastTick = _tick;
    lastMillis = nowMillis;
  }
  _tick++;

  return;

  static uint32_t tick = 0UL;
  if (checkCommandRequest()) {

    _trajectory.update();

    if (ControllerTimer::schedule(diagnosticTimer, 100)) {
      // DIAG_INFO("Active");
      simulatedWaveForm.fatOnTimeTicks = (simulatedWaveForm.fatOnTimeTicks + ((1U << 12) / 32U)) % (1U << 12);
      simulatedWaveForm.absAngleQ12 = (1U << 12) - (simulatedWaveForm.fatOnTimeTicks + ((1U << 12) / 32U)) % (1U << 12);
      Ams5600Encoder::instance().setWaveForm(simulatedWaveForm);

      if (_trace.value != 0) {
        doPlot();
      }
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
  if (_trace.bits.encoderTOn || _trace.bits.encoderTOff || _trace.bits.encoderAbsAngle) {
    Ams5600Encoder::WaveForm waveForm;
    Ams5600Encoder::instance().getWaveForm(waveForm);
    if (_trace.bits.encoderTOn) {
      DIAG_PLOT(",%x", waveForm.fatOnTimeTicks);
    }
    if (_trace.bits.encoderTOff) {
      DIAG_PLOT(",%x", waveForm.fatPeriodTimeTicks);
    }
    if (_trace.bits.encoderAbsAngle) {
      DIAG_PLOT(",%x", waveForm.absAngleQ12);
    }
  }

  DIAG_PLOT("\n");
}
