#include "diag_lvl.h"
#define DIAG_LVL DIAG_LVL_INFO
#include "diag.h"

#include "ams5600.h"

#define ENCODER_PWM_INPUT_PIN 2

// TMR1@16MHz, AMS@920Hz => ~17400 ticks per ams pulse, so Q15 is needed to hold that (i.e. 16384 < Q15 < 32768)
const uint32_t periodAmsTicks = 4095UL;

// AMS emits 128 clocks before and after the 4095 clocks for the data, so 4351 clocks per AMS period, in AMS ticks
// See https://look.ams-osram.com/m/7059eac7531a86fd/original/AS5600-DS000365.pdf
const uint32_t fatPeriodAmsTicks = 128UL + 128UL + periodAmsTicks;

// Conversion factor from "fat" pulses to regular pulses is 4095 over the "fat" 4351
const uint32_t pulseFactorQ17 = (periodAmsTicks << 17) / fatPeriodAmsTicks;


uint16_t computeAbsPosition(uint16_t fatOnTimeTicks, uint16_t fatPeriodTicks) {
  // Convert the "fat" period into scaled-normal period by multiplying by the pulse-factor.
  // Since the period can fit in Q15, the most we can scale up is by Q17 and still fit in a u32
  // (15 + 17 == 32)
  const uint32_t truePeriodTicksQ17 = fatPeriodTicks * pulseFactorQ17;

  // Convert the period into Q0 ticks (with rounding) to allow subtracting to compute the width of the "fat"
  const uint32_t truePeriodTicks = (truePeriodTicksQ17 + (1UL << 16)) >> 17;

  // The "fat" is 1/2 of the difference in "fat" period minus the "true" period; again, each "true" pulse
  // from the AMS is surrounded by 128 bits of "fat". For computing the true on-time, only half of the "fat" is needed
  const uint32_t fatTicks = (fatPeriodTicks - truePeriodTicks + 1UL) >> 1;

  // Compute the "true" on-time by subtracting the "fat" from the "fat" on-time
  const uint32_t trueOnTimeTicks = fatOnTimeTicks - fatTicks;

  // Shift up the true on-time by 5 bits to squeak out as much resolution as possible; on-time can take up 15 bits
  // adding another 5 gets us to 20 bits, then this will be multipled by 4095, which is another 12 bits, which
  // adds up to 32 bits total.
  const uint32_t trueOnTimeTicksQ5 = trueOnTimeTicks << 5;

  // Absolute position is the "true" on-time multiplied by 4095 and then divided by the "true" period. This tells
  // how many AMS 4095-th chunks there are in our measured period, with all the "fat" removed.
  // Bring back down to Q0 to produce a pure AMS position in 12-bits.
  const uint32_t absPositionAmsQ12 = (((trueOnTimeTicksQ5 * 4095U) / truePeriodTicks) + (1 << 4)) >> 5;

  DIAG_MSG_DBG2("****************************************\r\n");
  DIAG_MSG_DBG2("Angle for %u/%u \r\n", fatOnTimeTicks, fatPeriodTicks);
  DIAG_MSG_DBG2("****************************************\r\n");
  DIAG_MSG_DBG2("pulseFactorQ17     = %lu\r\n", pulseFactorQ17);
  DIAG_MSG_DBG2("truePeriodTicksQ17 = %lu\r\n", truePeriodTicksQ17);
  DIAG_MSG_DBG2("truePeriodTicks    = %lu\r\n", truePeriodTicks);
  DIAG_MSG_DBG2("fatTicks           = %lu\r\n", fatTicks);
  DIAG_MSG_DBG2("onTimeTicks        = %lu\r\n", trueOnTimeTicks);
  DIAG_MSG_DBG2("absPositionAmsQ12  = %lu\r\n", absPositionAmsQ12);

  // Clip the resulting value by 12-bits so it cannot possibly give more than that amount of range
  return (uint16_t)(absPositionAmsQ12 & 0xFFF);
}
