#include <Arduino.h>

#define DIAG_LVL DIAG_LVL_INFO
#define DIAG_PREFIX "Trajectory: "
#include "diag.h"

#include "trajectory.h"

Trajectory::Trajectory() {}

void Trajectory::update() {

  // Error factor is 0.0016, which has an inverse of 625, which affords 9 bits of resolution. This means the error can be represented in a
  // 32 bit number using a Q41 precision (32+9) or Q40 when accounting for the sign-bit.
  //
  // Speed is signed Q8.4 (12 bits), which has a max value of 127.9375 (or -128.0), which yields a maximum speed error of 3.2752 Q4 bits. Accounting
  // for accumulated rounding error of Q4 (0.0625), this is 0.2672, which is greater than 0.25 (Q2), but less than 0.5 (Q1),
  // which means the accumulated error (in position) can never exceed the range of a signed Q31 value.

  const int32_t errorFactorQ28 = ((195.0 - 195.3125) / 195.3125) * (1UL << 28);
  DIAG_INFO("errorFactorQ28=%ld", errorFactorQ28);

  const int16_t targetSpeedQ4 = 0x7FF;

  int32_t remainderErrorSpeedQ32 = 0;
  int32_t accumSpeedQ4 = 0;
  int32_t accumCorrectedSpeedQ4 = 0;

  for (long i = 0; i < 1024L * 60L; i++) {



    const int32_t errorSpeedQ32 = targetSpeedQ4 * errorFactorQ28;
    DIAG_DEBUG("%d: errorSpeedQ32          = % Bld", i, errorSpeedQ32);
    remainderErrorSpeedQ32 += errorSpeedQ32;
    DIAG_DEBUG("%d: remainderErrorSpeedQ32 = % Bld", i, remainderErrorSpeedQ32);

    const int32_t q4bitQ32 = (0.0625 * (1UL << 28)) * (1UL << 4);
    DIAG_DEBUG("%d: q4bitQ32               = % Bld", i, q4bitQ32);
    const int32_t errorSpeedQ4 = remainderErrorSpeedQ32 / q4bitQ32; // Q4 bit in Q32 is effectively Q28; Q32/Q28=Q4
    DIAG_DEBUG("%d: errorSpeedQ4           = % Bld", i, errorSpeedQ4);

    remainderErrorSpeedQ32 -= (errorSpeedQ4 * q4bitQ32); // Q4 bit in Q32 is effectively Q28; Q4*Q28=Q32
    DIAG_DEBUG("%d: remainderErrorSpeedQ32 = % Bld", i, remainderErrorSpeedQ32);

    const int32_t correctedTargetSpeedQ4 = targetSpeedQ4 + errorSpeedQ4;
    DIAG_DEBUG("%d: correctedTargetSpeedQ4 = % Bld\n", i, correctedTargetSpeedQ4);

    accumSpeedQ4 += targetSpeedQ4;
    accumCorrectedSpeedQ4 += correctedTargetSpeedQ4;
    if ((i % 1000) == 0) {
      DIAG_INFO("%ld", i);
    }
  }

  DIAG_INFO("accumSpeedQ4          = %ld", accumSpeedQ4);
  DIAG_INFO("accumCorrectedSpeedQ4 = %ld", accumCorrectedSpeedQ4);



  // Time is 2048 ticks/sec
  //_positionRotQ15 += speedRpsQ4;
}

// void Trajectory::setSpeed(int16_t speedRpsQ4) {
//   _speedRpsQ7p4 = speedRpsQp4;
// }

// void Trajectory::setAccel(int16_t accelRpsPsQ0) {
//   _speedRpsQ7p4 = speedRpsQp4;
// }
// int16_t Trajectory::getPosition() {

// }