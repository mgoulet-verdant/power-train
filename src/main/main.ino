#include <LibPrintf.h>
#include "simple_printf.h"
#include "diag_lvl.h"
#define DIAG_PREFIX "Main: "
//#define DIAG_NO_AUTO_NEWLINE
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

  DIAG_MSG_INFO("hello % 4ld", -1L);
  DIAG_MSG_INFO("hello % 4ld", -10L);
  DIAG_MSG_INFO("hello % 4ld", -100L);
  DIAG_MSG_INFO("hello % 4ld", -1000L);
  DIAG_MSG_INFO("hello % 4ld", -10000L);
  DIAG_MSG_INFO("hello % 4ld", -100000L);
  DIAG_MSG_INFO("hello % 4ld", -1000000L);
  DIAG_MSG_INFO("hello % 4ld", -10000000L);
  DIAG_MSG_INFO("hello % 4ld", -100000000L);
  DIAG_MSG_INFO("hello % 4ld", -1000000000L);

  DIAG_MSG_INFO("hello % 4d", -1L);
  DIAG_MSG_INFO("hello % 4d", -10L);
  DIAG_MSG_INFO("hello % 4d", -100L);
  DIAG_MSG_INFO("hello % 4d", -1000L);
  DIAG_MSG_INFO("hello % 4d", -10000L);

  DIAG_MSG_INFO("hello % 6d", 1L);
  DIAG_MSG_INFO("hello % 6d", 10L);
  DIAG_MSG_INFO("hello % 6d", 100L);
  DIAG_MSG_INFO("hello % 6d", 1000L);
  DIAG_MSG_INFO("hello % 6d", 10000L);
  
  DIAG_MSG_INFO("hello % Fld", -1L);
  DIAG_MSG_INFO("hello % Fld", -10L);
  DIAG_MSG_INFO("hello % Fld", -100L);
  DIAG_MSG_INFO("hello % Fld", -1000L);
  DIAG_MSG_INFO("hello % Fld", -10000L);
  DIAG_MSG_INFO("hello % Fld", -100000L);
  DIAG_MSG_INFO("hello % Fld", -1000000L);
  DIAG_MSG_INFO("hello % Fld", -10000000L);
  DIAG_MSG_INFO("hello % Fld", -100000000L);
  DIAG_MSG_INFO("hello % Fld", -1000000000L);

  DIAG_MSG_INFO("hello 0x%08lX", 0xAUL);
  DIAG_MSG_INFO("hello 0x%08lX", 0xA0UL);
  DIAG_MSG_INFO("hello 0x%08lX", 0xA00UL);
  DIAG_MSG_INFO("hello 0x%08lX", 0xA000UL);
  DIAG_MSG_INFO("hello 0x%08lX", 0xA0000UL);
  DIAG_MSG_INFO("hello 0x%08lX", 0xA00000UL);
  DIAG_MSG_INFO("hello 0x%08lX", 0xA000000UL);
  DIAG_MSG_INFO("hello 0x%08lX", 0xA0000000UL);

  DIAG_MSG_INFO("hello %s", "\"This is a string\"");
  DIAG_MSG_INFO("hello2 %s", "\"This is a different string\"");
  DIAG_MSG_INFO("hello %c", 'Q');
  
  DIAG_MSG_INFO("d, -2:          %d", -2);
  DIAG_MSG_INFO("x, 0x12AB:      0x%x", 0x12AB);
  DIAG_MSG_INFO("X, 0xAB:        0x%X", 0xAB);
  DIAG_MSG_INFO("X, 0x0:         0x%X", 0x0);
  DIAG_MSG_INFO("lX, 0x1234ABCD: 0x%lX", 0x1234ABCD);
  DIAG_MSG_INFO("d, 65536:       %d", 65536);
  DIAG_MSG_INFO("ld, 65536:      %ld", 65536);
  DIAG_MSG_INFO("u, 65536:       %u", 65536);
  DIAG_MSG_INFO("lu, 65536:      %lu", 65536);
  DIAG_MSG_INFO("d, 65537:       %d", 65537);
  DIAG_MSG_INFO("ld, 65537:      %ld", 65537);
  DIAG_MSG_INFO("u, 65537:       %u", 65537);
  DIAG_MSG_INFO("lu, 65537:      %lu", 65537);
  DIAG_MSG_INFO("badpercent%");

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

