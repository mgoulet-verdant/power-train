#include "diag_lvl.h"
#include "simple_printf.h"

#include "ams5600.h"
#include "bell.h"
#include "controller_timer.h"
#include "engine_controller.h"
#include "train_comms.h"
#include "trajectory.h"

#define DIAG_PREFIX "Main: "
// #define DIAG_NO_AUTO_NEWLINE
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

const uint8_t EncoderInterruptPin = 8;

Bell bell(13, true);

int16_t g_targetSpeedRpsQ4 = 0;
int16_t g_targetAccelRpspsQ4 = 0;

// void myFastHandler(uint8_t tickPhase) {
//   if (tickPhase == (CONTROLLER_TIMER_FAST_TICKS_PER_SLOW_TICK - 4)) {
//     myFastTicks++;
//     // Ams5600Encoder::instance().prepareSample();
//   }
//   // TODO: Invoke the current-loop PI controller
// }

// void mySlowHandler(uint8_t tickPhase) {
//   mySlowTicks++;
//   engineController.update();
// }

void setup() {

  Comms.begin(115200);

  Ams5600Encoder::instance().init();

  // pinMode(A0, INPUT);

  // Ams5600Encoder::instance().init(EncoderInterruptPin);
  ControllerTimer::instance().init(EngineController::fastTickHandler, EngineController::slowTickHandler);
  EngineController::instance().init(Ams5600Encoder::instance());
  // bell.begin(100, 400);

  // Trajectory t;
  // t.setTargetSpeed(1.0 * 16);
  // t.setAccel(1.0 * 16);
  // for (long i = 0; i < 1024; i++) {
  //   t.update();
  // }
  // t.setTargetSpeed(4.0 * 16);
  // t.setAccel(8.0 * 16);
  // for (long i = 0; i < 1024; i++) {
  //   t.update();
  // }
  // t.setTargetSpeed(1.0 * 16);
  // t.setAccel(1.0 * 16);
  // for (long i = 0; i < 1024; i++) {
  //   t.update();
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
#endif // NO_HEARTBEAT
}

int foo = 0;
extern int isrCounter;
extern int timer1Value;

extern uint16_t risingEdgeTime;
extern uint16_t fallingEdgeTime;

// extern uint16_t millisDebugBuf[100];
// extern uint8_t absAngleDebugBuf[100];
// extern uint8_t lastAbsAngleDebugBuf[100];
// extern uint8_t velocityBuf[100];
// extern uint16_t positionBuf[100];
// extern uint8_t debugIndex;
// extern uint8_t startTrace;

void loop() {

  // int8_t val2Q8 = (int8_t)0xFE;
  // int8_t val1Q8 = (int8_t)0x01;
  // int8_t velocityQ8 = val2Q8 - val1Q8;

  // int32_t accumulatedPosition = 1000000L;
  // accumulatedPosition += (int32_t)velocityQ8;

  // DIAG_INFO("val1Q8=%d, val2Q8=%d, velocityQ8=%d, accumulatedPosition=%ld", val1Q8, val2Q8, velocityQ8, accumulatedPosition);
  // while (1)
  //   ;

  // DIAG_INFO("About to start trace in 1 second");
  // delay(1000);
  // DIAG_INFO("Starting trace");
  // debugIndex = 0;
  // startTrace = 1;
  // delay(10000);
  // DIAG_INFO("Stopping trace");
  // for (int i = 0; i < 100; i++) {
  //   DIAG_INFO(
  //       "% 2d: % 5d ms: % 6d, % 6d, % 7d, % 7d", i, millisDebugBuf[i], absAngleDebugBuf[i], lastAbsAngleDebugBuf[i], velocityBuf[i],
  //       positionBuf[i]);
  // }
  // delay(1000);

  // while (1)
  //   ;

#if 1
  Comms.update();
  bell.update();
#ifndef NO_HEARTBEAT
  heartbeat();
#endif // NO_HEARTBEAT

  processBufferedSerial();
#endif // 1
}

#ifndef NO_HEARTBEAT
void heartbeat() {
  if (ControllerTimer::schedule(heartbeatTimer, HEARTBEAT_TICKS)) {
    DIAG_INFO("Heartbeat %u: time: % 5u, fast/slow: % 5u/% 5u", heartbeatCount, ControllerTimer::instance().ticks(), myFastTicks, mySlowTicks);
    heartbeatCount++;
  }
}
#endif // NO_HEARTBEAT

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
  g_targetSpeedRpsQ4 = speedRpsQ4;
  g_targetAccelRpspsQ4 = accelRpspsQ4;

  DIAG_INFO("g_targetSpeedRpsQ4=0x%x, g_targetAccelRpspsQ4=0x%x", g_targetSpeedRpsQ4, g_targetAccelRpspsQ4);

  EngineController::instance().requestRamp(g_targetSpeedRpsQ4, g_targetAccelRpspsQ4);
}

void trainCommsOnTrace(EngineController::Trace_t trace) {
  EngineController::instance().setTrace(trace);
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
#endif // 0
}
