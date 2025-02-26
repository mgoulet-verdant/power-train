class Trajectory {
public:
  Trajectory();

  void update();

  void setSpeed(uint16_t speedRpsQ4);

  void setAccel(uint16_t accelRps2Q0);

  int16_t getPosition();

private:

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
   * Conclusion: The train can run for nearly 500 miles before the counter overflows. At 2 mph, this would run for over a week.
   */
  int32_t currPositionRotQ4;

};