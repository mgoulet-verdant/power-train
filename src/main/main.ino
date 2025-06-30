#include "diag_lvl.h"
#include "simple_printf.h"

#include "ams5600.h"
#include "bell.h"
#include "controller_timer.h"
#include "coupler.h"
#include "engine_controller.h"
#include "train_comms.h"
#include "util.h"

#define DIAG_PREFIX "Main: "
#define DIAG_LVL DIAG_LVL_INFO
#include "diag.h"

// Bell bell(13, true);
Coupler frontCoupler(12, true);
Coupler rearCoupler(11, true);

constexpr int numBitsFor32768 = computeBits(32768);

constexpr q_t BaseQ = 8;
constexpr int32_t MaxOutput = Q8(1.0L) - 1;
constexpr int32_t MinOutput = Q8(-1.0L) + 1;
#define QPAIR_KP QPAIR(8, 0.04)
#define QPAIR_KI QPAIR(20, 0.03)

void setup() {
  Comms.begin(115200);
  Ams5600Encoder::instance().init();
  EngineController::instance().init(Ams5600Encoder::instance());
  ControllerTimer::instance().init(EngineController::fastTickHandler, EngineController::slowTickHandler);
  // bell.begin(100, 400);
  frontCoupler.begin(500, 1500);
  rearCoupler.begin(500, 1500);

  // TODO: Create a driver for the headlight
  pinMode(13, OUTPUT);

  // TODO: Create a secondary encoder module
  pinMode(3, INPUT_PULLUP);

#if 0
  PiController piController;
  int32_t result;
  for (int i = 0; i < 100; i++) {
    result = piController.compute(Q8(100), Q8(0));
    DIAG_INFO("result=%d", result);
  }
  while (1)
    ;
#endif
}

void loop() {

#if 1
  Comms.update();
  // bell.update();
  frontCoupler.update();
  rearCoupler.update();
  processBufferedSerial();
#endif // 1
}

void trainCommsOnActivateBell() {
  // bell.activate();
}

void trainCommsOnDeactivateBell() {
  // bell.deactivate();
}

void trainCommsOnActivateTrain() {
  DIAG_INFO("Activate train");
  EngineController::instance().requestEnable();
}

void trainCommsOnDeactivateTrain() {
  DIAG_INFO("Deactivate train");
  EngineController::instance().requestDisable();
}

void trainCommsOnSpeedAccelCommand(int16_t speedRpsQ4, int16_t accelRpspsQ4) {
  DIAG_INFO("speedRpsQ4=0x%x, accelRpspsQ4=0x%x", speedRpsQ4, accelRpspsQ4);
  EngineController::instance().requestRamp(speedRpsQ4, accelRpspsQ4);
}

void trainCommsOnActivateHeadlight() {
  DIAG_INFO("Activating the LED headlight");
  digitalWrite(13, 1);
}

void trainCommsOnDeactivateHeadlight() {
  DIAG_INFO("Deactivating the LED headlight");
  digitalWrite(13, 0);
}

void trainCommsOnTriggerFrontCoupler(bool enable) {
  DIAG_INFO("Triggering front coupler");
  if (enable) {
    frontCoupler.activate();
  } else {
    frontCoupler.deactivate();
  }
}
void trainCommsOnTriggerRearCoupler(bool enable) {
  DIAG_INFO("Triggering rear coupler");
  if (enable) {
    rearCoupler.activate();
  } else {
    rearCoupler.deactivate();
  }
}

void trainCommsOnTrace(Trace_t trace) {
  EngineController::instance().setTrace(trace);
}

void processBufferedSerial() {
  size_t amount = simplePrintFlushBuf(Serial);
}
