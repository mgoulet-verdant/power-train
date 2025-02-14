#include <LibPrintf.h>
#include "simple_printf.h"
#include "diag_lvl.h"
#define DIAG_PREFIX "Main: "
//#define DIAG_NO_AUTO_NEWLINE
#define DIAG_LVL DIAG_LVL_INFO
#include "diag.h"

#include "ams5600.h"
#include "controller_timer.h"

// Simulate the "fat" pulse from AMS. The initial "empty" pulse for the value 0 is computed by scaling the
// fat on-time by the ratio of 4095/4153 to factor out the two 128-bit "fat" edges. Divide by 2 to get the
// width of the "fat" on the starting edge.
const uint16_t simFatPeriodTicks = 17000U;
const uint16_t simEmptyFatTicks = 500;  // (simFatPeriodTicks - (simFatPeriodTicks * 4095 / 4351)) / 2
const uint16_t simFullFatTicks = simFatPeriodTicks - simEmptyFatTicks;


uint32_t myPrevFastTick = 0;
uint32_t myFastTick = 0;

void myFastHandler() {
  myFastTick++;
}

void setup() {
  Serial.begin(115200);
  Ams5600.begin(2);
  CtrlTimer.begin(20000, myFastHandler, 2000, myFastHandler);
}

uint8_t commandByte = 0;
bool activateBell = false;
bool bellDing = false;
bool lastActivateBell = false;
int32_t lastBellChangeMs = 0;

void loop() {

  int32_t nowMs = (int32_t)millis();
  //Serial.println(nowMs);

  if (Serial.available()) {  // Change this to use SoftwareSerial
    uint8_t incomingByte = Serial.read();
    if (incomingByte != '\r' && incomingByte != '\n') {  // This is just so I can use the keyboard to simulate your R4
      commandByte = incomingByte;
      DIAG_INFO("Updated commandByte to %d", commandByte);
    }
  }

  if ((commandByte & 0x1) > 0) {  // Bit 0 means turn the bell on
    activateBell = true;
    if (activateBell != lastActivateBell) {
      DIAG_INFO("Activating bell");
    }
  } else {
    activateBell = false;
    if (activateBell != lastActivateBell) {
      DIAG_INFO("Deactivating bell");
    }
  }
  lastActivateBell = activateBell;

  if (activateBell) {
    if ((nowMs - lastBellChangeMs) > 500) {
      if (bellDing) {
        DIAG_INFO("Ding off: %ld -> %ld", myFastTick, (myFastTick - myPrevFastTick));
      } else {
        DIAG_INFO("Ding on: %ld -> %ld", myFastTick, (myFastTick - myPrevFastTick));
      }
      myPrevFastTick = myFastTick;
      bellDing = !bellDing;
      lastBellChangeMs = nowMs;
    }
  } else {
    lastBellChangeMs = nowMs;  // Keep the last-bell-changed timer in sync with "now" so that next time it goes on, the first pulse is full
    bellDing = false;
  }

  // Allow main loop to run at approx 100 Hz
  delay(10);
}
