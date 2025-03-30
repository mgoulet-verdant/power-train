#include <Arduino.h>

#define DIAG_LVL DIAG_LVL_INFO
#define DIAG_PREFIX "Trajectory: "
#include "diag.h"
#include "simple_printf.h"
#include "controller_timer.h"

#include "trajectory.h"

// Because the ControllerTimer uses a 1024 Hz tick rate, which cannot be accomplished exactly, there is an inherent
// error rate in the system. The error factor is 0.0016, which has an inverse of 625, which affords 9 bits of
// resolution. This means the error can be represented in a 32 bit number using a Q28 precision and have 12 bits free to
// hold a Q12 speed value (28-9=19 => 19+12=31 => max Q-value for a signed number)
const int32_t ErrorFactorQ28 = CONTROLLER_TIMER_ERROR_FACTOR(28);

Trajectory::Trajectory() : _targetSpeedQ4(0), _remainderErrorSpeedQ32(0), _positionQ4(0), _correctedPositionQ4(0) {
  DIAG_INFO("errorFactorQ28=%ld", ErrorFactorQ28);
}

void Trajectory::setTargetSpeed(int16_t targetSpeedQ4) {
  _targetSpeedQ4 = targetSpeedQ4;
  DIAG_INFO("Set target speed to %d", targetSpeedQ4);
}

void Trajectory::setAccel(uint16_t accelQ0) { _accelQ0 = accelQ0; }

void Trajectory::reset() {
  _targetSpeedQ4 = 0;
  _accelQ0 = 0U;
  _positionQ4 = 0L;
  _correctedPositionQ4 = 0L;
  _remainderErrorSpeedQ32 = 0L;
}

#if 0
void Trajectory::updateNew() {
  // Regarding speed:
  //   - External speed request is -Q3
  //   - Every bit of speed command is 3 bits of speed, e.g. speed request of 16 == 128.
  //   - Encoder position is Q12, so there is no need for more resolution than Q12.
  //
  // Regarding
  //   - The slowest acceleration should take at least 60 seconds to reach maximum speed.
  //   - If external accel is Q0, then that is 1 rot/sec/sec per external bit, which means 60 rot/sec after 60 seconds,
  //     which means it would take 1 minute to hit 3600 RPM, or ~90 sec to reach 5000 RPM - this is perfect.
  //   - Conversely if the maximum accel command has a value of 128, that would yield 60*128 = 7680 rot/min after 1
  //     second, which is more than adequate. Since the maximum speed is about 5000 RPM, it would hit that maximum speed
  //     in 5000/7680 = ~0.65 seconds.
  //   - External accel is -Q3, then each bit is worth 3 bits (8 rot/sec/sec) of real acceleration
  //   - External accel value rot/sec/sec -Q3:  0 =>  1 =>   8 rot/sec/sec
  //   - External accel value rot/sec/sec -Q3: 15 => 16 => 128 rot/sec/sec
  //   - Accel value rot/sec/sec Q0: 0 => 8 => ~20 seconds to get to 5000 RPM

  // Q10 ticks/sec, so rptQ22 = rpsQ12
  int32_t currPositionRotQ22 = _currPositionRotQ12 << 10;
  currPositionRotQ22 += _currSpeedRpsQ12;
  _currPositionRotQ12 = (currPositionRotQ22 + (1UL << 9)) >> 10;

  int32_t accelRpsptQ10 = _accelRpspsQ0;
  int32_t accelRpsptQ12 = accelRpsptQ10 << 2;

  int32_t targetSpeedRptQ22 = _targetSpeedRpsQ12;
  if (targetSpeedRptQ22 > 0 && currSpeedRptQ22 < targetSpeedRptQ22) {
    currSpeedRptQ22 += accelRpsptQ22;
    if (currSpeedRptQ22 > targetSpeedRptQ22) {
      currSpeedRptQ22 = targetSpeedRptQ22;
    }
  } else if (_currentSpeedRpsQ12 > targetSpeedRpsQ12) {
    _currSpeedRpsQ12 -= accelRpsptQ22;
    if (_currSpeedRpsQ12 < targetSpeedRptQ22) {
      _currSpeedRpsQ12 = targetSpeedRptQ22;
    }
  }
}
#endif

void Trajectory::update() {
  // Compute the immediate error in speed; maxing out the resolution
  const int32_t errorSpeedQ32 = ((int32_t)_targetSpeedQ4) * ErrorFactorQ28;

  // Accumulate this error to any exising remainder from the previous run
  _remainderErrorSpeedQ32 += errorSpeedQ32;

  // Error will cause small changes to the speed value, which is Q4; compute the size of a single Q4 bit in Q32
  const int32_t q4bitQ32 = (0.0625 * (1UL << 28)) * (1UL << 4);

  // The error in the speed is the current error remainder divided by the size of a Q4 bit
  const int32_t errorSpeedQ4 = _remainderErrorSpeedQ32 / q4bitQ32;

  // Subtract the truncated speed error from the remainder to avoid losing small amounts of error. This will be
  // accounted for in subsequent runs.
  _remainderErrorSpeedQ32 -= (errorSpeedQ4 * q4bitQ32);

  // Compute the corrected target speed by adding the error to the given target; this will provide a more accurate
  // speed value, which when accumulated will provide a more accurate total position over a given expected period of
  // time.
  const int32_t correctedTargetSpeedQ4 = _targetSpeedQ4 + errorSpeedQ4;

  // Accumulate the speed into position; keep the uncorrected values for diagnostic purposes
  _positionQ4 += _targetSpeedQ4;
  _correctedPositionQ4 += correctedTargetSpeedQ4;

  DIAG_DEBUG("errorSpeedQ32          = % Bld", errorSpeedQ32);
  DIAG_DEBUG("q4bitQ32               = % Bld", q4bitQ32);
  DIAG_DEBUG("errorSpeedQ4           = % Bld", errorSpeedQ4);
  DIAG_DEBUG("remainderErrorSpeedQ32 = % Bld", _remainderErrorSpeedQ32);
  DIAG_DEBUG("correctedTargetSpeedQ4 = % Bld", correctedTargetSpeedQ4);
  DIAG_DEBUG("accumSpeedQ4           = % Bld", _accumSpeedQ4);
  DIAG_DEBUG("accumCorrectedSpeedQ4  = % Bld", _accumCorrectedSpeedQ4);
}
