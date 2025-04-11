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

  inline uint16_t getAbsAngle() {
    noInterrupts();
    uint16_t absAngle = _absAngleQ16;
    interrupts();
    return absAngle;
  };

  inline void setAbsAngle(uint16_t adcValue) {
    int16_t unsignedAdcAngleQ10 = adcValue;
    int16_t adcAngleQ16 = unsignedAdcAngleQ10 << 6;
    noInterrupts();
    _absAngleQ16 = adcAngleQ16;
    interrupts();
    _adcSampleComplete = true;
  }

  inline int32_t getAccumulatedPositionRot() { return _accumulatedPositionRotQ16; }
  inline int16_t getFilteredVelocity() { return _velocityBoxcar.getAverage(); }
  inline int16_t getVelocity() { return _immediateVelocityQ16; }

  inline uint16_t getNotReadyToSampleCount() { return _notReadyToSampleCount; }

private:
  Ams5600Encoder();

  static uint8_t readAS5600Register(uint8_t reg);
  static void writeAS5600Register(uint8_t reg, uint8_t value);

  uint16_t _absAngleQ16;

  int16_t _lastAbsAngleQ16;
  int32_t _accumulatedPositionRotQ16;
  int16_t _immediateVelocityQ16;

  uint16_t _notReadyToSampleCount;

  bool _adcSampleComplete;

  BoxcarFilter<int16_t, 16> _velocityBoxcar;
};

// extern Ams5600Encoder Ams5600;

#endif // AMS5600_H