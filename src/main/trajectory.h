#ifndef TRAJECTORY_H
#define TRAJECTORY_H

#include <Arduino.h>

class Trajectory {
public:
  Trajectory();

  void update();
  void updateNew();

  void setTargetSpeed(int16_t targetSpeedQ4);

  void setAccel(uint16_t accelQ0);

  void reset();

  inline int32_t getPosition() { return _positionQ4; }

  inline int32_t getCorrectedPosition() { return _correctedPositionQ4; }

private:
  int16_t _targetSpeedQ4;
  uint16_t _accelQ0;

  int32_t _remainderErrorSpeedQ32 = 0;
  int32_t _positionQ4 = 0;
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
};

#endif // TRAJECTORY_H