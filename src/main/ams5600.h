#ifndef AMS5600_H
#define AMS5600_H

#include "Arduino.h"

class Ams5600Encoder {
public:
  static inline Ams5600Encoder& instance() {
    static Ams5600Encoder instance;
    return instance;
  }

  void init();

  void prepareSample();

  inline uint16_t getAbsAngle() { return _absAngleQ10; };

  inline void setAbsAngle(uint16_t absAngleQ10) {
    _absAngleQ10 = absAngleQ10;
    _adcSampleComplete = true;
  }

  // Public for testing purposes
  uint16_t computeAbsAngle(uint16_t fatOnTimeTicks, uint16_t fatPeriodTicks);

  inline uint16_t getNotReadyToSampleCount() { return _notReadyToSampleCount; }

private:
  Ams5600Encoder();

  static uint8_t readAS5600Register(uint8_t reg);
  static void writeAS5600Register(uint8_t reg, uint8_t value);

  uint16_t _absAngleQ10;

  uint16_t _notReadyToSampleCount;

  bool _adcSampleComplete;
};

// extern Ams5600Encoder Ams5600;

#endif // AMS5600_H