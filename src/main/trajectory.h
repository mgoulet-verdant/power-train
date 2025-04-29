#ifndef TRAJECTORY_H
#define TRAJECTORY_H

#include <Arduino.h>

class Trajectory {
public:
  Trajectory();

  void update();
  void updateNew();

  void setTargetSpeed(int32_t targetSpeedRpsQ4);

  void setAccel(int32_t accelRpspsQ4);

  inline int32_t getAccel() { return _accelRpsptQ14; }
  inline int32_t getTargetSpeed() { return _targetSpeedRptQ14; }

  int32_t getCurrentSpeedRptQ24() { return _currSpeedRptQ14; }

  void reset();

  inline int32_t getPosition() { return _currPositionRotQ8; }

  inline int32_t getCorrectedPosition() { return _currPositionRoundedRotQ8; }

private:
  int32_t _targetSpeedRptQ14;
  int32_t _currSpeedRptQ14;
  int32_t _accelRpsptQ14;

  int32_t _remainderPositionRotQ24;
  int32_t _currPositionRotQ8 = 0;
  int32_t _currPositionRoundedRotQ8 = 0;

  /**
   * Absolute position of the motor in Q8 rotations.
   *
   * Numerical analysis:
   * - Range is Q8 inside Q31 (signed 32) => 31-8=23 => ~8 million rotations forward or backward
   * - Given a 12:1 gear ratio
   * - Given ~.9 in wheel diameter
   * - Pi * D / gear ratio: Pi * .9 / 12 => 0.2355 in per motor rev
   * - Multiply range (2^23) by 0.2355 => ~ 8 million * 0.2355 => ~2 million inches
   * - Divide by 12 to get feet: ~2 million / 12 => ~165,000 feet
   * - Divide by 5280 to get miles: 158000/5280 => ~31.2 miles
   *
   * Conclusion: The train can run for over 30 miles before the counter overflows. At 2 mph, this would run most of a
   * day.
   */

  int32_t _updateCounter;
};

#endif // TRAJECTORY_H