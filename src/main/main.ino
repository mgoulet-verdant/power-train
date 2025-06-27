#include "diag_lvl.h"
#include "simple_printf.h"

#include "ams5600.h"
#include "bell.h"
#include "controller_timer.h"
#include "engine_controller.h"
#include "train_comms.h"
#include "util.h"

#define DIAG_PREFIX "Main: "
#define DIAG_LVL DIAG_LVL_INFO
#include "diag.h"

Bell bell(13, true);

constexpr int numBitsFor32768 = computeBits(32768);

void setup() {
  Comms.begin(115200);
  Ams5600Encoder::instance().init();
  EngineController::instance().init(Ams5600Encoder::instance());
  ControllerTimer::instance().init(EngineController::fastTickHandler, EngineController::slowTickHandler);
  bell.begin(100, 400);

  PiController piController;
  int32_t result;
  for (int i = 0; i < 10; i++) {
    result = piController.compute(Q8(100000), Q8(0));
    DIAG_INFO("result=%d", result);
  }
  while (1)
    ;
}

void loop() {

#if 1
  Comms.update();
  bell.update();
  processBufferedSerial();
#endif // 1
}

void trainCommsOnActivateBell() {
  bell.activate();
}

void trainCommsOnDeactivateBell() {
  bell.deactivate();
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

void trainCommsOnTrace(Trace_t trace) {
  EngineController::instance().setTrace(trace);
}

void processBufferedSerial() {
  size_t amount = simplePrintFlushBuf(Serial);
}
