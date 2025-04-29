#include "diag_lvl.h"
#include "simple_printf.h"

#include "ams5600.h"
#include "bell.h"
#include "controller_timer.h"
#include "engine_controller.h"
#include "train_comms.h"

#define DIAG_PREFIX "Main: "
// #define DIAG_NO_AUTO_NEWLINE
#define DIAG_LVL DIAG_LVL_INFO
#include "diag.h"

#define IN1 6
#define IN2 7
#define ENA 5
#define STANDBY 4

Bell bell(13, true);

void setup() {
  Comms.begin(115200);
  Ams5600Encoder::instance().init();
  ControllerTimer::instance().init(EngineController::fastTickHandler, EngineController::slowTickHandler);
  EngineController::instance().init(Ams5600Encoder::instance());
  bell.begin(100, 400);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(STANDBY, OUTPUT);

  digitalWrite(IN1, 0);
  digitalWrite(IN2, 0);
  digitalWrite(ENA, 0);
  digitalWrite(STANDBY, 1);
}

void loop() {

  Trajectory t;
  t.setTargetSpeed(5000.5 * 16.0);
  t.setAccel(5050.5 * 16.0);
  for (int tick = 0; tick < 1026; tick++) {
    t.update();
    DIAG_INFO(
        //"%d, %ld, %ld, %ld, %ld, %ld", tick, t.getTargetSpeed(), t.getAccel(), t.getCurrentSpeedRptQ24(), t.getPosition(),
        // t.getCorrectedPosition());
        "%d, %ld, %ld, %ld",
        tick,
        t.getCurrentSpeedRptQ24(),
        t.getPosition(),
        t.getCorrectedPosition());
  }
  while (1)
    ;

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
