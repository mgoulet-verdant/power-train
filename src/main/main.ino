#include <LibPrintf.h>
#include "simple_printf.h"
#include "diag_lvl.h"

#include "train_comms.h"
#include "ams5600.h"
#include "controller_timer.h"
#include "bell.h"

#define DIAG_PREFIX "Main: "
//#define DIAG_NO_AUTO_NEWLINE
#define DIAG_LVL DIAG_LVL_INFO
#include "diag.h"

// Comment this out to disable the heartbeat message
#define NO_HEARTBEAT

#define HEARTBEAT_TICKS CONTROLLER_TIMER_MS_TO_TICKS(1000)

uint16_t myFastTicks = 0;
uint16_t mySlowTicks = 0;
uint16_t heartbeatCount = 0;
uint16_t heartbeatTimer = 0;

Bell bell(13, true);

void myFastHandler() {
  myFastTicks++;
}

void mySlowHandler() {
  mySlowTicks++;
}

void setup() {
  Comms.begin(115200);
  Ams5600.begin(2);
  CtrlTimer.begin(myFastHandler, mySlowHandler);
  bell.begin(100, 400);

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
  DIAG_INFO("TODO: set speed %d", speed);
}
