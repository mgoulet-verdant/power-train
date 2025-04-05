#ifndef TRAJECTORY_H
#define TRAJECTORY_H

#include <Arduino.h>

class Trajectory {
public:
  Trajectory();

  void update();
  void updateNew();

  void setTargetSpeed(int16_t targetSpeedRpsQ4);

  void setAccel(int16_t accelRpspsQ4);

  int32_t getCurrentSpeedRptQ24() { return _currSpeedRptQ24; }

  void reset();

  inline int32_t getPosition() { return _positionQ12; }

  inline int32_t getCorrectedPosition() { return _correctedPositionQ4; }

private:
  int32_t _targetSpeedRptQ24;
  int32_t _currSpeedRptQ24;
  int32_t _remainderSpeedRptQ24;
  int32_t _accelRpsptQ14;

  int32_t _remainderErrorSpeedQ32 = 0;
  int32_t _positionQ12 = 0;
  int32_t _correctedPositionQ4 = 0;

  int32_t _currentSpeed;

  /**
   * Absolute position of the motor in Q4 rotations.
   *
   * Numerical analysis:
   * - Range is 2^31/2^16 => 2^27
   * - Given a 12:1 gear ratio
   * - Given ~.9 in wheel diameter
   * - Pi * D / gear ratio: Pi * .9 / 12 => 0.2355 in per motor rev
   * - Multiply range (2^27) by 0.2355 => ~31608275
   * - Divide by 12, then by 5280 to get miles: 31608275/12/5280 => ~499 miles
   * Conclusion: The train can run for nearly 500 miles before the counter overflows. At 2 mph, this would run for over
   * a week.
   */
  int32_t currPositionRotQ4;

  int32_t _updateCounter;
};

#endif // TRAJECTORY_H