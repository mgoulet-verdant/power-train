#include "simple_printf.h"
#include "diag_lvl.h"

#include "train_comms.h"
#include "ams5600.h"
#include "controller_timer.h"
#include "bell.h"
#include "trajectory.h"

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

void myFastHandler() {
  myFastTicks++;
  // TODO: Invoke the current-loop PI controller
}

void mySlowHandler() {
  mySlowTicks++;
  // TODO: Invoke the position-loop PI controller
}

void setup() {

  Comms.begin(115200);

  Ams5600.begin(2);
  CtrlTimer.begin(myFastHandler, mySlowHandler);
  bell.begin(100, 400);

  Trajectory t;
  t.setTargetSpeed(2047);
  for (long i = 0; i < 1024L * 60; i++) {
  t.update();
    if ((i % 1000) == 0) {
      DIAG_INFO("i: ");
    }
  }
  DIAG_INFO("positionQ4          = %ld", t.getPosition());
  DIAG_INFO("correctedPositionQ4 = %ld", t.getCorrectedPosition());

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

void loop() {
  Comms.update();
  bell.update();
#ifndef NO_HEARTBEAT
  heartbeat();
#endif // NO_HEARTBEAT
}

#ifndef NO_HEARTBEAT
void heartbeat() {
  if (CtrlTimer.schedule(heartbeatTimer, HEARTBEAT_TICKS)) {
    DIAG_INFO("Heartbeat %u: time: % 5u, fast/slow: % 5u/% 5u", heartbeatCount, CtrlTimer.ticks(), myFastTicks, mySlowTicks);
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
  DIAG_INFO("TODO: Activate train");
}

void trainCommsOnDeactivateTrain() {
  DIAG_INFO("TODO: Deactivate train");
}

void trainCommsOnSpareCtrl1(uint8_t value) {
  DIAG_INFO("TODO: Spare control 1: %d", value);
}

void trainCommsOnSpareCtrl2(uint8_t value) {
  DIAG_INFO("TODO: Spare control 2: %d", value);
}

void trainCommsOnSpeedCommand(uint8_t speed) {
  uint8_t pwmValue = speed << 4;
  DIAG_INFO("Setting speed to 0x%X", pwmValue);
  analogWrite(ENA, pwmValue);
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
