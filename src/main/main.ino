#include <LibPrintf.h>
#include "simple_printf.h"
#include "diag_lvl.h"
#define DIAG_PREFIX "Main: "
#define DIAG_LVL DIAG_LVL_INFO
#include "diag.h"

#include "ams5600.h"

// Simulate the "fat" pulse from AMS. The initial "empty" pulse for the value 0 is computed by scaling the 
// fat on-time by the ratio of 4095/4153 to factor out the two 128-bit "fat" edges. Divide by 2 to get the 
// width of the "fat" on the starting edge.
const uint16_t simFatPeriodTicks = 17000U;
const uint16_t simEmptyFatTicks = 500; // (simFatPeriodTicks - (simFatPeriodTicks * 4095 / 4351)) / 2
const uint16_t simFullFatTicks = simFatPeriodTicks - simEmptyFatTicks;


void setup() {
  Serial.begin(115200);
  Serial.println("\r\n\r\n\r\n");

  simplePrintf("hello %d", 10);
  // simplePrintf("d, -2:          %d\n", -2);
  // simplePrintf("x, 0x12AB:      0x%x\n", 0x12AB);
  // simplePrintf("X, 0xAB:        0x%X\n", 0xAB);
  // simplePrintf("X, 0x0:         0x%X\n", 0x0);
  // simplePrintf("lX, 0x1234ABCD: 0x%lX\n", 0x1234ABCD);
  // simplePrintf("d, 65536:       %d\n", 65536);
  // simplePrintf("ld, 65536:      %ld\n", 65536);
  // simplePrintf("u, 65536:       %u\n", 65536);
  // simplePrintf("lu, 65536:      %lu\n", 65536);
  // simplePrintf("d, 65537:       %d\n", 65537);
  // simplePrintf("ld, 65537:      %ld\n", 65537);
  // simplePrintf("u, 65537:       %u\n", 65537);
  // simplePrintf("lu, 65537:      %lu\n", 65537);
  // simplePrintf("badpercent%");

  return;

  DIAG_MSG_INFO("sizeof(uint8_t)  = %d", sizeof(uint8_t));
  DIAG_MSG_INFO("sizeof(uint16_t) = %d", sizeof(uint16_t));
  DIAG_MSG_INFO("sizeof(uint32_t) = %d", sizeof(uint32_t));
  DIAG_MSG_INFO("sizeof(uint64_t) = %d", sizeof(uint64_t));
  DIAG_MSG_INFO("sizeof(int)      = %d", sizeof(int));

  Ams5600.begin(2);


  DIAG_MSG_INFO("Initial simFatPeriodTicks = %u, simEmptyFatTicks = %u", simFatPeriodTicks, simEmptyFatTicks);

  // Run through a bunch of simulated AMS waves; start from the simulated "empty" and run until simulated "full"; 
  // Add another increment to demonstrate overflow
  for (uint16_t fatOnTimeTicks = simEmptyFatTicks; fatOnTimeTicks <= (simFullFatTicks + 100); fatOnTimeTicks += 100) {
    uint16_t absPositionQ16 = Ams5600.computeAbsAngle(fatOnTimeTicks, simFatPeriodTicks);
    DIAG_MSG_INFO("%u, %u", fatOnTimeTicks, absPositionQ16);
  }
  // computeAbsPosition(500, fatPeriodTicks);
  // computeAbsPosition(5300, fatPeriodTicks);
  // computeAbsPosition(16500, fatPeriodTicks);
}

void loop() {
  delay(100);
}

