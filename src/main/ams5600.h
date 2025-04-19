#ifndef AMS5600_H
#define AMS5600_H

#include "Arduino.h"
#include "boxcar.h"
class Ams5600Encoder {
public:
  static inline Ams5600Encoder& instance() {
    static Ams5600Encoder instance;
    return instance;
  }

  void init();

  void reset();

  void prepareSample();

  void update();

  inline int8_t getAbsAngle() { return _absAngleQ8; };

  inline void setAbsAngle(uint16_t adcValue) {
    // Convert the ADC sample to an 8-bit Q8-signed value. This allows simple 2's compliment subtraction to compute
    // velocity without any additional fuss to handle roll-over, as long as the sample frequency is at least fast enough
    // to never allow more than 1/2 of a rotation (128 clicks), otherwise the velocity will be wrong.
    _absAngleQ8 = (int8_t)(adcValue >> 2);
    _adcSampleComplete = true;
    _gotInterrupt = true;
  }

  inline int32_t getAccumulatedPositionRot() { return _accumulatedPositionRotQ8; }
  inline int16_t getFilteredVelocity() { return _velocityBoxcar.getAverage(); }
  inline int16_t getVelocity() { return _immediateVelocityQ8; }

  inline uint16_t getNotReadyToSampleCount() { return _notReadyToSampleCount; }

private:
  Ams5600Encoder();

  static uint8_t readAS5600Register(uint8_t reg);
  static void writeAS5600Register(uint8_t reg, uint8_t value);

  bool _adcSampleComplete;
  bool _gotFirstSample;
  bool _gotInterrupt;
  int8_t _absAngleQ8;
  int8_t _lastAbsAngleQ8;
  int8_t _immediateVelocityQ8;
  uint16_t _notReadyToSampleCount;
  int32_t _accumulatedPositionRotQ8;

  BoxcarFilter<int16_t, 16> _velocityBoxcar;
};

// extern Ams5600Encoder Ams5600;

#endif // AMS5600_H