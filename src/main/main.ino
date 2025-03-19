#include "simple_printf.h"
#include "diag_lvl.h"

#include "train_comms.h"
#include "ams5600.h"
#include "controller_timer.h"
#include "bell.h"
#include "trajectory.h"
#include "engine_controller.h"

#define DIAG_PREFIX "Main: "
//#define DIAG_NO_AUTO_NEWLINE
#define DIAG_LVL DIAG_LVL_INFO
#include "diag.h"

// Comment this out to disable the heartbeat message
#define NO_HEARTBEAT

#define HEARTBEAT_TICKS MS_TO_TICKS(1000)

uint16_t myFastTicks = 0;
uint16_t mySlowTicks = 0;
uint16_t heartbeatCount = 0;
uint16_t heartbeatTimer = 0;

#define IN1 6
#define IN2 7
#define ENA 5
#define STANDBY 4

Bell bell(13, true);
Trajectory trajectory;
EngineController engineController;

int16_t g_targetSpeedQ8p4 = 0;
uint16_t g_targetAccelQ0 = 0;
int8_t g_targetDirection = 1;

void myFastHandler() {
  myFastTicks++;
  // TODO: Invoke the current-loop PI controller
}

void mySlowHandler() {
  mySlowTicks++;
  engineController.update();
  // TODO: Invoke the position-loop PI controller
}

void setup() {

  Comms.begin(115200);
  Ams5600.begin(2);
  CtrlTimer.begin(myFastHandler, mySlowHandler);
  bell.begin(100, 400);

  // Trajectory t;
  // t.setTargetSpeed(2047);
  // for (long i = 0; i < 1024L * 60; i++) {
  // t.update();
  //   if ((i % 1000) == 0) {
  //     DIAG_INFO("i: ");
  //   }
  // }
  // DIAG_INFO("positionQ4          = %ld", t.getPosition());
  // DIAG_INFO("correctedPositionQ4 = %ld", t.getCorrectedPosition());

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(STANDBY, OUTPUT);

  digitalWrite(IN1, 0);
  digitalWrite(IN2, 0);
  digitalWrite(ENA, 0);
  digitalWrite(STANDBY, 1);




#ifndef NO_HEARTBEAT
  DIAG_INFO("Running heartbeat every %d ticks", HEARTBEAT_TICKS);
#endif  // NO_HEARTBEAT
}

void loop() {
  Comms.update();
  bell.update();
#ifndef NO_HEARTBEAT
  heartbeat();
#endif  // NO_HEARTBEAT

  processBufferedSerial();
}

#ifndef NO_HEARTBEAT
void heartbeat() {
  if (CtrlTimer.schedule(heartbeatTimer, HEARTBEAT_TICKS)) {
    DIAG_INFO("Heartbeat %u: time: % 5u, fast/slow: % 5u/% 5u", heartbeatCount, CtrlTimer.ticks(), myFastTicks, mySlowTicks);
    heartbeatCount++;
  }
}
#endif  // NO_HEARTBEAT


void trainCommsOnActivateBell() {
  bell.activate();
}

void trainCommsOnDeactivateBell() {
  bell.deactivate();
}

void trainCommsOnActivateTrain() {
  DIAG_INFO("Activating train");
  engineController.requestEnable(g_targetSpeedQ8p4, g_targetAccelQ0);
}

void trainCommsOnDeactivateTrain() {
  DIAG_INFO("Deactivate train");
  engineController.requestDisable();
}

void trainCommsOnSpareCtrl1(uint8_t value) {
  DIAG_INFO("TODO: Spare control 1: %d", value);
}

void trainCommsOnSpareCtrl2(uint8_t value) {
  DIAG_INFO("TODO: Spare control 2: %d", value);
}

/**
 * Converts speed to speedRpsQ8p4. Commanded speed is in the range 0-15, along with a separate direction 
 * command. This amounts to a signed Q-neg8, meaning every bit in the command is really 8 bits of signed speed.
 * The speed is normalized so that 15 maps to 16, and 0 maps to 1. Therefore, the only way to go at a speed of
 * 0 is to turn the controller off, or put it in a "hold" mode.
 */
void trainCommsOnSpeedAccelCommand(uint8_t speed, uint8_t accel, TrainComms::Direction direction) {
  g_targetDirection = direction == TrainComms::Direction::Forward ? 1 : -1;

  // Normalize the input speed in the range 0-15 to a Q7.4 such that the value 0 represents 0.9377 (0x00F)
  // an the value 15 represents 127.9375 (0x7FF). This allows room for one more bit to make it signed, hence Q8.4.
  int16_t speedMagnitudeQ8p4 = ((((int16_t)speed) + 1) << 7) - 1;
  g_targetSpeedQ8p4 = speedMagnitudeQ8p4 * g_targetDirection;

  DIAG_INFO("g_targetSpeedQ8p4=%x (from %x), g_targetAccelQ0=%x (from %x), g_targetDirection=%d",
            g_targetSpeedQ8p4,
            speed,
            g_targetAccelQ0,
            accel,
            g_targetDirection);

  engineController.requestEnable(g_targetSpeedQ8p4, g_targetAccelQ0);
}

void trainCommsOnDirection(uint8_t directionRvs) {
  DIAG_INFO("Direction reverse: %d", directionRvs);
  if (directionRvs == 0) {
    // Forward
    digitalWrite(IN1, 0);
    digitalWrite(IN2, 1);
  } else {
    // Reverse
    digitalWrite(IN1, 1);
    digitalWrite(IN2, 0);
  }
}

void trainCommsOnTrace(EngineController::Trace_t trace) {
  engineController.setTrace(trace);
}

void processBufferedSerial() {
  char buf[64];
  size_t amount = simplePrintFlushBuf(Serial);

#if 0
  char buf[256];
  uint32_t i = 0;
  do
  {
    simplePrintBuf("AAAAbbbbCCCCddd");
    size_t readSize = simplePrintReadBuf(buf, sizeof(buf) - 1);
    buf[readSize] = 0;
    simplePrintf("%ld: Read %d: [%s]\n", i, readSize, buf);
    if (readSize != 1) { //|| i == 15) {
      simplePrintBufDump();
      while(1);
    }
    //delay(100);
    if (Serial.available())
    {
      char b = Serial.read();
      simplePrintf("pause");
      do {

        if (Serial.available()) {
          b = Serial.read();
          simplePrintf("Resuming\n");
          break;
        }
      } while(true);
    }
    i++;
  }while (true);
#endif  // 0
}
